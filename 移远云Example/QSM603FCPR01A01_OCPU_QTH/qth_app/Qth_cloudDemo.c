/*************************************************************************
 * @file    Qth_cloudDemo.c
 * @brief   QuecThing (DMP) SDK 最小上云 Demo —— WiFi + BLE / 4G 二合一
 *
 * 运行时用命令行参数选择联网方式：
 *   ./.output/qth_demo.bin --wifi    WiFi + BLE 配网上云
 *   ./.output/qth_demo.bin --4g      4G（系统先拨号，SDK 核心直连）上云
 *   ./.output/qth_demo.bin --help    显示用法
 *
 * --wifi 模式（SDK 设备管理器接管联网：WiFi 连接 + BLE 配网）：
 *   1. Qth_devInit()              初始化 SDK（含 config/kernel/WiFi/BLE HAL）
 *   2. Qth_configSetProductInfo() 填 PK/PS（与云平台产品一致）
 *      Qth_configSetServer()      填 MQTT 服务器地址（默认 TLS）
 *      Qth_configSetWifiInfo()    可选：直接写入 WiFi 账号密码；不填则走 BLE 配网
 *   3. Qth_configSetEventCb()     注册事件 / 物模型回调
 *   4. Qth_devStart()             连 WiFi -> 连 DMP（MQTT over TLS）
 *
 * --4g 模式（系统拨号 4G + SDK 核心直连）：
 *   当前工程预编译的 libqthsdk.a 为 WiFi/BLE 版（CONFIG_CLOUD_ENABLE_LTE=0，
 *   库内无 LTE 网络管理器，qhal_cell.c 为空桩），不能用 Qth_devStart() 让 SDK
 *   自己拨 4G。因此由系统负责 4G 联网（板上 EC200A 拨号），SDK 只用 Linux
 *   socket 走系统默认路由连云，完全不初始化 WiFi/BLE HAL：
 *   1. Qth_coreInit()             初始化 SDK 内核
 *   2. Qth_configSetProductInfo() / Qth_configSetServer()
 *      Qth_configSetCurrPdp()     仅标识通道类型为 LTE（设备信息上报用），不负责拨号
 *   3. Qth_configSetEventCb()     注册事件 / 物模型回调
 *   4. Qth_coreStart() + Qth_dmpConnect()   连云（MQTT over TLS）
 *
 * 两种模式连云成功后均立即上报 DP1（bool 开关），此后每 30s 上报一次。
 *
 * 编译（工程根目录）：
 *   make DEMO
 *   make DEMO EXTRA_CFLAGS='-DDEMO_PK=\"...\" -DDEMO_PS=\"...\"'
 *   make DEMO EXTRA_CFLAGS='-DDEMO_WIFI_SSID=\"MyWiFi\" -DDEMO_WIFI_PWD=\"12345678\"'
 *
 * 运行（板端）：
 *   sudo ./.output/qth_demo.bin --wifi     # WiFi 模式需 root（写 /etc/wpa_supplicant.conf）
 *   ./.output/qth_demo.bin --4g            # 先系统拨号：printf 'AT+QNETDEVCTL=1,1,1\r' > /dev/ttyUSB2
 *************************************************************************/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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

/* main_oc.c 中 int main(int argc, char **argv) 保存的命令行参数 */
extern int qth_mainArgc;
extern char **qth_mainArgv;

/* ===== 1. 产品信息：与云平台创建的产品保持一致 ===== */
#ifndef DEMO_PK
#define DEMO_PK "p11AkT"
#endif
#ifndef DEMO_PS
#define DEMO_PS "dkpsWWRrbFFqbGR4"
#endif

/* ===== 2. WiFi 配网信息（仅 --wifi 模式使用）=====
 *  - 填入 SSID/密码：上电后直接连云（推荐，无需 App 配网）
 *  - 保持空字符串 ""：不写 WiFi 信息，SDK 进入 BLE 配网，
 *    用移远 QuecThing App 通过蓝牙下发 SSID/密码
 */
