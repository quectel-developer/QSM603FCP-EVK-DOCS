#include "qth_core.h"
#include "qth_config.h"
#if (1 == CONFIG_CLOUD_ENABLE_DMPNTP)
#include "qth_dmpNtp.h"
#endif /* CONFIG_CLOUD_ENABLE_DMPNTP */
#if (1 == CONFIG_CLOUD_ENABLE_DMPLOC)
#include "qth_dmpLoc.h"
#endif /* CONFIG_CLOUD_ENABLE_DMPLOC */
#if (0 != CONFIG_CLOUD_ENABLE_DMPOTA)
#include "qth_dmpOta.h"
#endif /* CONFIG_CLOUD_ENABLE_DMPOTA */
#if (1 == CONFIG_CLOUD_ENABLE_DMPRRPC)
#include "qth_dmpRrpc.h"
#endif /* CONFIG_CLOUD_ENABLE_DMPRRPC */
#if (1 == CONFIG_CLOUD_ENABLE_DMPSHADOW)
#include "qth_dmpShadow.h"
#endif /* CONFIG_CLOUD_ENABLE_DMPSHADOW */
#if (1 == CONFIG_CLOUD_ENABLE_DMPDESIRED)
#include "qth_dmpDesired.h"
#endif /* CONFIG_CLOUD_ENABLE_DMPDESIRED */
#if (1 == CONFIG_CLOUD_ENABLE_TSL || 1 == CONFIG_CLOUD_ENABLE_TRANS)
#include "qth_bus.h"
#endif /* CONFIG_CLOUD_ENABLE_TSL || CONFIG_CLOUD_ENABLE_TRANS */
#if (1 == CONFIG_CLOUD_ENABLE_DMPCONN)
#include "qth_dmpConn.h"
#endif /* CONFIG_CLOUD_ENABLE_DMPCONN */
#if (1 == CONFIG_CLOUD_ENABLE_DMPUSRTOPIC)
#include "qth_dmpSend.h"
#endif /* CONFIG_CLOUD_ENABLE_DMPUSRTOPIC */
#include "qth_errorCode.h"
#include "quos_kernel.h"
#include "quos_ansic.h"
#include "quos_log.h"
#include "quos_tools.h"
#include "quos_ttlv.h"
#include "quos_swTimer.h"
#include "quos_memory.h"
#if (0 != CONFIG_CLOUD_ENABLE_DMPOTA)
#include "quos_workq.h"
#endif /* CONFIG_CLOUD_ENABLE_DMPOTA */
#include "qhal_system.h"
#include "qhal_types.h"
#include "qhal_memory.h"
#include "qhal_thread.h"
#if (1 == CONFIG_CLOUD_ENABLE_NETWORK)
#include "qth_dev.h"
#endif /* CONFIG_CLOUD_ENABLE_NETWORK */
#if (1 == CONFIG_CLOUD_ENABLE_BLE && 1 == CONFIG_CLOUD_ENABLE_BLE_CONTROL)
#include "qth_timeAligned.h"
#endif /* CONFIG_CLOUD_ENABLE_BLE && CONFIG_CLOUD_ENABLE_BLE_CONTROL */
#if (1 == CONFIG_CLOUD_ENABLE_WIFI)
#include "qhal_wifi_station.h"
#include "qth_wifi.h"
#endif /* CONFIG_CLOUD_ENABLE_WIFI */

#define CONFIG_APP_DEMO_OPEN_RESET_KEY_ENABLE 0
#define APPS_OPEN LL_DBG
/******************  demo config  ******************/
#if (1 == CONFIG_CLOUD_ENABLE_DMPTYPE)
#define DEMO_PK "p11x4T"
#define DEMO_PS "NWtyVXFtWDB6d0hJ"
#elif (2 == CONFIG_CLOUD_ENABLE_DMPTYPE)
#define DEMO_PK "p11CPh"
#define DEMO_PS "TVN3dzFQUHYyb3J0"
#endif /* CONFIG_CLOUD_ENABLE_DMPTYPE */

#define DEMO_MCU1_IDENTITY "MCU1"
#define DEMO_MCU1_VERSION "0.0.5"
#define DEMO_MCU2_IDENTITY "MCU2"
#define DEMO_MCU2_VERSION "0.0.5"

/******************  OTA mode switch  ******************/
/* 
    0 = SDK代下载模式(QTH_SOTA_DOWN_TYPE_MODULE，默认模式)
    1 = 应用自行下载模式(QTH_SOTA_DOWN_TYPE_MCU) */
#define DEMO_OTA_SELF_DOWNLOAD 0

#if (0 != CONFIG_CLOUD_ENABLE_DMPOTA) && (1 == DEMO_OTA_SELF_DOWNLOAD)
/* 应用自行下载模式：暂存 sotaInfoCb 透传的固件信息 */
typedef struct
{
    char identity[32];
    char url[512];
    char md5[33];
    char sha256[65];
    char dstVer[32];
    quint32_t fileSize;
} app_otaSelfCtx_t;
static app_otaSelfCtx_t g_otaSelfCtx;
#endif /* CONFIG_CLOUD_ENABLE_DMPOTA && DEMO_OTA_SELF_DOWNLOAD */

/******************  demo config  ******************/
#define DPID_SWITCH 1
#define DPID_MODE 2
#define DPID_BRIGHT_VALUE 3
#define DPID_TEMP_VALUE 4
#define DPID_COLOR_DATA 5
#define DPID_COLOR_BRIGHT 6
#define DPID_SCENE 7
#define DPID_TEST_FLOAT 8
#define DPID_SCENE_DEL 9
#define DPID_MUSIC 10
#define DPID_TEST_TEXT 12
#define DPID_TEST_DOUBLE 13
#define DPID_TEST_RAW 14
#define DPID_TEST_ARRAY 15
#define DPID_TEST_STRUCT 16
#define DPID_TEST_DATE 17

static qbool g_onoff = FALSE;
static quint32_t g_mode = 2;
static quint32_t g_bright = 100;
static quint32_t g_temperature = 200;
static qint32_t g_color = 10000;
static quint32_t g_color_bright = 500;
static quint32_t g_scene = 7;
static quint32_t g_scene_del = 9;
static quint32_t g_music = 10;
static char g_text[17] = {0};
static double g_double = 0.0;
static double g_float = 0.0;
static quint8_t g_raw[8] = {0};
static quint32_t g_rawLen = 0;
static quint64_t g_date = 0;

typedef struct
{
    quint8_t id;
    qint32_t value;
} intArray_t;
static intArray_t g_array[10] = {0};
static quint32_t g_arrayNum = 0;

typedef struct
{
    quint8_t boolId;
    qbool boolValue;
    quint8_t enumId;
    quint32_t enumValue;
    quint8_t intId;
    qint32_t intValue;
    quint8_t floatId;
    double floatValue;
    quint8_t doubleId;
    double doubleValue;
    quint8_t dateId;
    quint64_t dataValue;
    quint8_t textId;
    char textValue[17];
    quint8_t rawId;
    quint8_t rawValue[8];
    quint32_t rawValueLen;
} struct_t;
static struct_t g_struct = {0};

static Qth_mcuInfo_t mcuList[2] = {0};

#if (0 != CONFIG_CLOUD_ENABLE_DMPOTA)
/* SDK 代下载模式：暂存 sotaInfoCb 中获取的目标版本号 */
static char g_sotaDstVer[2][32] = {{0}};
#endif /* CONFIG_CLOUD_ENABLE_DMPOTA */

#if (1 == CONFIG_CLOUD_ENABLE_DMPNTP)
void ntpDataCb(quint16_t pkgId, Qth_ntpInfo_t *ntpInfo)
{
    Quos_logPrintf(APPS_OPEN, LL_DBG, "recv ntp info, pkgId:%u", pkgId);
    Quos_logPrintf(APPS_OPEN, LL_DBG, "%04d-%02d-%02d %02d:%02d:%02d.%03u, %s, %s",
                   ntpInfo->tm.tm_year, ntpInfo->tm.tm_mon + 1, ntpInfo->tm.tm_mday, ntpInfo->tm.tm_hour, ntpInfo->tm.tm_min, ntpInfo->tm.tm_sec, (quint32_t)(ntpInfo->timestamp % 1000),
                   ntpInfo->timezone, Quos_logInt64ToString(ntpInfo->timestamp));
    Quos_timeSetUnix(ntpInfo->timestamp);
}
#endif /* CONFIG_CLOUD_ENABLE_DMPNTP */
void sendCb(quint16_t pkgId, qbool result)
{
    Quos_logPrintf(APPS_OPEN, LL_DBG, "recv send event, pkgId:%u, result:%d", pkgId, result);
}

