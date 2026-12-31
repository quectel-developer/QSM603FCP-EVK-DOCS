/*************************************************************************
 * @file    Qth_minCloud.c
 * @brief   QuecThing (DMP) SDK 最小上云历程
 *
 * 上云最小四步（WiFi 模式，MIN_NET_UPLINK_OS=0，默认）：
 *   1. Qth_devInit()              初始化 SDK
 *   2. Qth_configSetProductInfo() 填 PK/PS（与云平台产品一致）
 *      Qth_configSetServer()      填 MQTT 服务器地址
 *      Qth_configSetWifiInfo()    可选：直接写入 WiFi 账号密码
 *   3. Qth_configSetEventCb()     注册事件/物模型回调
 *   4. Qth_devStart()             启动配网/连云，成功后上报物模型数据
 *
 * 4G / 系统已联网模式（MIN_NET_UPLINK_OS=1）：
 *   不初始化 WiFi/BLE，不走 SDK 的设备管理器；由系统负责联网
 *   （例如板上 EC200A 拨号：printf 'AT+QNETDEVCTL=1,1,1\r' > /dev/ttyUSB2），
 *   SDK 只用 Linux socket 走系统默认路由连云：
 *   1. Qth_coreInit()             初始化 SDK 内核
 *   2. Qth_configSetProductInfo() / Qth_configSetServer() / Qth_configSetCurrPdp(LTE,1)
 *   3. Qth_configSetEventCb()     注册事件/物模型回调
 *   4. Qth_coreStart() + Qth_dmpConnect()  连云，成功后上报物模型数据
 *
 * 编译（工程根目录）：
 *   make MIN         # WiFi/BLE 版（Qth_devInit + Qth_devStart）
 *   make MIN4G       # 4G/系统联网版（无 WiFi/BLE）
 *   或：make OPEN QTH_APP_MAIN=qth_app/Qth_minCloud.c [EXTRA_CFLAGS=-DMIN_NET_UPLINK_OS=1]
 *
 * 编译时覆盖 WiFi / PK 等参数：
 *   make MIN EXTRA_CFLAGS='-DMIN_WIFI_SSID=\"MyWiFi\" -DMIN_WIFI_PWD=\"12345678\"'
 *
 * 运行（板端）：WiFi 模式需 root 权限（WiFi HAL 会写 /etc/wpa_supplicant.conf）
 *   ./qth_linux.bin
 *************************************************************************/
#include "qth_core.h"
#include "qth_config.h"
#include "qth_bus.h"
#include "qth_dev.h"
#include "qth_wifi.h"
#include "qth_dmpConn.h"
#include "qth_errorCode.h"
#include "quos_log.h"
#include "quos_ttlv.h"
#include "qhal_system.h"
#include "qhal_thread.h"
#include "qhal_types.h"

#define APP_OPEN LL_DBG

/* ===== 1. 产品信息：与云平台创建的产品保持一致 ===== */
#ifndef MIN_PK
#define MIN_PK "p11AkT"
#endif
#ifndef MIN_PS
#define MIN_PS "dkpsWWRrbFFqbGR4"
#endif

/* ===== 联网方式 =====
 * 0：SDK 设备管理器（Qth_devInit + Qth_devStart），使用内置 WiFi 联网
 * 1：系统已联网（4G 拨号 / 以太网等），不走 WiFi/BLE 管理，
 *    直接 Qth_coreInit + Qth_coreStart + Qth_dmpConnect
 */
#ifndef MIN_NET_UPLINK_OS
#define MIN_NET_UPLINK_OS 0
#endif

/* ===== 2. WiFi 配网信息 =====
 *  - 填入 SSID/密码：上电后直接连云（推荐，无需 App 配网）
 *  - 保持空字符串 ""：不写 WiFi 信息，SDK 进入 BLE 配网，
 *    用移远 QuecThing App 通过蓝牙下发 SSID/密码
 */