#ifndef DEMO_WIFI_SSID
#define DEMO_WIFI_SSID ""
#endif
#ifndef DEMO_WIFI_PWD
#define DEMO_WIFI_PWD ""
#endif
#ifndef DEMO_WIFI_MCC
#define DEMO_WIFI_MCC 0 /* 0 = 默认(中国) */
#endif

/* ===== 3. 物模型 (TSL) 数据点 ===== */
#define DEMO_DPID_SWITCH 1 /* bool 类型开关，与产品物模型一致 */

/* 连云后定时上报周期（毫秒） */
#ifndef DEMO_REPORT_INTERVAL_MS
#define DEMO_REPORT_INTERVAL_MS (30 * 1000)
#endif

typedef enum
{
    DEMO_MODE_NONE = 0,
    DEMO_MODE_WIFI,
    DEMO_MODE_4G,
    DEMO_MODE_HELP,
} Demo_mode_e;

static Demo_mode_e g_demoMode = DEMO_MODE_NONE;
static qbool g_dmpConnected = FALSE;
static qbool g_switch = TRUE;

static const char *demoTag(void)
{
    return (DEMO_MODE_WIFI == g_demoMode) ? "wifi" : "4g";
}

static void demoPrintUsage(const char *prog)
{
    printf("Usage: %s <--wifi | --4g>\n", (NULL != prog) ? prog : "qth_demo");
    printf("  --wifi, -w   WiFi + BLE provisioning, connect via Qth_devStart()\n");
    printf("  --4g, -l     4G via system dial-up, connect via Qth_dmpConnect()\n");
    printf("  --help, -h   Show this help\n");
    printf("Examples:\n");
    printf("  %s --wifi\n", (NULL != prog) ? prog : "./qth_demo");
    printf("  %s --4g\n", (NULL != prog) ? prog : "./qth_demo");
}

/* 解析命令行：--wifi / --4g（也接受 -w / -l / --lte / --help / -h） */
static Demo_mode_e demoParseArgs(void)
{
    int i;
    Demo_mode_e mode = DEMO_MODE_NONE;

    if ((NULL == qth_mainArgv) || (qth_mainArgc <= 1))
    {
        return DEMO_MODE_NONE;
    }

    for (i = 1; i < qth_mainArgc; i++)
    {
        const char *arg = qth_mainArgv[i];

        if (NULL == arg)
        {
            continue;
        }
        if ((0 == strcmp(arg, "--wifi")) || (0 == strcmp(arg, "-w")))
        {
            mode = DEMO_MODE_WIFI;
        }
        else if ((0 == strcmp(arg, "--4g")) || (0 == strcmp(arg, "--lte")) || (0 == strcmp(arg, "-l")))
        {
            mode = DEMO_MODE_4G;
        }
        else if ((0 == strcmp(arg, "--help")) || (0 == strcmp(arg, "-h")))
        {
            return DEMO_MODE_HELP;
        }
        else
        {
            printf("Unknown argument: %s\n", arg);
            return DEMO_MODE_NONE;
        }
    }
    return mode;
}

static void demoSendCb(quint16_t pkgId, qbool result)
{
    Quos_logPrintf(APP_OPEN, LL_DBG, "[%s] send cb, pkgId:%u result:%d", demoTag(), pkgId, result);
}

/* 上报一个物模型数据点：DP1 = 开关状态 */
static void demoReportSwitch(void)
{
    void *ttlvHead = NULL;
    quint16_t pkgId = 0;
    oprt_ret ret = OPRT_OK;

    Quos_ttlvAddIdBool(&ttlvHead, DEMO_DPID_SWITCH, g_switch);
    ret = Qth_cmdSendTsl(QTH_SEND_AT_LEAST_ONCE, ttlvHead, &pkgId, demoSendCb);
    Quos_logPrintf(APP_OPEN, LL_DBG, "[%s] report DP%d=%d, ret:%d, pkgId:%u",
                   demoTag(), DEMO_DPID_SWITCH, g_switch, ret, pkgId);
    Quos_ttlvFree(&ttlvHead);
}