void ttlv_handle(const void *ttlvHead)
{
    quint32_t i = 0, count = 0;
    uint16_t id = 0;
    Quos_dpDataType_e type = 0;
    void *node = NULL;
    qbool boolValue = FALSE;
    double doubleValue = 0.0;
    qint64_t intValue = 0;
    char *textData = NULL;
    quint8_t *rawData = NULL;
    quint32_t rawDataLen = 0;
    void *arrayData = NULL;
    void *arrayItem = NULL;
    quint32_t arrayIndex = 0;
    uint16_t arrayItemId = 0;
    Quos_dpDataType_e arrayItemType = 0;
    void *structData = NULL;
    void *structItem = NULL;
    quint32_t structIndex = 0;
    uint16_t structItemId = 0;
    Quos_dpDataType_e structItemType = 0;

    count = Quos_ttlvGetCount(ttlvHead);
    for (i = 0; i < count; i++)
    {
        node = Quos_ttlvGetNode(ttlvHead, i, &id, &type);
        if (node)
        {
            switch (id)
            {
            case DPID_SWITCH:
                Quos_ttlvGetNodeBool(node, &boolValue);
                Quos_logPrintf(APPS_OPEN, LL_DBG, "recv onoff id:%u bool:%u", id, boolValue);
                g_onoff = boolValue;
                break;
            case DPID_MODE:
                Quos_ttlvGetNodeInt(node, &intValue);
                Quos_logPrintf(APPS_OPEN, LL_DBG, "recv mode id:%u int:%s", id, Quos_logInt64ToString(intValue));
                g_mode = intValue;
                break;
            case DPID_BRIGHT_VALUE:
                Quos_ttlvGetNodeInt(node, &intValue);
                Quos_logPrintf(APPS_OPEN, LL_DBG, "recv bright id:%u int:%s", id, Quos_logInt64ToString(intValue));
                g_bright = intValue;
                break;
            case DPID_TEMP_VALUE:
                Quos_ttlvGetNodeInt(node, &intValue);
                Quos_logPrintf(APPS_OPEN, LL_DBG, "recv temperature id:%u int:%s", id, Quos_logInt64ToString(intValue));
                g_temperature = intValue;
                break;
            case DPID_COLOR_DATA:
                Quos_ttlvGetNodeInt(node, &intValue);
                Quos_logPrintf(APPS_OPEN, LL_DBG, "recv color id:%u int:%s", id, Quos_logInt64ToString(intValue));
                g_color = intValue;

                if (1001 == g_color)
                {
#if (1 == CONFIG_CLOUD_ENABLE_DMPLOC)
                    Qth_locSendOutsideLocation((char *)"$GPGGA,095029.82,3012.5500,N,12012.7273,E,1,8,1.098,42.110,M,,M,,*70", NULL, NULL);
#endif /* CONFIG_CLOUD_ENABLE_DMPLOC */
                }
                else if (1002 == g_color)
                {
#if (1 == CONFIG_CLOUD_ENABLE_DMPNTP)
                    Qth_ntpSetResultCb(ntpDataCb);
                    Qth_ntpSendNtpReq(NULL, NULL);
#endif /* CONFIG_CLOUD_ENABLE_DMPNTP */
                }
                else if (1003 == g_color)
                {
                    Qth_coreReset();
                }
                else if (1005 == g_color)
                {
#if (1 == CONFIG_CLOUD_ENABLE_DMPLOC)
                    quint16_t pkgId = 0;
                    Qth_locSendInsideLocation(&pkgId, sendCb);
                    Quos_logPrintf(APPS_OPEN, LL_DBG, "pkgId:%u", pkgId);
#endif /* CONFIG_CLOUD_ENABLE_DMPLOC */
                }
                else if (1006 == g_color)
                {
#if (1 == CONFIG_CLOUD_ENABLE_DMPLOC)
                    /* KV(TTLV)格式LBS定位上报：外部数据，用户填充基站信息数组
                       数据来源OpenCelliD公开基站库：广西南宁市江南区(约108.27E,22.78N)，同一LAC两个UMTS小区 */
                    quint16_t locPkgId = 0;
                    Qth_locLbs_t lbsArr[2] = {0};
                    lbsArr[0].cellType = QTH_LOC_CELL_TYPE_WCDMA;
                    lbsArr[0].mcc = 460;
                    lbsArr[0].mnc = 1;
                    lbsArr[0].lac = 59138;
                    lbsArr[0].cellId = 128070226;
                    lbsArr[0].rssi = -52;
                    lbsArr[1].cellType = QTH_LOC_CELL_TYPE_WCDMA;
                    lbsArr[1].mcc = 460;
                    lbsArr[1].mnc = 1;
                    lbsArr[1].lac = 59138;
                    lbsArr[1].cellId = 128071597;
                    lbsArr[1].rssi = -65;
                    oprt_ret locRet = Qth_locLbsReport(lbsArr, 2, &locPkgId, sendCb);
                    Quos_logPrintf(APPS_OPEN, LL_DBG, "LBS report ret:%d pkgId:%u", locRet, locPkgId);
#endif /* CONFIG_CLOUD_ENABLE_DMPLOC */
                }
                else if (1007 == g_color)
                {
#if (1 == CONFIG_CLOUD_ENABLE_DMPLOC)
#if (1 == CONFIG_CLOUD_ENABLE_WIFI)
                    /* KV(TTLV)格式WiFi定位上报：扫描周边热点，用实测mac/rssi上报（最多6个） */
                    extern oprt_ret Qth_wifiAdptScanApInfo(char *ssid, Qhal_wifi_apInfo_t **ap_ary, quint32_t *num);
                    quint16_t locPkgId = 0;
                    Qth_locWifi_t wifiArr[QTH_LOC_MAX_WIFI_COUNT] = {0};
                    Qhal_wifi_apInfo_t *apInfo = NULL;
                    quint32_t apCount = 0, apIdx = 0, cnt = 0;
                    oprt_ret locRet = Qth_wifiAdptScanApInfo(NULL, &apInfo, &apCount);
                    if (OPRT_OK == locRet)
                    {
                        for (apIdx = 0; apIdx < apCount && cnt < QTH_LOC_MAX_WIFI_COUNT; apIdx++)
                        {
                            if (0 == apInfo[apIdx].s_len || apInfo[apIdx].s_len > QHAL_WIFI_SSID_LEN ||
                                '\0' == apInfo[apIdx].ssid[0])
                            {
                                continue; /* 过滤ssid为空的热点 */
                            }
                            apInfo[apIdx].ssid[apInfo[apIdx].s_len] = '\0'; /* 驱动返回的ssid可能无结束符，强制终止 */
                            HAL_SNPRINTF(wifiArr[cnt].mac, sizeof(wifiArr[cnt].mac), "%02X:%02X:%02X:%02X:%02X:%02X",
                                         apInfo[apIdx].bssid[0], apInfo[apIdx].bssid[1], apInfo[apIdx].bssid[2],
                                         apInfo[apIdx].bssid[3], apInfo[apIdx].bssid[4], apInfo[apIdx].bssid[5]);
                            HAL_SNPRINTF(wifiArr[cnt].ssid, sizeof(wifiArr[cnt].ssid), "%s", apInfo[apIdx].ssid);
                            wifiArr[cnt].rssi = apInfo[apIdx].rssi;
                            cnt++;
                        }
                        QUOS_FREE(apInfo);
                    }
                    if (cnt > 0)
                    {
                        locRet = Qth_locWifiReport(wifiArr, cnt, &locPkgId, sendCb);
                        Quos_logPrintf(APPS_OPEN, LL_DBG, "WiFi report ret:%d pkgId:%u count:%u", locRet, locPkgId, cnt);
                    }
                    else
                    {
                        Quos_logPrintf(APPS_OPEN, LL_ERR, "no AP scanned, scanRet:%d apCount:%u", locRet, apCount);
                    }
#endif /* CONFIG_CLOUD_ENABLE_WIFI */
#endif /* CONFIG_CLOUD_ENABLE_DMPLOC */
                }
                else if (1008 == g_color)
                {
#if (1 == CONFIG_CLOUD_ENABLE_DMPLOC)
                    /* KV(TTLV)格式GNSS定位上报：TTLV构造数据（经纬度用FLOAT，日期/时间/卫星数用INT），
                       定位类型QTH_TTLVID_LOC_TYPE由SDK自动添加，gnssTtlv资源由SDK内部释放
                       格式要求：UTC日期8位yyyyMMdd、UTC时间6位hhmmss、经纬度为度分格式（ddmm.mmmm，正数）
                       数据来源IGS国际GNSS跟踪站BJFS北京房山站公开坐标（115.8925E/39.6086N，椭球高约87m，固定基准站）
                       经度115.8925度=115度53.55分->11553.5500，纬度39.6086度=39度36.516分->3936.5160 */
                    quint16_t locPkgId = 0;
                    void *gnssTtlv = NULL;
                    if (TRUE == Quos_timeIsSet()) /* 系统时间已同步，上报当前UTC时间，确保平台按时间刷新位置 */
                    {
                        quint64_t unixMs = 0;
                        Quos_timeGetUnix(&unixMs);
                        Quos_tm_t tm = Quos_gmtime((quint32_t)(unixMs / 1000));
                        Quos_ttlvAddIdInt(&gnssTtlv, QTH_TTLVID_UTC_DATE,
                                          tm.tm_year * 10000 + (tm.tm_mon + 1) * 100 + tm.tm_mday);
                        Quos_ttlvAddIdInt(&gnssTtlv, QTH_TTLVID_UTC_TIME,
                                          tm.tm_hour * 10000 + tm.tm_min * 100 + tm.tm_sec);
                    }
                    else /* 时间未同步时使用固定时间兜底 */
                    {
                        Quos_ttlvAddIdInt(&gnssTtlv, QTH_TTLVID_UTC_DATE, 20261029);
                        Quos_ttlvAddIdInt(&gnssTtlv, QTH_TTLVID_UTC_TIME, 040000);
                    }
                    Quos_ttlvAddIdFloat(&gnssTtlv, QTH_TTLVID_LONGITUDE, 11553.5500);
                    Quos_ttlvAddIdFloat(&gnssTtlv, QTH_TTLVID_LATITUDE, 3936.5160);
                    Quos_ttlvAddIdFloat(&gnssTtlv, QTH_TTLVID_ALTITUDE, 87.4);
                    Quos_ttlvAddIdInt(&gnssTtlv, QTH_TTLVID_SAT_NUM, 12);
                    Quos_ttlvAddIdFloat(&gnssTtlv, QTH_TTLVID_GROUND_SPEED, 0);
                    oprt_ret locRet = Qth_locGnssReport(gnssTtlv, &locPkgId, sendCb);
                    Quos_logPrintf(APPS_OPEN, LL_DBG, "GNSS report ret:%d pkgId:%u", locRet, locPkgId);
#endif /* CONFIG_CLOUD_ENABLE_DMPLOC */
                }
                else if (1009 == g_color)
                {
#if (1 == CONFIG_CLOUD_ENABLE_DMPLOC)
                    /* KV(TTLV)格式WiFi定位上报：内部数据，loc=NULL且count=0，SDK自动扫描热点，最多6个 */
                    quint16_t locPkgId = 0;
                    oprt_ret locRet = Qth_locWifiReport(NULL, 0, &locPkgId, sendCb);
                    Quos_logPrintf(APPS_OPEN, LL_DBG, "WiFi inside report ret:%d pkgId:%u", locRet, locPkgId);
#endif /* CONFIG_CLOUD_ENABLE_DMPLOC */
                }
                else if (1010 == g_color)
                {
#if (1 == CONFIG_CLOUD_ENABLE_DMPLOC)
                    /* KV(TTLV)格式LBS定位上报：内部数据，loc=NULL且count=0，SDK经蜂窝适配(Qth_lteAdptGetCellInfo)
                       自动获取服务小区+邻区信息，最多6个；需LTE功能开启(CONFIG_CLOUD_ENABLE_LTE=1)，
                       纯WiFi配置下返回OPRT_QTH_LOC_GET_INSIDE_FAILED */
                    quint16_t locPkgId = 0;
                    oprt_ret locRet = Qth_locLbsReport(NULL, 0, &locPkgId, sendCb);
                    Quos_logPrintf(APPS_OPEN, LL_DBG, "LBS inside report ret:%d pkgId:%u", locRet, locPkgId);
#endif /* CONFIG_CLOUD_ENABLE_DMPLOC */
                }
                else if (1011 == g_color)
                {
#if (1 == CONFIG_CLOUD_ENABLE_DMPLOC)
                    /* KV(TTLV)格式GNSS定位上报：内部数据，gnssTtlv=NULL，SDK经GNSS HAL(Qhal_gnss_get_rawData)获取NMEA并自动解析
                       （RMC语句提供日期/时间/经纬度/速率/航向，GGA语句提供卫星数/HDOP/海拔），
                       需平台实现qhal_gnss.c(可选HAL接口，未实现时返回OPRT_NOT_SUPPORTED) */
                    quint16_t locPkgId = 0;
                    oprt_ret locRet = Qth_locGnssReport(NULL, &locPkgId, sendCb);
                    Quos_logPrintf(APPS_OPEN, LL_DBG, "GNSS inside report ret:%d pkgId:%u", locRet, locPkgId);
#endif /* CONFIG_CLOUD_ENABLE_DMPLOC */
                }
                break;
            case DPID_COLOR_BRIGHT:
                Quos_ttlvGetNodeInt(node, &intValue);
                Quos_logPrintf(APPS_OPEN, LL_DBG, "recv color_bright id:%u int:%s", id, Quos_logInt64ToString(intValue));
                g_color_bright = intValue;
                break;
            case DPID_SCENE:
                Quos_ttlvGetNodeInt(node, &intValue);
                Quos_logPrintf(APPS_OPEN, LL_DBG, "recv scene id:%u int:%s", id, Quos_logInt64ToString(intValue));
                g_scene = intValue;
                break;
            case DPID_TEST_FLOAT:
                Quos_ttlvGetNodeFloat(node, &doubleValue);
                Quos_logPrintf(APPS_OPEN, LL_DBG, "recv test_float id:%u float:%f", id, doubleValue);
                g_float = doubleValue;
                break;
            case DPID_SCENE_DEL:
                Quos_ttlvGetNodeInt(node, &intValue);
                Quos_logPrintf(APPS_OPEN, LL_DBG, "recv scene_del id:%u int:%s", id, Quos_logInt64ToString(intValue));
                g_scene_del = intValue;
                break;
            case DPID_MUSIC:
                Quos_ttlvGetNodeInt(node, &intValue);
                Quos_logPrintf(APPS_OPEN, LL_DBG, "recv music id:%u int:%s", id, Quos_logInt64ToString(intValue));
                g_music = intValue;
                break;
            case DPID_TEST_TEXT:
                Quos_ttlvGetNodeText(node, &textData);
                Quos_logPrintf(APPS_OPEN, LL_DBG, "recv test_text id:%u text:%s", id, textData);
                Quos_memset(g_text, 0, sizeof(g_text));
                Quos_memmove(g_text, textData, Quos_strlen(textData));
                break;
            case DPID_TEST_DOUBLE:
                Quos_ttlvGetNodeFloat(node, &doubleValue);
                Quos_logPrintf(APPS_OPEN, LL_DBG, "recv test_double id:%u double:%f", id, doubleValue);
                g_double = doubleValue;
                break;
            case DPID_TEST_RAW:
                rawDataLen = Quos_ttlvGetNodeRaw(node, &rawData);
                Quos_logPrintf(APPS_OPEN, LL_DBG, "recv test_raw id:%u", id);
                Quos_logHexDump(APPS_OPEN, LL_DBG, "data", rawData, rawDataLen);
                g_rawLen = (rawDataLen > sizeof(g_raw)) ? sizeof(g_raw) : rawDataLen;
                Quos_memset(g_raw, 0, sizeof(g_raw));
                Quos_memmove(g_raw, rawData, g_rawLen);
                break;
            case DPID_TEST_ARRAY:
                arrayData = Quos_ttlvGetNodeStruct(node);
                Quos_logPrintf(APPS_OPEN, LL_DBG, "recv test_array id:%u", id);
                while (1)
                {
                    arrayItem = Quos_ttlvGetNode(arrayData, arrayIndex, &arrayItemId, &arrayItemType);
                    if (!arrayItem)
                    {
                        break;
                    }

                    Quos_ttlvGetNodeInt(arrayItem, &intValue);
                    Quos_logPrintf(APPS_OPEN, LL_DBG, "id:%u int:%s", arrayItemId, Quos_logInt64ToString(intValue));
                    g_array[arrayIndex].id = arrayItemId;
                    g_array[arrayIndex].value = intValue;
                    arrayIndex++;
                }
                g_arrayNum = arrayIndex;
                break;
            case DPID_TEST_STRUCT:
                structData = Quos_ttlvGetNodeStruct(node);
                Quos_logPrintf(APPS_OPEN, LL_DBG, "recv test_struct id:%u", id);
                while (1)
                {
                    structItem = Quos_ttlvGetNode(structData, structIndex, &structItemId, &structItemType);
                    if (!structItem)
                    {
                        break;
                    }

                    if (1 == structItemId) // bool
                    {
                        Quos_ttlvGetNodeBool(structItem, &boolValue);
                        Quos_logPrintf(APPS_OPEN, LL_DBG, "id:%u bool:%d", structItemId, boolValue);
                        g_struct.boolId = structItemId;
                        g_struct.boolValue = boolValue;
                    }
                    else if (2 == structItemId) // int
                    {
                        Quos_ttlvGetNodeInt(structItem, &intValue);
                        Quos_logPrintf(APPS_OPEN, LL_DBG, "id:%u int:%s", structItemId, Quos_logInt64ToString(intValue));
                        g_struct.intId = structItemId;
                        g_struct.intValue = intValue;
                    }
                    else if (3 == structItemId) // double
                    {
                        Quos_ttlvGetNodeFloat(structItem, &doubleValue);
                        Quos_logPrintf(APPS_OPEN, LL_DBG, "id:%u double:%f", structItemId, doubleValue);
                        g_struct.doubleId = structItemId;
                        g_struct.doubleValue = doubleValue;
                    }
                    else if (4 == structItemId) // text
                    {
                        Quos_ttlvGetNodeText(structItem, &textData);
                        Quos_logPrintf(APPS_OPEN, LL_DBG, "id:%u text:%s", structItemId, textData);
                        g_struct.textId = structItemId;
                        Quos_memset(g_struct.textValue, 0, sizeof(g_struct.textValue));
                        Quos_memmove(g_struct.textValue, textData, Quos_strlen(textData));
                    }
                    else if (5 == structItemId) // raw
                    {
                        rawDataLen = Quos_ttlvGetNodeRaw(structItem, &rawData);
                        Quos_logPrintf(APPS_OPEN, LL_DBG, "id:%u", structItemId);
                        Quos_logHexDump(APPS_OPEN, LL_DBG, "data", rawData, rawDataLen);
                        g_struct.rawId = structItemId;
                        g_struct.rawValueLen = (rawDataLen > sizeof(g_struct.rawValue)) ? sizeof(g_struct.rawValue) : rawDataLen;
                        Quos_memset(g_struct.rawValue, 0, sizeof(g_struct.rawValue));
                        Quos_memmove(g_struct.rawValue, rawData, g_struct.rawValueLen);
                    }
                    else if (6 == structItemId) // enum
                    {
                        Quos_ttlvGetNodeInt(structItem, &intValue);
                        Quos_logPrintf(APPS_OPEN, LL_DBG, "id:%u enum:%s", structItemId, Quos_logInt64ToString(intValue));
                        g_struct.enumId = structItemId;
                        g_struct.enumValue = intValue;
                    }
                    else if (7 == structItemId) // float
                    {
                        Quos_ttlvGetNodeFloat(structItem, &doubleValue);
                        Quos_logPrintf(APPS_OPEN, LL_DBG, "id:%u float:%f", structItemId, doubleValue);
                        g_struct.floatId = structItemId;
                        g_struct.floatValue = doubleValue;
                    }
                    else if (8 == structItemId) // date
                    {
                        Quos_ttlvGetNodeInt(structItem, &intValue);
                        Quos_logPrintf(APPS_OPEN, LL_DBG, "id:%u date:%s", structItemId, Quos_logInt64ToString(intValue));
                        g_struct.dateId = structItemId;
                        g_struct.dataValue = intValue;
                    }
                    structIndex++;
                }
                break;
            case DPID_TEST_DATE:
                Quos_ttlvGetNodeInt(node, &intValue);
                Quos_logPrintf(APPS_OPEN, LL_DBG, "recv test_date id:%u date:%s", id, Quos_logInt64ToString(intValue));
                g_date = intValue;
                break;
            default:
                Quos_logPrintf(APPS_OPEN, LL_WARN, "unsupported dpid:%u", id);
                Quos_ttlvHeadPrintf(node);
                break;
            }
        }
    }
}