#ifndef MIN_WIFI_SSID
#define MIN_WIFI_SSID ""
#endif
#ifndef MIN_WIFI_PWD
#define MIN_WIFI_PWD ""
#endif
#ifndef MIN_WIFI_MCC
#define MIN_WIFI_MCC 0 /* 0 = 默认(中国) */
#endif

/* ===== 3. 物模型 (TSL) 数据点 ===== */
#define MIN_DPID_SWITCH 1 /* bool 类型开关，与 demo 产品物模型一致 */

/* 连云后定时上报周期（毫秒） */
#ifndef MIN_REPORT_INTERVAL_MS
#define MIN_REPORT_INTERVAL_MS (30 * 1000)
#endif

static qbool g_dmpConnected = FALSE;
static qbool g_switch = TRUE;

static void minSendCb(quint16_t pkgId, qbool result)
{
    Quos_logPrintf(APP_OPEN, LL_DBG, "[min] send cb, pkgId:%u result:%d", pkgId, result);
}

/* 上报一个物模型数据点：DP1 = 开关状态 */
static void minReportSwitch(void)
{
    void *ttlvHead = NULL;
    quint16_t pkgId = 0;
    oprt_ret ret = OPRT_OK;

    Quos_ttlvAddIdBool(&ttlvHead, MIN_DPID_SWITCH, g_switch);
    ret = Qth_cmdSendTsl(QTH_SEND_AT_LEAST_ONCE, ttlvHead, &pkgId, minSendCb);
    Quos_logPrintf(APP_OPEN, LL_DBG, "[min] report DP%d=%d, ret:%d, pkgId:%u",
                   MIN_DPID_SWITCH, g_switch, ret, pkgId);
    Quos_ttlvFree(&ttlvHead);
}

/* 云端下发写数据（物模型 Set）：更新本地开关状态 */
static void minTtlvRecvCb(void *ttlvHead)
{
    qbool value = FALSE;

    if (Quos_ttlvGetIdBool(ttlvHead, MIN_DPID_SWITCH, &value))
    {
        g_switch = value;
        Quos_logPrintf(APP_OPEN, LL_DBG, "[min] cloud write DP%d = %d", MIN_DPID_SWITCH, g_switch);
    }
    else
    {
        Quos_logPrintf(APP_OPEN, LL_WARN, "[min] cloud write: unknown ttlv");
    }
}

/* 云端下发读数据（物模型 Get）：返回当前数据点 */
static void *minTtlvReqCb(quint16_t id[], quint32_t idNum)
{
    quint32_t i = 0;
    void *ttlvHead = NULL;

    Quos_logPrintf(APP_OPEN, LL_DBG, "[min] cloud read, idNum:%u", idNum);
    if (0 == idNum)
    {
        Quos_ttlvAddIdBool(&ttlvHead, MIN_DPID_SWITCH, g_switch);
        return ttlvHead;
    }
    for (i = 0; i < idNum; i++)
    {
        if (MIN_DPID_SWITCH == id[i])
        {
            Quos_ttlvAddIdBool(&ttlvHead, MIN_DPID_SWITCH, g_switch);
        }
    }
    return ttlvHead;
}

/* 设备事件回调：配网/联网/连云等状态变化 */
static void minDevEventCb(Qth_devEvent_e event, oprt_ret result)
{
    switch (event)
    {
    case QTH_DEV_EVENT_WIFI_CONFIG:
        Quos_logPrintf(APP_OPEN, LL_DBG, "[min] event WIFI_CONFIG, result:%d", result);
        break;
    case QTH_DEV_EVENT_WIFI_CONNECT:
        Quos_logPrintf(APP_OPEN, LL_DBG, "[min] event WIFI_CONNECT, result:%d", result);
        break;
    case QTH_DEV_EVENT_DMP_CONNECT:
        Quos_logPrintf(APP_OPEN, LL_DBG, "[min] event DMP_CONNECT, result:%d", result);
        if (OPRT_OK == result)
        {
            g_dmpConnected = TRUE;
            Quos_logPrintf(APP_OPEN, LL_DBG, "[min] cloud connected, report first data point");
            minReportSwitch();
        }
        else
        {
            g_dmpConnected = FALSE;
        }
        break;
    case QTH_DEV_EVENT_BLE:
        Quos_logPrintf(APP_OPEN, LL_DBG, "[min] event BLE, result:%d", result);
        break;
    default:
        Quos_logPrintf(APP_OPEN, LL_DBG, "[min] event:%d, result:%d", event, result);
        break;
    }
}