/* 云端下发写数据（物模型 Set）：更新本地开关状态 */
static void demoTtlvRecvCb(void *ttlvHead)
{
    qbool value = FALSE;

    if (Quos_ttlvGetIdBool(ttlvHead, DEMO_DPID_SWITCH, &value))
    {
        g_switch = value;
        Quos_logPrintf(APP_OPEN, LL_DBG, "[%s] cloud write DP%d = %d", demoTag(), DEMO_DPID_SWITCH, g_switch);
    }
    else
    {
        Quos_logPrintf(APP_OPEN, LL_WARN, "[%s] cloud write: unknown ttlv", demoTag());
    }
}

/* 云端下发读数据（物模型 Get）：返回当前数据点 */
static void *demoTtlvReqCb(quint16_t id[], quint32_t idNum)
{
    quint32_t i = 0;
    void *ttlvHead = NULL;

    Quos_logPrintf(APP_OPEN, LL_DBG, "[%s] cloud read, idNum:%u", demoTag(), idNum);
    if (0 == idNum)
    {
        Quos_ttlvAddIdBool(&ttlvHead, DEMO_DPID_SWITCH, g_switch);
        return ttlvHead;
    }
    for (i = 0; i < idNum; i++)
    {
        if (DEMO_DPID_SWITCH == id[i])
        {
            Quos_ttlvAddIdBool(&ttlvHead, DEMO_DPID_SWITCH, g_switch);
        }
    }
    return ttlvHead;
}

/* 设备事件回调：配网 / 连路由 / 连云等状态变化
 * 注：--4g 模式不走设备管理器，不会产生 WIFI/BLE 事件，主要处理 DMP_CONNECT。
 */
static void demoDevEventCb(Qth_devEvent_e event, oprt_ret result)
{
    switch (event)
    {
    case QTH_DEV_EVENT_WIFI_CONFIG:
        Quos_logPrintf(APP_OPEN, LL_DBG, "[%s] event WIFI_CONFIG, result:%d", demoTag(), result);
        break;
    case QTH_DEV_EVENT_WIFI_CONNECT:
        Quos_logPrintf(APP_OPEN, LL_DBG, "[%s] event WIFI_CONNECT, result:%d", demoTag(), result);
        break;
    case QTH_DEV_EVENT_DMP_CONNECT:
        Quos_logPrintf(APP_OPEN, LL_DBG, "[%s] event DMP_CONNECT, result:%d", demoTag(), result);
        if (OPRT_OK == result)
        {
            g_dmpConnected = TRUE;
            Quos_logPrintf(APP_OPEN, LL_DBG, "[%s] cloud connected, report first data point", demoTag());
            demoReportSwitch();
        }
        else
        {
            g_dmpConnected = FALSE;
        }
        break;
    case QTH_DEV_EVENT_BLE:
        Quos_logPrintf(APP_OPEN, LL_DBG, "[%s] event BLE, result:%d", demoTag(), result);
        break;
    default:
        Quos_logPrintf(APP_OPEN, LL_DBG, "[%s] event:%d, result:%d", demoTag(), event, result);
        break;
    }
}