void *ttlv_gen_dp(const void *value, quint32_t valLen)
{
    quint16_t *ids = (quint16_t *)(value);
    void *ttlvHead = NULL;
    void *ttlvStructData = NULL;
    void *ttlvArrayData = NULL;
    quint32_t i = 0, j = 0;

    for (i = 0; i < valLen; i++)
    {
        quint16_t modelId = ids[i];
        switch (modelId)
        {
        case DPID_SWITCH:
            Quos_ttlvAddIdBool(&ttlvHead, modelId, g_onoff);
            break;
        case DPID_MODE:
            Quos_ttlvAddIdInt(&ttlvHead, modelId, g_mode);
            break;
        case DPID_BRIGHT_VALUE:
            Quos_ttlvAddIdInt(&ttlvHead, modelId, g_bright);
            break;
        case DPID_TEMP_VALUE:
            Quos_ttlvAddIdInt(&ttlvHead, modelId, g_temperature);
            break;
        case DPID_COLOR_DATA:
            Quos_ttlvAddIdInt(&ttlvHead, modelId, g_color);
            break;
        case DPID_COLOR_BRIGHT:
            Quos_ttlvAddIdInt(&ttlvHead, modelId, g_color_bright);
            break;
        case DPID_SCENE:
            Quos_ttlvAddIdInt(&ttlvHead, modelId, g_scene);
            break;
        case DPID_TEST_FLOAT:
            Quos_ttlvAddIdFloat(&ttlvHead, modelId, g_float);
            break;
        case DPID_SCENE_DEL:
            Quos_ttlvAddIdInt(&ttlvHead, modelId, g_scene_del);
            break;
        case DPID_MUSIC:
            Quos_ttlvAddIdInt(&ttlvHead, modelId, g_music);
            break;
        case DPID_TEST_TEXT:
            Quos_ttlvAddIdText(&ttlvHead, modelId, g_text, Quos_strlen(g_text));
            break;
        case DPID_TEST_DOUBLE:
            Quos_ttlvAddIdFloat(&ttlvHead, modelId, g_double);
            break;
        case DPID_TEST_RAW:
            Quos_ttlvAddIdRaw(&ttlvHead, modelId, g_raw, g_rawLen);
            break;
        case DPID_TEST_ARRAY:
            for (j = 0; j < g_arrayNum; j++)
            {
                Quos_ttlvAddIdInt(&ttlvArrayData, g_array[j].id, g_array[j].value);
            }
            Quos_ttlvAddIdStruct(&ttlvHead, modelId, ttlvArrayData);
            break;
        case DPID_TEST_STRUCT:
            Quos_ttlvAddIdBool(&ttlvStructData, g_struct.boolId, g_struct.boolValue);
            Quos_ttlvAddIdInt(&ttlvStructData, g_struct.intId, g_struct.intValue);
            Quos_ttlvAddIdInt(&ttlvStructData, g_struct.enumId, g_struct.enumValue);
            Quos_ttlvAddIdInt(&ttlvStructData, g_struct.dateId, g_struct.dataValue);
            Quos_ttlvAddIdFloat(&ttlvStructData, g_struct.floatId, g_struct.floatValue);
            Quos_ttlvAddIdFloat(&ttlvStructData, g_struct.doubleId, g_struct.doubleValue);
            Quos_ttlvAddIdText(&ttlvStructData, g_struct.textId, g_struct.textValue, Quos_strlen(g_struct.textValue));
            Quos_ttlvAddIdRaw(&ttlvStructData, g_struct.rawId, g_struct.rawValue, g_struct.rawValueLen);
            Quos_ttlvAddIdStruct(&ttlvHead, modelId, ttlvStructData);
            break;
        case DPID_TEST_DATE:
            Quos_ttlvAddIdInt(&ttlvHead, modelId, g_date);
            break;
        default:
            break;
        }
    }
    return ttlvHead;
}