static Qhal_threadRet_t min_main(void *arg)
{
    oprt_ret ret = OPRT_OK;
    Qth_eventCb_t eventCb = {0};

    UNUSED(arg);

    Qhal_system_getResetReason();

    /* 1. 初始化 SDK */
#if (1 == MIN_NET_UPLINK_OS)
    ret = Qth_coreInit();
    if (OPRT_OK != ret)
    {
        Quos_logPrintf(APP_OPEN, LL_ERR, "[min] Qth_coreInit failed:%d", ret);
        QHAL_THREAD_END;
    }
#else
    ret = Qth_devInit();
    if (OPRT_OK != ret)
    {
        Quos_logPrintf(APP_OPEN, LL_ERR, "[min] Qth_devInit failed:%d", ret);
        QHAL_THREAD_END;
    }
#endif

    /* 2. 配置产品信息、服务器、联网参数 */
    ret = Qth_configSetProductInfo(MIN_PK, MIN_PS);
    Quos_logPrintf(APP_OPEN, LL_DBG, "[min] set product info ret:%d", ret);
    ret = Qth_configSetServer(QTH_DEFAULT_SERVERURL_TLS, NULL);
    Quos_logPrintf(APP_OPEN, LL_DBG, "[min] set server ret:%d", ret);

#if (1 == MIN_NET_UPLINK_OS)
    /* 系统已联网（4G 拨号等）：这里只标识当前通道为 LTE（用于设备信息上报），不负责拨号 */
    ret = Qth_configSetCurrPdp(QTH_PDP_TYPE_LTE, 1);
    Quos_logPrintf(APP_OPEN, LL_DBG, "[min] set curr pdp LTE/1 ret:%d", ret);
#else
    if ('\0' != MIN_WIFI_SSID[0])
    {
        ret = Qth_configSetWifiInfo(MIN_WIFI_SSID, MIN_WIFI_PWD, MIN_WIFI_MCC);
        Quos_logPrintf(APP_OPEN, LL_DBG, "[min] set wifi ssid:%s ret:%d", MIN_WIFI_SSID, ret);
    }
    else
    {
        Quos_logPrintf(APP_OPEN, LL_DBG, "[min] wifi info empty, use BLE provisioning");
    }
#endif

    /* 3. 注册事件与物模型回调 */
    eventCb.devEventCb = minDevEventCb;
    eventCb.ttlvRecvCb = minTtlvRecvCb;
    eventCb.ttlvReqCb = minTtlvReqCb;
    Qth_configSetEventCb(eventCb);

    /* 4. 启动 / 连云 */
#if (1 == MIN_NET_UPLINK_OS)
    ret = Qth_coreStart();
    Quos_logPrintf(APP_OPEN, LL_DBG, "[min] Qth_coreStart ret:%d", ret);
    ret = Qth_dmpConnect();
    Quos_logPrintf(APP_OPEN, LL_DBG, "[min] Qth_dmpConnect ret:%d", ret);
#else
    ret = Qth_devStart();
    Quos_logPrintf(APP_OPEN, LL_DBG, "[min] Qth_devStart ret:%d", ret);
#endif

    /* 主循环：连云后定时上报开关状态 */
    while (1)
    {
        Qhal_system_sleepMs(MIN_REPORT_INTERVAL_MS);
        if (TRUE == g_dmpConnected)
        {
            minReportSwitch();
        }
    }
}

void qthsdk_main(void)
{
    Qhal_thread_t thread;

    Qhal_thread_create(&thread, "qth_main", 1024 * 4, QHAL_THREAD_PRIO_MID, min_main, NULL);
}