static Qhal_threadRet_t demo_main(void *arg)
{
    oprt_ret ret = OPRT_OK;
    Qth_eventCb_t eventCb = {0};

    UNUSED(arg);

    Qhal_system_getResetReason();

    /* 1. 初始化 SDK：--wifi 走设备管理器（含 WiFi/BLE HAL），--4g 只初始化内核 */
    if (DEMO_MODE_WIFI == g_demoMode)
    {
        ret = Qth_devInit();
        if (OPRT_OK != ret)
        {
            Quos_logPrintf(APP_OPEN, LL_ERR, "[%s] Qth_devInit failed:%d", demoTag(), ret);
            QHAL_THREAD_END;
        }
    }
    else
    {
        ret = Qth_coreInit();
        if (OPRT_OK != ret)
        {
            Quos_logPrintf(APP_OPEN, LL_ERR, "[%s] Qth_coreInit failed:%d", demoTag(), ret);
            QHAL_THREAD_END;
        }
    }

    /* 2. 公共配置：产品信息、服务器 */
    ret = Qth_configSetProductInfo(DEMO_PK, DEMO_PS);
    Quos_logPrintf(APP_OPEN, LL_DBG, "[%s] set product info ret:%d", demoTag(), ret);
    ret = Qth_configSetServer(QTH_DEFAULT_SERVERURL_TLS, NULL);
    Quos_logPrintf(APP_OPEN, LL_DBG, "[%s] set server ret:%d", demoTag(), ret);

    /* 3. 模式相关配置 */
    if (DEMO_MODE_WIFI == g_demoMode)
    {
        if ('\0' != DEMO_WIFI_SSID[0])
        {
            ret = Qth_configSetWifiInfo(DEMO_WIFI_SSID, DEMO_WIFI_PWD, DEMO_WIFI_MCC);
            Quos_logPrintf(APP_OPEN, LL_DBG, "[%s] set wifi ssid:%s ret:%d", demoTag(), DEMO_WIFI_SSID, ret);
        }
        else
        {
            Quos_logPrintf(APP_OPEN, LL_DBG, "[%s] wifi info empty, use BLE provisioning", demoTag());
        }
    }
    else
    {
        /* 系统已联网（4G 拨号）：只标识当前通道为 LTE，不负责拨号 */
        ret = Qth_configSetCurrPdp(QTH_PDP_TYPE_LTE, 1);
        Quos_logPrintf(APP_OPEN, LL_DBG, "[%s] set curr pdp LTE/1 ret:%d", demoTag(), ret);
    }

    /* 4. 注册事件与物模型回调 */
    eventCb.devEventCb = demoDevEventCb;
    eventCb.ttlvRecvCb = demoTtlvRecvCb;
    eventCb.ttlvReqCb = demoTtlvReqCb;
    Qth_configSetEventCb(eventCb);

    /* 5. 启动连接 */
    if (DEMO_MODE_WIFI == g_demoMode)
    {
        ret = Qth_devStart();
        Quos_logPrintf(APP_OPEN, LL_DBG, "[%s] Qth_devStart ret:%d", demoTag(), ret);
    }
    else
    {
        ret = Qth_coreStart();
        Quos_logPrintf(APP_OPEN, LL_DBG, "[%s] Qth_coreStart ret:%d", demoTag(), ret);
        ret = Qth_dmpConnect();
        Quos_logPrintf(APP_OPEN, LL_DBG, "[%s] Qth_dmpConnect ret:%d", demoTag(), ret);
    }

    /* 主循环：连云后定时上报开关状态 */
    while (1)
    {
        Qhal_system_sleepMs(DEMO_REPORT_INTERVAL_MS);
        if (TRUE == g_dmpConnected)
        {
            demoReportSwitch();
        }
    }
}

void qthsdk_main(void)
{
    Qhal_thread_t thread;
    Demo_mode_e mode = DEMO_MODE_NONE;
    const char *prog = "qth_demo";

    if ((NULL != qth_mainArgv) && (NULL != qth_mainArgv[0]) && ('\0' != qth_mainArgv[0][0]))
    {
        prog = qth_mainArgv[0];
    }

    mode = demoParseArgs();
    if (DEMO_MODE_HELP == mode)
    {
        demoPrintUsage(prog);
        exit(0);
    }
    if (DEMO_MODE_NONE == mode)
    {
        demoPrintUsage(prog);
        printf("\nError: please specify mode: --wifi or --4g\n");
        exit(1);
    }

    g_demoMode = mode;
    /* 注意：Quos_logPrintf 需等 SDK 初始化（Qth_coreInit/Qth_devInit 内的 Quos_logInit）之后才能调用，
     * 这里在创建线程前先用 printf 打印所选模式 */
    printf("[%s] mode=%s, create demo thread\n", demoTag(), (DEMO_MODE_WIFI == mode) ? "--wifi" : "--4g");
    fflush(stdout);

    Qhal_thread_create(&thread, "qth_demo", 1024 * 4, QHAL_THREAD_PRIO_MID, demo_main, NULL);
}