void *ttlv_gen_allDp(void)
{
    void *ttlvHead = NULL;
    void *ttlvStructData = NULL;
    void *ttlvArrayData = NULL;
    quint32_t i = 0;

    Quos_ttlvAddIdBool(&ttlvHead, DPID_SWITCH, g_onoff);
    Quos_ttlvAddIdInt(&ttlvHead, DPID_MODE, g_mode);
    Quos_ttlvAddIdInt(&ttlvHead, DPID_BRIGHT_VALUE, g_bright);
    Quos_ttlvAddIdInt(&ttlvHead, DPID_TEMP_VALUE, g_temperature);
    Quos_ttlvAddIdInt(&ttlvHead, DPID_COLOR_DATA, g_color);
    Quos_ttlvAddIdInt(&ttlvHead, DPID_COLOR_BRIGHT, g_color_bright);
    Quos_ttlvAddIdInt(&ttlvHead, DPID_SCENE, g_scene);
    Quos_ttlvAddIdFloat(&ttlvHead, DPID_TEST_FLOAT, g_float);
    Quos_ttlvAddIdInt(&ttlvHead, DPID_SCENE_DEL, g_scene_del);
    Quos_ttlvAddIdInt(&ttlvHead, DPID_MUSIC, g_music);
    Quos_ttlvAddIdText(&ttlvHead, DPID_TEST_TEXT, g_text, Quos_strlen(g_text));
    Quos_ttlvAddIdFloat(&ttlvHead, DPID_TEST_DOUBLE, g_double);
    Quos_ttlvAddIdRaw(&ttlvHead, DPID_TEST_RAW, g_raw, g_rawLen);
    for (i = 0; i < g_arrayNum; i++)
    {
        Quos_ttlvAddIdInt(&ttlvArrayData, g_array[i].id, g_array[i].value);
    }
    Quos_ttlvAddIdStruct(&ttlvHead, DPID_TEST_ARRAY, ttlvArrayData);
    Quos_ttlvAddIdBool(&ttlvStructData, g_struct.boolId, g_struct.boolValue);
    Quos_ttlvAddIdInt(&ttlvStructData, g_struct.intId, g_struct.intValue);
    Quos_ttlvAddIdInt(&ttlvStructData, g_struct.enumId, g_struct.enumValue);
    Quos_ttlvAddIdInt(&ttlvStructData, g_struct.dateId, g_struct.dataValue);
    Quos_ttlvAddIdFloat(&ttlvStructData, g_struct.floatId, g_struct.floatValue);
    Quos_ttlvAddIdFloat(&ttlvStructData, g_struct.doubleId, g_struct.doubleValue);
    Quos_ttlvAddIdText(&ttlvStructData, g_struct.textId, g_struct.textValue, Quos_strlen(g_struct.textValue));
    Quos_ttlvAddIdRaw(&ttlvStructData, g_struct.rawId, g_struct.rawValue, g_struct.rawValueLen);
    Quos_ttlvAddIdStruct(&ttlvHead, DPID_TEST_STRUCT, ttlvStructData);
    return ttlvHead;
}

void devEventCb(Qth_devEvent_e event, oprt_ret result)
{
    Quos_logPrintf(APPS_OPEN, LL_DBG, "recv dev event, event:%u, result:%d", event, result);
    if (QTH_DEV_EVENT_DMP_CONNECT == event && OPRT_OK == result)
    {
        oprt_ret ret = 0;
#if (1 == CONFIG_CLOUD_ENABLE_TRANS)
        ret = Qth_cmdSendTrans(QTH_SEND_AT_MOST_ONCE, (quint8_t *)"hello", Quos_strlen("hello"), NULL, NULL);
        Quos_logPrintf(APPS_OPEN, LL_DBG, "Trans send ret:%d", ret);
#endif /* CONFIG_CLOUD_ENABLE_TRANS */
#if (1 == CONFIG_CLOUD_ENABLE_TSL)
        quint16_t pkgId = 0;
        void *ttlvHead = NULL;
        Quos_ttlvAddIdBool(&ttlvHead, DPID_SWITCH, g_onoff);
        ret = Qth_cmdSendTsl(QTH_SEND_AT_LEAST_ONCE, ttlvHead, &pkgId, sendCb);
        Quos_logPrintf(APPS_OPEN, LL_DBG, "Tsl send ret:%d pkgId:%d", ret, pkgId);
        Quos_ttlvFree(&ttlvHead);
#if (2 == CONFIG_CLOUD_ENABLE_DMPTYPE)
        void *eventHead = NULL;
        void *eventArray = NULL;
        Quos_ttlvAddIdBool(&eventArray, 6, TRUE);
        Quos_ttlvAddIdStruct(&eventHead, 5, eventArray);
        ret = Qth_cmdSendTslEvent(QTH_SEND_AT_LEAST_ONCE, eventHead, &pkgId, sendCb);
        Quos_ttlvFree(&eventHead);
        Quos_logPrintf(APPS_OPEN, LL_DBG, "TslEvent send ret:%d pkgId:%d", ret, pkgId);
#endif /* CONFIG_CLOUD_ENABLE_DMPTYPE */
#if (1 == CONFIG_CLOUD_ENABLE_DMPDESIRED)
        Qth_dmpDesiredReq(1, 1, &pkgId, sendCb);
        Quos_logPrintf(APPS_OPEN, LL_DBG, "TslDesired send ret:%d pkgId:%d", ret, pkgId);
#endif /* CONFIG_CLOUD_ENABLE_DMPDESIRED */
#endif /* CONFIG_CLOUD_ENABLE_TSL */
#if (1 == CONFIG_CLOUD_ENABLE_DMPNTP)
        Qth_ntpSetResultCb(ntpDataCb);
        Qth_ntpSendNtpReq(NULL, NULL);
#endif /* CONFIG_CLOUD_ENABLE_DMPNTP */
    }
#if (1 == CONFIG_CLOUD_ENABLE_BLE && 1 == CONFIG_CLOUD_ENABLE_BLE_CONTROL)
    if (QTH_DEV_EVENT_BLE == event && QTH_BLE_LOGIN_EVENT == result)
    {
        Qth_timeAlignedReq();
    }
#endif /* CONFIG_CLOUD_ENABLE_BLE && CONFIG_CLOUD_ENABLE_BLE_CONTROL */
}
#if (1 == CONFIG_CLOUD_ENABLE_TSL)
void ttlvRecvCb(void *ttlvHead)
{
    Quos_logPrintf(APPS_OPEN, LL_DBG, "recv ttlv write");
    ttlv_handle(ttlvHead);
}

void *ttlvReqCb(quint16_t id[], quint32_t idNum)
{
    void *ttlvResp = NULL;

    Quos_logPrintf(APPS_OPEN, LL_DBG, "recv ttlv req, idNum:%u", idNum);
    Quos_logHexDump(APPS_OPEN, LL_DBG, "id", id, idNum * sizeof(quint16_t));
    if (0 == idNum)
    {
        ttlvResp = ttlv_gen_allDp();
    }
    else
    {
        ttlvResp = ttlv_gen_dp(id, idNum);
    }
    return ttlvResp;
}

void *ttlvRecvServerCb(void *ttlvHead, quint16_t pkgId)
{
    UNUSED(ttlvHead);
    UNUSED(pkgId);
    return NULL;
}
#if (1 == CONFIG_CLOUD_ENABLE_DMPRRPC)

void ttlvRecvRrpcServerCb(void *ttlvHead, quint16_t pkgId, char *msgId)
{
    UNUSED(pkgId);
    qint32_t ret;
    quint16_t sendPkgId = 0;
    ret = Qth_dmpRrpcTslWriteServerAck(QTH_SEND_AT_LEAST_ONCE, msgId, ttlvHead, &sendPkgId, sendCb);
    Quos_logPrintf(APPS_OPEN, LL_DBG, "send rrpc server ack ret:%d pkgId:%d", ret, sendPkgId);
}

void ttlvRecvRrpcCb(void *ttlvHead, char *msgId)
{
    UNUSED(msgId);
    Quos_logPrintf(APPS_OPEN, LL_DBG, "recv rrpcttlv write");
    ttlv_handle(ttlvHead);
    qint32_t ret;
    quint16_t sendPkgId = 0;
    ret = Qth_dmpRrpcTslWriteAck(QTH_SEND_AT_LEAST_ONCE, msgId, ttlvHead, &sendPkgId, sendCb);
    Quos_logPrintf(APPS_OPEN, LL_DBG, "send rrpc write ack ret:%d pkgId:%d", ret, sendPkgId);
}

void ttlvReqRrpcCb(quint16_t id[], quint32_t idNum, quint16_t pkgId, char *msgId)
{
    UNUSED(msgId);
    void *ttlvResp = NULL;

    Quos_logPrintf(APPS_OPEN, LL_DBG, "recv rrpcttlv req, idNum:%u, pkgId:%u", idNum, pkgId);
    Quos_logHexDump(APPS_OPEN, LL_DBG, "id", id, idNum * sizeof(quint16_t));
    if (0 == idNum)
    {
        ttlvResp = ttlv_gen_allDp();
    }
    else
    {
        ttlvResp = ttlv_gen_dp(id, idNum);
    }

    if (ttlvResp)
    {
        qint32_t ret;
        quint16_t sendPkgId = 0;
        ret = Qth_dmpRrpcTslReadAck(QTH_SEND_AT_LEAST_ONCE, msgId, ttlvResp, &sendPkgId, sendCb);
        Quos_logPrintf(APPS_OPEN, LL_DBG, "send rrpc read ack ret:%d pkgId:%d", ret, sendPkgId);
        Quos_ttlvFree(&ttlvResp);
    }
}
#endif /* CONFIG_CLOUD_ENABLE_DMPRRPC */
#endif /* CONFIG_CLOUD_ENABLE_TSL */
#if (1 == CONFIG_CLOUD_ENABLE_TRANS)
void transRecvCb(quint8_t *value, quint32_t valLen)
{
    Quos_logHexDump(APPS_OPEN, LL_DBG, "recv trans data", value, valLen);
}
#endif /* CONFIG_CLOUD_ENABLE_TRANS */

#if (1 == CONFIG_CLOUD_ENABLE_DMPSHADOW)
void shadowRecvCb(quint8_t *value, quint32_t valLen) // 平台下发
{
    /* MQTT payload 是二进制切片、没有 '\0' 结尾，而 Quos_cjsonParse 与 %s 日志都按
       C 字符串读取，直接传入会越界读。这里构造一个以 '\0' 结尾的副本再使用。 */
    char *jsonBuf = (char *)QUOS_CALLOC(valLen + 1);
    if (NULL == jsonBuf) {
        return;
    }
    Quos_memmove(jsonBuf, value, valLen);
    jsonBuf[valLen] = 0;

    Quos_cjson_t* root = Quos_cjsonParse(jsonBuf);
    if (root == NULL) {
        QUOS_FREE(jsonBuf);
        return;
    }
    
    Quos_cjson_t* method_item = Quos_cjsonGetObjectItem(root, "method");
    if (method_item == NULL) {
        Quos_cjsonDelete(root);
        QUOS_FREE(jsonBuf);
        return;
    }
    
    const char* method_value = method_item->valuestring;

    if (strcmp(method_value, "control") == 0)
    {
        Quos_logPrintf(APPS_OPEN, LL_DBG, "recv shadow:%s  %d", jsonBuf, valLen);

        char *shadowData = "{\"method\": \"update\",\"state\":{\"reported\":{\"color\":\"red\",\"temperature\":\"36\"}},\"version\":0}";
        qint32_t ret;
        quint16_t sendPkgId = 0;
        ret = Qth_dmpShadowSend(QTH_SEND_AT_LEAST_ONCE, (quint8_t*)shadowData, strlen(shadowData), &sendPkgId, sendCb);
        Quos_logPrintf(APPS_OPEN, LL_DBG, "send shadow update ret:%d pkgId:%d", ret, sendPkgId);
    }
        
    Quos_cjsonDelete(root);
    QUOS_FREE(jsonBuf);
}
#endif /* CONFIG_CLOUD_ENABLE_DMPSHADOW */

#if (1 == CONFIG_CLOUD_ENABLE_DMPDESIRED)
void desiredRecvCb(void *ttlvHead)
{
    Quos_logPrintf(APPS_OPEN, LL_DBG, "recv desired write");
    ttlv_handle(ttlvHead);
}
#endif /* CONFIG_CLOUD_ENABLE_DMPDESIRED */

#if (0 != CONFIG_CLOUD_ENABLE_DMPOTA)
qbool otaPlanCb(Qth_otaPlan_t *planList, quint16_t count)
{
    quint16_t i;
    for (i = 0; i < count; i++)
    {
        Quos_logPrintf(APPS_OPEN, LL_DBG, "identity:%s,type:%d,srcVer:%s,dstVer:%s,minBattery:%d,minFlash:%d,minSignal:%d",
                       planList[i].identity, (qint32_t)planList[i].type, planList[i].srcVer, planList[i].dstVer, (qint32_t)planList[i].minBattery, (qint32_t)planList[i].minFlash, (qint32_t)planList[i].minSignal);
    }
    return TRUE;
}

static void otaDownloadCb(char *identity, quint8_t percent)
{
    Quos_logPrintf(APPS_OPEN, LL_DBG, "identity:%s, percent:%d", identity, percent);
}

static void otaResultCb(char *identity, qbool result)
{
    Quos_logPrintf(APPS_OPEN, LL_DBG, "identity:%s, result:%d", identity, result);
}

#if (1 == DEMO_OTA_SELF_DOWNLOAD)
/**
 * @brief 应用自行下载模式 workq 任务
 *        模拟完整流程：下载 → 校验 → 写Flash → 更新版本 → 上报成功
 *        实际产品中需替换为真实的 HTTP 下载 + Flash 写入逻辑
 */
static void app_otaSelfDownloadTask(const void *arg, quint32_t argLen)
{
    UNUSED(argLen);
    const app_otaSelfCtx_t *ctx = (const app_otaSelfCtx_t *)arg;

    Quos_logPrintf(APPS_OPEN, LL_DBG, "[OTA-SELF] download task start: identity=%s size=%d url=%s",
                   ctx->identity, (qint32_t)ctx->fileSize, ctx->url);

    /* ---------- 阶段1: 上报"下载中" ---------- */
    Qth_otaStatusReport(QTH_OTA_STATUS_DOWNLOADING);
    Quos_logPrintf(APPS_OPEN, LL_DBG, "[OTA-SELF] reported DOWNLOADING");

    /*
     * TODO: 在此处实现真实的 HTTP/HTTPS 固件下载
     * 示例伪代码:
     *   qbool ok = app_http_download(ctx->url, ctx->fileSize, ctx->md5);
     *   if (!ok) { goto download_fail; }
     *
     * 当前为测试用途，直接模拟下载成功
     */
    Quos_logPrintf(APPS_OPEN, LL_DBG, "[OTA-SELF] (simulated) download completed, fileSize=%d, md5=%s",
                   (qint32_t)ctx->fileSize, ctx->md5);

    /* ---------- 阶段2: 上报"下载成功" ---------- */
    Qth_otaStatusReport(QTH_OTA_STATUS_DOWNLOADSUCCESS);
    Quos_logPrintf(APPS_OPEN, LL_DBG, "[OTA-SELF] reported DOWNLOADSUCCESS");

    /* ---------- 阶段3: 上报"升级中" ---------- */
    Qth_otaStatusReport(QTH_OTA_STATUS_UPDATING);
    Quos_logPrintf(APPS_OPEN, LL_DBG, "[OTA-SELF] reported UPDATING");

    /*
     * TODO: 在此处实现真实的 Flash 写入 + MCU 重启逻辑
     * 示例伪代码:
     *   qbool ok = app_flash_write_and_verify(ctx->identity, fw_buf, ctx->fileSize);
     *   if (!ok) { goto update_fail; }
     *
     * 当前为测试用途，直接模拟升级成功
     */
    Quos_logPrintf(APPS_OPEN, LL_DBG, "[OTA-SELF] (simulated) flash install completed for %s", ctx->identity);

    /* ---------- 阶段4: 更新 MCU 版本号并闭环升级 ---------- */
    /* Qth_configSetMcuVer 内部会调用 Qth_otaVersionCheck，
     * 若版本匹配则自动上报 UPDATESUCCESS 并推进状态机，
     * 因此不需要再手动调用 Qth_otaStatusReport(UPDATESUCCESS)。 */
    Qth_mcuInfo_t mcu = {0};
    Quos_strncpy(mcu.identity, ctx->identity, sizeof(mcu.identity) - 1);
    Quos_strncpy(mcu.version,  ctx->dstVer,   sizeof(mcu.version) - 1);
    Qth_configSetMcuVer(&mcu, 1);
    Quos_logPrintf(APPS_OPEN, LL_DBG, "[OTA-SELF] set mcu ver: identity=%s version=%s (UPDATESUCCESS auto-reported by SDK)",
                   mcu.identity, mcu.version);

    /* Qth_configSetMcuVer 已自动完成 UPDATESUCCESS 上报，无需再手动调用 */
    Quos_logPrintf(APPS_OPEN, LL_DBG, "[OTA-SELF] component %s done", ctx->identity);
    return;

#if 0  /* 下载/升级失败处理示例（取消注释可启用） */
download_fail:
    Qth_otaStatusReport(QTH_OTA_STATUS_DOWNLOADERROR);
    Quos_logPrintf(APPS_OPEN, LL_ERR, "[OTA-SELF] download FAILED for %s", ctx->identity);
#if (CONFIG_CLOUD_ENABLE_DMPOTA == 2)
    {
        qint32_t retry = Qth_otaGetRemainRetryNum(ctx->identity);
        Quos_logPrintf(APPS_OPEN, LL_WARN, "[OTA-SELF] remain_retry_num=%d", retry);
        if (retry <= 0)
        {
            Quos_logPrintf(APPS_OPEN, LL_ERR, "[OTA-SELF] no more retries, give up");
        }
    }
#endif
    return;

update_fail:
    Qth_otaStatusReport(QTH_OTA_STATUS_UPDATEERROR);
    Quos_logPrintf(APPS_OPEN, LL_ERR, "[OTA-SELF] update FAILED for %s", ctx->identity);
    return;
#endif /* 失败处理示例 */
}
#endif /* DEMO_OTA_SELF_DOWNLOAD */

static qbool sotaInfoCb(char *identity, Qth_otaInfo_t *info, Qth_otaDownType_e *type)
{
    Quos_logPrintf(APPS_OPEN, LL_DBG, "identity:%s,version:%s,fileMd5:%s,fileCrc:%s,fileSha256:%s,fileUrl:%s,fileSize:%d",
                   identity, info->version, info->fileMd5, info->fileCrc, info->fileSha256, info->fileUrl, (qint32_t)info->fileSize);
#if (1 == DEMO_OTA_SELF_DOWNLOAD)
    /* ===== 应用自行下载模式 ===== */
    /* 1. 设置下载模式为 MCU 自行下载 */
    *type = QTH_SOTA_DOWN_TYPE_MCU;

    /* 2. 暂存固件信息（回调返回后 SDK 指针可能失效） */
    Quos_memset(&g_otaSelfCtx, 0, sizeof(g_otaSelfCtx));
    Quos_strncpy(g_otaSelfCtx.identity, identity,      sizeof(g_otaSelfCtx.identity) - 1);
    Quos_strncpy(g_otaSelfCtx.url,      info->fileUrl,  sizeof(g_otaSelfCtx.url) - 1);
    Quos_strncpy(g_otaSelfCtx.md5,      info->fileMd5,  sizeof(g_otaSelfCtx.md5) - 1);
    if (info->fileSha256)
    {
        Quos_strncpy(g_otaSelfCtx.sha256, info->fileSha256, sizeof(g_otaSelfCtx.sha256) - 1);
    }
    Quos_strncpy(g_otaSelfCtx.dstVer, info->version, sizeof(g_otaSelfCtx.dstVer) - 1);
    g_otaSelfCtx.fileSize = (quint32_t)info->fileSize;

    Quos_logPrintf(APPS_OPEN, LL_DBG, "[OTA-SELF] saved ctx: identity=%s url=%s md5=%s size=%d dstVer=%s",
                   g_otaSelfCtx.identity, g_otaSelfCtx.url, g_otaSelfCtx.md5,
                   (qint32_t)g_otaSelfCtx.fileSize, g_otaSelfCtx.dstVer);

    /* 3. 投递到 workq 异步执行下载，避免阻塞 SDK 回调上下文 */
    Quos_workqPost(&g_otaSelfCtx, sizeof(g_otaSelfCtx), app_otaSelfDownloadTask);
#else
    /* ===== SDK 代下载模式（默认）===== */
    UNUSED(type);
    /* 暂存目标版本号，供 sotaFileCb 下载完成后使用 */
    if (Quos_strcmp(DEMO_MCU1_IDENTITY, identity) == 0)
    {
        Quos_strncpy(g_sotaDstVer[0], info->version, sizeof(g_sotaDstVer[0]) - 1);
    }
    else if (Quos_strcmp(DEMO_MCU2_IDENTITY, identity) == 0)
    {
        Quos_strncpy(g_sotaDstVer[1], info->version, sizeof(g_sotaDstVer[1]) - 1);
    }
#endif /* DEMO_OTA_SELF_DOWNLOAD */
    return TRUE;
}

static qbool sotaFileCb(char *identity, quint32_t offset, quint8_t *data, quint32_t dataLen)
{
    /* 注意：应用自行下载模式(DEMO_OTA_SELF_DOWNLOAD=1)下此回调不会被触发 */
    Quos_logPrintf(APPS_OPEN, LL_DBG, "identity:%s,offset:%d,dataLen:%d", identity, offset, dataLen);
    if (0 != dataLen)
    {
        /* TODO: 将固件分块数据写入 MCU Flash
         * 示例: app_flash_write(identity, offset, data, dataLen); */
        UNUSED(data);
        return TRUE;
    }

    /* dataLen == 0 表示该组件固件已全部下载完成 */
    Quos_logPrintf(APPS_OPEN, LL_DBG, "sota download complete for %s", identity);

    /* 使用 sotaInfoCb 中暂存的目标版本号更新 MCU 版本
     * Qth_configSetMcuVer 内部会自动调用 Qth_otaVersionCheck
     * 版本匹配时自动上报 UPDATESUCCESS */
    if (Quos_strcmp(DEMO_MCU1_IDENTITY, identity) == 0)
    {
        Quos_strcpy(mcuList[0].identity, DEMO_MCU1_IDENTITY);
        Quos_strcpy(mcuList[0].version, g_sotaDstVer[0]);
        Qth_configSetMcuVer(mcuList, sizeof(mcuList) / sizeof(Qth_mcuInfo_t));
    }
    else if (Quos_strcmp(DEMO_MCU2_IDENTITY, identity) == 0)
    {
        Quos_strcpy(mcuList[1].identity, DEMO_MCU2_IDENTITY);
        Quos_strcpy(mcuList[1].version, g_sotaDstVer[1]);
        Qth_configSetMcuVer(mcuList, sizeof(mcuList) / sizeof(Qth_mcuInfo_t));
    }
    return TRUE;
}
#endif /* CONFIG_CLOUD_ENABLE_DMPOTA */

#if (1 == CONFIG_CLOUD_ENABLE_DMPUSRTOPIC)
static void mqttUsrRecvCb(char *topicName, quint8_t *payload, quint16_t payloadLen)
{
    Quos_logPrintf(APPS_OPEN, LL_DBG, "topicName:%s,payloadLen:%d", topicName, payloadLen);
    Quos_logHexDump(APPS_OPEN, LL_DBG, "payload", payload, payloadLen);
    Qth_dmpSendRaw(QTH_SEND_AT_LEAST_ONCE, topicName, payload, payloadLen, NULL);
}
#endif /* CONFIG_CLOUD_ENABLE_DMPUSRTOPIC */
#if (1 == CONFIG_APP_DEMO_OPEN_RESET_KEY_ENABLE)
#include "qhal_gpio.h"
#define CONFIG_APP_DEMO_OPEN_RESET_KEY_GPIO 14
static void quos_gpioTimeOut(void *swtimer)
{
    UNUSED(swtimer);
    Qhal_gpioLevel_e level;
    Qhal_gpio_read(QHAL_GPIO_TYPE_A, CONFIG_APP_DEMO_OPEN_RESET_KEY_GPIO, &level);
    if (QHAL_GPIO_LEVEL_LOW == level)
    {
        Quos_logPrintf(APPS_OPEN, LL_DBG, "gpio low, enter dev reset");
        #if (1 == CONFIG_CLOUD_ENABLE_NETWORK)
        Qth_devReset();
        #endif
    }
}
#endif /* CONFIG_APP_DEMO_OPEN_RESET_KEY_ENABLE */
static Qhal_threadRet_t qth_main(void *arg)
{
    UNUSED(arg);
    Qhal_system_getResetReason();
    oprt_ret ret = OPRT_OK;
    Qth_eventCb_t event_cb = {0};

#if (1 == CONFIG_CLOUD_ENABLE_NETWORK)
    ret = Qth_devInit();
#else
    ret = Qth_coreInit();
#endif /* CONFIG_CLOUD_ENABLE_NETWORK */
    if (OPRT_OK != ret)
    {
        Quos_logPrintf(APPS_OPEN, LL_ERR, "cloud init error:%d", ret);
        QHAL_THREAD_END;
    }
    Qth_configSetProductInfo(DEMO_PK, DEMO_PS);

#if (1 == CONFIG_CLOUD_ENABLE_DMPTYPE)
    Qth_configSetServer(QTH_DEFAULT_SERVERURL_TLS, NULL);
#elif (2 == CONFIG_CLOUD_ENABLE_DMPTYPE)
    Qth_configSetProvisionUrl("x-iot-api-fat.quectel.com", "EE8rLLhf5BlXeAa2iWOo0Wk03xN5fiZ1Xy25nOUagxOwwtUhZtgwZWcTYZynyb5s");
#if (1 == CONFIG_KERNEL_ENABLE_TLS) 
    Qth_configSetServer("mqtts://192.168.29.68:31218", NULL);
#else
    Qth_configSetServer("mqtt://192.168.29.68:31360", NULL);
#endif /* CONFIG_KERNEL_ENABLE_TLS */
#endif /* CONFIG_CLOUD_ENABLE_DMPTYPE */
    event_cb.devEventCb = devEventCb;
#if (1 == CONFIG_CLOUD_ENABLE_TSL)
    event_cb.ttlvRecvCb = ttlvRecvCb;
    event_cb.ttlvReqCb = ttlvReqCb;
    event_cb.ttlvRecvServerCb = ttlvRecvServerCb;
#if (1 == CONFIG_CLOUD_ENABLE_DMPRRPC)
    event_cb.ttlvRecvRrpcCb = ttlvRecvRrpcCb;
    event_cb.ttlvReqRrpcCb = ttlvReqRrpcCb;
    event_cb.ttlvRecvRrpcServerCb = ttlvRecvRrpcServerCb;
#endif /* CONFIG_CLOUD_ENABLE_DMPRRPC */
#endif /* CONFIG_CLOUD_ENABLE_TSL */
#if (1 == CONFIG_CLOUD_ENABLE_TRANS)
    event_cb.transRecvCb = transRecvCb;
#endif /* CONFIG_CLOUD_ENABLE_TRANS */
#if (1 == CONFIG_CLOUD_ENABLE_DMPSHADOW)
    event_cb.shadowRecvCb = shadowRecvCb;
#endif /* CONFIG_CLOUD_ENABLE_DMPSHADOW */
#if (1 == CONFIG_CLOUD_ENABLE_DMPDESIRED)
    event_cb.desiredRecvCb = desiredRecvCb;
#endif /* CONFIG_CLOUD_ENABLE_DMPDESIRED */
#if (0 != CONFIG_CLOUD_ENABLE_DMPOTA)
    Qth_otaEventCb_t otaCb = {0};
    otaCb.planCb = otaPlanCb;
    otaCb.downloadCb = otaDownloadCb;
    otaCb.resultCb = otaResultCb;
    otaCb.sotaInfoCb = sotaInfoCb;
    otaCb.sotaFileCb = sotaFileCb;
    event_cb.otaEventCb = otaCb;
    Quos_strcpy(mcuList[0].identity, DEMO_MCU1_IDENTITY);
    Quos_strcpy(mcuList[0].version, DEMO_MCU1_VERSION);
    Quos_strcpy(mcuList[1].identity, DEMO_MCU2_IDENTITY);
    Quos_strcpy(mcuList[1].version, DEMO_MCU2_VERSION);
    Qth_configSetMcuVer(mcuList, sizeof(mcuList) / sizeof(Qth_mcuInfo_t));
#endif /* CONFIG_CLOUD_ENABLE_DMPOTA */
    Qth_configSetEventCb(event_cb);

#if (1 == CONFIG_CLOUD_ENABLE_DMPUSRTOPIC)
    char topicBuffer[256]={0};
    Qth_dmpSubscribeUsrTopicBuild("iotcloud", FALSE, topicBuffer);
    Qth_dmpSubscribeUsrTopicAdd(topicBuffer, mqttUsrRecvCb, 1);
#endif /* CONFIG_CLOUD_ENABLE_DMPUSRTOPIC */
#if (1 == CONFIG_APP_DEMO_OPEN_RESET_KEY_ENABLE)
    Qhal_gpioCfg_t gpioCfg;
    gpioCfg.direct = QHAL_GPIO_INPUT;
    gpioCfg.mode = QHAL_GPIO_PULLUP;
    gpioCfg.level = QHAL_GPIO_LEVEL_HIGH;
    Qhal_gpio_init(QHAL_GPIO_TYPE_A, CONFIG_APP_DEMO_OPEN_RESET_KEY_GPIO, &gpioCfg);
    Quos_swTimerStart(NULL, "gpio", SWT_ONE_SECOND, SWT_FOREVER, quos_gpioTimeOut, NULL);
#endif /* CONFIG_APP_DEMO_OPEN_RESET_KEY_ENABLE */
#if (1 == CONFIG_CLOUD_ENABLE_NETWORK)
    Qth_devStart();
#else
    Qth_coreStart();
#if (1 == CONFIG_CLOUD_ENABLE_DMPCONN)
    Qth_dmpConnect();
#endif /* CONFIG_CLOUD_ENABLE_DMPCONN */
#endif /* CONFIG_CLOUD_ENABLE_NETWORK */
    while (1)
    {
        Qhal_system_sleepMs(10 * 1000);
        // Qhal_mem_printf();
#if (1 == CONFIG_KERNEL_ENABLE_MEMCHK)
        Quos_memInfoDump();
#endif
    }
}

void qthsdk_main(void)
{
    Qhal_thread_t thread;
    Qhal_thread_create(&thread, "qth_main", 1024 * 4, QHAL_THREAD_PRIO_MID, qth_main, NULL);
}