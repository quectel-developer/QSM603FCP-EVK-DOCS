#include "qhal_wifi_station.h"
#include "qhal_errorCode.h"
#include "qhal_memory.h"
#include "qhal_log.h"
#include "quos_memory.h"

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <unistd.h>
#include <pthread.h>

/* station 接口由 wpa_supplicant 控制：
 * SRG093XW（i.MX93/NXP moal）：mlan0；SH603ZA（AIC8800）：wlan0 */
#if defined(CONFIG_PLATFORM_BRANCH_SRG093XW_OC)
#define QHAL_WIFI_IFACE "mlan0"
#elif defined(CONFIG_PLATFORM_BRANCH_SH603ZA_OC) || defined(CONFIG_PLATFORM_BRANCH_QSM603FCP_OC)
#define QHAL_WIFI_IFACE "wlan0"
#endif
#define QHAL_WIFI_SCAN_MAX 100
#define QHAL_WIFI_CONNECT_TIMEOUT_S 25

extern Qhal_wifi_eventCb_f wifi_eventCb;
/* 板级环境自愈（qhal_wifi_base.c）：扫描/连接/状态接口入口校验，
 * 驱动或 wpa_supplicant 运行中丢失时自动补齐（幂等，环境齐备直接返回） */
extern void wifi_ensure_env_ready(void);

/* 扫描结果静态数组（cloud 的 Qhal_wifi_releaseAp 为空实现，不释放内存） */
static Qhal_wifi_apInfo_t g_apInfo[QHAL_WIFI_SCAN_MAX];
static quint32_t g_apNum = 0;
static volatile quint8_t g_connect_thread_run = 0;

static void wifi_send_event(Qhal_wifi_event_e evt)
{
    if (wifi_eventCb)
    {
        wifi_eventCb(evt);
    }
}

/* 执行 wpa_cli 命令并读取输出；返回 popen 流 */
static FILE *wifi_wpa_popen(const char *cmd_suffix, const char *mode)
{
    char cmd[256];
    snprintf(cmd, sizeof(cmd), "wpa_cli -i " QHAL_WIFI_IFACE " %s", cmd_suffix);
    return popen(cmd, mode);
}

/* 读取 wpa_cli status 输出，提取 key= 行的 value（去除行尾换行） */
static int wifi_wpa_status_get(const char *key, char *out, quint32_t out_len)
{
    FILE *fp = wifi_wpa_popen("status", "r");
    char line[256];
    quint32_t klen = strlen(key);

    if (!fp)
    {
        return -1;
    }
    while (fgets(line, sizeof(line), fp) != NULL)
    {
        if (strncmp(line, key, klen) == 0 && line[klen] == '=')
        {
            snprintf(out, out_len, "%s", line + klen + 1);
            out[strcspn(out, "\r\n")] = '\0';
            pclose(fp);
            return 0;
        }
    }
    pclose(fp);
    return -1;
}

static void wifi_mac_str_to_bytes(const char *mac_str, quint8_t *bssid)
{
    char mac_copy[18];
    char *token;
    int i = 0;

    snprintf(mac_copy, sizeof(mac_copy), "%s", mac_str);
    token = strtok(mac_copy, ":");
    while (token != NULL && i < 6)
    {
        bssid[i] = (quint8_t)strtol(token, NULL, 16);
        token = strtok(NULL, ":");
        i++;
    }
}

static quint8_t wifi_freq_to_channel(int freq)
{
    if (freq >= 2412 && freq <= 2484)
    {
        return (freq == 2484) ? 14 : (quint8_t)((freq - 2407) / 5);
    }
    if (freq >= 5000 && freq < 5900)
    {
        return (quint8_t)((freq - 5000) / 5);
    }
    return 0;
}

static Qhal_wifi_apAuthMode_e wifi_flags_to_auth(const char *flags)
{
    if (strstr(flags, "SAE") || strstr(flags, "WPA3"))
    {
        return QHAL_WIFI_AP_AUTH_MODE_WPA_WPA3_SAE;
    }
    if (strstr(flags, "WPA2") && strstr(flags, "WPA-"))
    {
        return QHAL_WIFI_AP_AUTH_MODE_WPA_WPA2_PSK;
    }
    if (strstr(flags, "WPA2"))
    {
        return QHAL_WIFI_AP_AUTH_MODE_WPA2_PSK;
    }
    if (strstr(flags, "WPA"))
    {
        return QHAL_WIFI_AP_AUTH_MODE_WPA_PSK;
    }
    if (strstr(flags, "WEP"))
    {
        return QHAL_WIFI_AP_AUTH_MODE_WEP;
    }
    return QHAL_WIFI_AP_AUTH_MODE_OPEN;
}

/******************************************************************************
 * 扫描：wpa_cli scan 触发 + scan_results 解析（阻塞约 2~3 秒）
 ******************************************************************************/
oprt_ret Qhal_wifi_scanAp(char *ssid, Qhal_wifi_apInfo_t **ap_ary, quint32_t *num)
{
    FILE *fp;
    char line[512];

    if (NULL == ap_ary || NULL == num)
    {
        return OPRT_INVALID_PARM;
    }
    wifi_ensure_env_ready();
    *ap_ary = g_apInfo;
    *num = 0;
    g_apNum = 0;

    /* 必须触发一次新扫描：scan_results 只是 BSS 缓存，关联状态下的缓存是
     * 单信道旧结果（AP 少、RSSI 全是 -90dBm 级），不能作为扫描结果返回。
     * App 侧约 5s 超时，且 BLE 共存时扫描更慢，故总预算控制在 ~4s：
     * 先等 1.2s 让驱动换信道，再按“行数连续两次稳定”判完成，超时取现有
     * 结果；上次成功结果只作为扫描失败/空结果的兜底快照 */
    {
        int scan_ok = 0;
        int cnt = 0;
        int poll;
        int prev_cnt = -1;
        int stable = 0;

        fp = wifi_wpa_popen("scan", "r");
        if (fp)
        {
            char rsp[64] = {0};
            if (fgets(rsp, sizeof(rsp), fp) != NULL && 0 == strncmp(rsp, "OK", 2))
            {
                scan_ok = 1;
            }
            else
            {
                Qhal_log_output("wpa scan trigger rsp: %s\n", rsp);
            }
            pclose(fp);
            fp = NULL;
        }

        if (scan_ok)
        {
            usleep(1200 * 1000); /* 扫描启动 + 各信道切换 */
            for (poll = 0; poll < 7; poll++) /* 之后最多再等 ~2.8s */
            {
                int data_lines = 0;
                system("wpa_cli -i " QHAL_WIFI_IFACE " scan_results > /tmp/proc_scan.txt 2>&1");
                fp = fopen("/tmp/proc_scan.txt", "r");
                if (fp)
                {
                    char probe[512];
                    if (fgets(probe, sizeof(probe), fp) != NULL)
                    {
                        while (fgets(probe, sizeof(probe), fp) != NULL)
                        {
                            if (probe[0] != '\n' && probe[0] != '\r' && probe[0] != '\0')
                            {
                                data_lines++;
                            }
                        }
                    }
                    fclose(fp);
                    fp = NULL;
                }
                cnt = data_lines;
                if (cnt >= 3 && cnt == prev_cnt)
                {
                    stable++;
                    if (stable >= 2)
                    {
                        Qhal_log_output("scan stable: cnt=%d poll=%d\n", cnt, poll);
                        break;
                    }
                }
                else
                {
                    stable = 0;
                }
                prev_cnt = cnt;
                usleep(400 * 1000);
            }
            if (cnt >= 3)
            {
                system("cp /tmp/proc_scan.txt /tmp/proc_scan_cache.txt");
            }
            else
            {
                Qhal_log_output("scan empty, fallback snapshot\n");
            }
        }

        /* 兜底：本轮无有效结果时用上次成功快照，避免列表闪空 */
        if (cnt < 3)
        {
            system("cat /tmp/proc_scan_cache.txt > /tmp/proc_scan.txt 2>/dev/null");
        }
    }

    fp = fopen("/tmp/proc_scan.txt", "r");
    if (!fp)
    {
        Qhal_log_output("reopen proc_scan fail\n");
        return OPRT_WIFI_SCAN_FAILED;
    }

    /* 跳过表头 */
    if (fgets(line, sizeof(line), fp) == NULL)
    {
        fclose(fp);
        return OPRT_WIFI_SCAN_FAILED;
    }
    Qhal_log_output("scan hdr: %s\n", line);

    {
        int line_cnt = 0;
        while (fgets(line, sizeof(line), fp) != NULL && g_apNum < QHAL_WIFI_SCAN_MAX)
        {
            if (line_cnt < 3)
            {
                Qhal_log_output("scan line%d: %s\n", line_cnt, line);
            }
            line_cnt++;
        char *p_bssid = strtok(line, "\t ");
        char *p_freq = strtok(NULL, "\t ");
        char *p_rssi = strtok(NULL, "\t ");
        char *p_flags = strtok(NULL, "\t ");
        char *p_ssid = strtok(NULL, "\t ");

        if (!p_bssid || !p_freq || !p_rssi || !p_flags || !p_ssid)
        {
            continue;
        }
        /* 去除 SSID 行尾空白 */
        char *end = p_ssid + strlen(p_ssid) - 1;
        while (end >= p_ssid && (*end == '\n' || *end == '\r' || *end == ' ' || *end == '\t'))
        {
            *end-- = '\0';
        }
        if (p_ssid[0] == '\0' || 0 == strncmp(p_ssid, "\\x00", 4))
        {
            continue; /* 跳过隐藏 SSID（wpa_cli 将全零 SSID 转义为 \x00...） */
        }
        /* 指定 SSID 过滤 */
        if (ssid != NULL && ssid[0] != '\0' && strcmp(p_ssid, ssid) != 0)
        {
            continue;
        }

        Qhal_wifi_apInfo_t *ap = &g_apInfo[g_apNum];
        memset(ap, 0, sizeof(*ap));
        snprintf(ap->ssid, sizeof(ap->ssid), "%s", p_ssid);
        ap->s_len = (quint8_t)strlen(ap->ssid);
        wifi_mac_str_to_bytes(p_bssid, ap->bssid);
        ap->rssi = (qint8_t)strtol(p_rssi, NULL, 10);
        ap->channel = wifi_freq_to_channel(atoi(p_freq));
        ap->security = wifi_flags_to_auth(p_flags);
        g_apNum++;
        }
        Qhal_log_output("scan total lines:%d aps:%u\n", line_cnt, (unsigned)g_apNum);
    }
    fclose(fp);

    /* cloud 层（qth_wifiRecvScanListReq）拿到结果后会 QUOS_FREE(apInfo)，
     * 静态数组被 free 会触发 glibc "invalid pointer" 崩溃，
     * 因此成功路径必须返回堆分配的拷贝 */
    {
        Qhal_wifi_apInfo_t *heap_ary = QUOS_CALLOC(sizeof(Qhal_wifi_apInfo_t) * g_apNum);
        if (NULL == heap_ary)
        {
            *num = 0;
            return OPRT_MALLOC_FAILED;
        }
        memcpy(heap_ary, g_apInfo, sizeof(Qhal_wifi_apInfo_t) * g_apNum);
        *ap_ary = heap_ary;
    }
    *num = g_apNum;
    Qhal_log_output("wifi scan: %u aps\n", (unsigned)g_apNum);
    return OPRT_OK;
}

oprt_ret Qhal_wifi_releaseAp(Qhal_wifi_apInfo_t *ap)
{
    /* 静态数组实现，无需释放 */
    if (NULL == ap)
    {
        return OPRT_INVALID_PARM;
    }
    return OPRT_OK;
}

oprt_ret Qhal_wifi_setCountryCode(Qhal_wifi_countryCode_e code)
{
    const char *cc[] = {"CN", "US", "JP", "DE"};
    char cmd[64];

    if ((int)code < 0 || (int)code > 3)
    {
        return OPRT_INVALID_PARM;
    }
    snprintf(cmd, sizeof(cmd), "iw reg set %s", cc[code]);
    system(cmd);
    return OPRT_OK;
}

oprt_ret Qhal_wifi_setLowpowerMode(qbool enable, quint8_t dtim)
{
    UNUSED(enable);
    UNUSED(dtim);
    return OPRT_NOT_SUPPORTED;
}

/******************************************************************************
 * 连接线程：组网 → 等 wpa_state=COMPLETED → udhcpc 获取 IP → GOT_IP 事件
 ******************************************************************************/
static void *wifi_connect_thread(void *arg)
{
    char ssid[QHAL_WIFI_SSID_LEN + 1];
    char passwd[QHAL_WIFI_PASSWD_LEN + 1];
    char cmd[512];
    char buf[128];
    int hs_fail_cnt = 0;
    int i;
    FILE *fp;

    snprintf(ssid, sizeof(ssid), "%s", (char *)arg);
    snprintf(passwd, sizeof(passwd), "%s", (char *)arg + QHAL_WIFI_SSID_LEN + 1);
    free(arg);

    /* 清空旧网络并新建 */
    system("wpa_cli -i " QHAL_WIFI_IFACE " remove_network all > /dev/null 2>&1");
    fp = wifi_wpa_popen("add_network", "r");
    if (!fp || fgets(buf, sizeof(buf), fp) == NULL)
    {
        if (fp)
        {
            pclose(fp);
        }
        Qhal_log_output("wifi add_network fail\n");
        wifi_send_event(QHAL_WIFI_EVENT_STA_CONNECT_FAIL);
        g_connect_thread_run = 0;
        return NULL;
    }
    pclose(fp);
    int net_id = atoi(buf);

    snprintf(cmd, sizeof(cmd), "wpa_cli -i " QHAL_WIFI_IFACE " set_network %d ssid '\"%s\"'",
             net_id, ssid);
    system(cmd);
    if (passwd[0] != '\0')
    {
        snprintf(cmd, sizeof(cmd), "wpa_cli -i " QHAL_WIFI_IFACE " set_network %d psk '\"%s\"'",
                 net_id, passwd);
    }
    else
    {
        snprintf(cmd, sizeof(cmd),
                 "wpa_cli -i " QHAL_WIFI_IFACE " set_network %d key_mgmt NONE", net_id);
    }
    system(cmd);
    snprintf(cmd, sizeof(cmd), "wpa_cli -i " QHAL_WIFI_IFACE " enable_network %d", net_id);
    system(cmd);
    snprintf(cmd, sizeof(cmd), "wpa_cli -i " QHAL_WIFI_IFACE " save_config");
    system(cmd);
    /* 实测 enable_network 后 wpa_supplicant 不一定主动发起关联（尤其目标 AP
     * 只在 BSS 缓存中、且位于 5G 频段时），必须 reassociate 强制触发 */
    snprintf(cmd, sizeof(cmd), "wpa_cli -i " QHAL_WIFI_IFACE " reassociate");
    system(cmd);

    Qhal_log_output("wifi connecting to ssid:%s ...\n", ssid);

    /* 轮询 wpa_state（500ms 周期，最长 25 秒） */
    for (i = 0; i < QHAL_WIFI_CONNECT_TIMEOUT_S * 2 && g_connect_thread_run; i++)
    {
        usleep(500000);
        if (wifi_wpa_status_get("wpa_state", buf, sizeof(buf)) != 0)
        {
            continue;
        }
        if (strcmp(buf, "COMPLETED") == 0)
        {
            break;
        }
        if (strcmp(buf, "4WAY_HANDSHAKE") == 0)
        {
            hs_fail_cnt++;
            if (hs_fail_cnt >= 6) /* 约 3 秒仍卡在 4 次握手 → 密码错误 */
            {
                Qhal_log_output("wifi 4-way handshake fail, pwd error\n");
                system("wpa_cli -i " QHAL_WIFI_IFACE " remove_network all > /dev/null 2>&1");
                wifi_send_event(QHAL_WIFI_EVENT_STA_PWD_ERROR);
                g_connect_thread_run = 0;
                return NULL;
            }
        }
    }

    if (i >= QHAL_WIFI_CONNECT_TIMEOUT_S * 2 || !g_connect_thread_run)
    {
        Qhal_log_output("wifi connect timeout\n");
        system("wpa_cli -i " QHAL_WIFI_IFACE " remove_network all > /dev/null 2>&1");
        wifi_send_event(QHAL_WIFI_EVENT_STA_CONNECT_FAIL);
        g_connect_thread_run = 0;
        return NULL;
    }

    /* 模组固件（NXP moal / AIC8800）关联成功后默认进入省电模式（PS）：下行帧随
     * DTIM 延迟投递甚至丢失，表现为 DHCP Discover/Select 无响应、MQTT PUBACK
     * 超时、OTA 下载中途停滞。IoT 常供电设备无需省电，关联成功后立即
     * 关闭；iw 不支持时回退 iwconfig，均失败仅记日志不阻断流程 */
    if (0 != system("iw dev " QHAL_WIFI_IFACE " set power_save off >/dev/null 2>&1"))
    {
        system("iwconfig " QHAL_WIFI_IFACE " power off >/dev/null 2>&1");
    }
    {
        char ps[32] = {0};
        FILE *pfp = popen("iw dev " QHAL_WIFI_IFACE " get power_save 2>/dev/null", "r");

        if (pfp)
        {
            if (fgets(ps, sizeof(ps), pfp) == NULL)
            {
                ps[0] = '\0';
            }
            pclose(pfp);
            ps[strcspn(ps, "\r\n")] = '\0';
            Qhal_log_output("wifi power_save: %s\n", ps[0] ? ps : "unknown(iw get fail)");
        }
    }

    /* 关联成功，获取 IP（阻塞至拿到租约或超时） */
#if defined(CONFIG_PLATFORM_BRANCH_SRG093XW_OC) || defined(CONFIG_PLATFORM_BRANCH_QSM603FCP_OC)
    /* SRG093XW/QSM603FCP（Yocto/busybox）：udhcpc 单次获取租约（-n 无租约退出，-q 获取后退出） */
    snprintf(cmd, sizeof(cmd), "udhcpc -i " QHAL_WIFI_IFACE " -n -q -t 10 -T 3");
#elif defined(CONFIG_PLATFORM_BRANCH_SH603ZA_OC)
    /* SH603ZA/Debian：dhclient 单次尝试获取租约
     * 注意 ISC dhclient 不支持 -timeout 参数 */
    snprintf(cmd, sizeof(cmd), "dhclient -1 -4 " QHAL_WIFI_IFACE);
#endif
    if (0 != system(cmd))
    {
        Qhal_log_output("wifi dhcp fail\n");
        wifi_send_event(QHAL_WIFI_EVENT_STA_LOST_IP);
        g_connect_thread_run = 0;
        return NULL;
    }

    if (wifi_wpa_status_get("ssid", buf, sizeof(buf)) == 0)
    {
        Qhal_log_output("wifi connected: ssid=%s\n", buf);
    }
    wifi_send_event(QHAL_WIFI_EVENT_STA_GOT_IP);
    g_connect_thread_run = 0;
    return NULL;
}

oprt_ret Qhal_wifi_stationConnect(char *ssid, char *passwd, char *bssid, quint8_t pdpcid)
{
    pthread_t tid;
    pthread_attr_t attr;
    char *args;

    UNUSED(bssid);
    UNUSED(pdpcid);

    if (NULL == ssid || ssid[0] == '\0')
    {
        return OPRT_INVALID_PARM;
    }
    wifi_ensure_env_ready();

    /* 若上一个连接线程还在跑，先停掉 */
    if (g_connect_thread_run)
    {
        g_connect_thread_run = 0;
        usleep(600000);
    }

    args = (char *)Qhal_mem_malloc(QHAL_WIFI_SSID_LEN + 1 + QHAL_WIFI_PASSWD_LEN + 1);
    if (NULL == args)
    {
        return OPRT_MALLOC_FAILED;
    }
    memset(args, 0, QHAL_WIFI_SSID_LEN + 1 + QHAL_WIFI_PASSWD_LEN + 1);
    snprintf(args, QHAL_WIFI_SSID_LEN + 1, "%s", ssid);
    snprintf(args + QHAL_WIFI_SSID_LEN + 1, QHAL_WIFI_PASSWD_LEN + 1, "%s", passwd ? passwd : "");

    pthread_attr_init(&attr);
    pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);
    g_connect_thread_run = 1;
    if (0 != pthread_create(&tid, &attr, wifi_connect_thread, args))
    {
        Qhal_mem_free(args);
        g_connect_thread_run = 0;
        return OPRT_COM_ERROR;
    }
    pthread_attr_destroy(&attr);
    return OPRT_OK;
}

oprt_ret Qhal_wifi_stationDisconnect(void)
{
    char cmd[128];

    if (g_connect_thread_run)
    {
        g_connect_thread_run = 0;
    }
    snprintf(cmd, sizeof(cmd), "pkill -f \"udhcpc -i %s\"", QHAL_WIFI_IFACE);
    system(cmd);
    snprintf(cmd, sizeof(cmd), "wpa_cli -i %s remove_network all", QHAL_WIFI_IFACE);
    system(cmd);
    snprintf(cmd, sizeof(cmd), "ip addr flush dev %s", QHAL_WIFI_IFACE);
    system(cmd);
#if defined(CONFIG_PLATFORM_BRANCH_SH603ZA_OC)
    /* SH603ZA/Debian：释放 dhclient 租约并清理残留进程 */
    snprintf(cmd, sizeof(cmd), "dhclient -r " QHAL_WIFI_IFACE " >/dev/null 2>&1");
    system(cmd);
    snprintf(cmd, sizeof(cmd), "pkill -f \"dhclient.*%s\"", QHAL_WIFI_IFACE);
    system(cmd);
#endif
    wifi_send_event(QHAL_WIFI_EVENT_STA_DISCONNECTED);
    return OPRT_OK;
}

oprt_ret Qhal_wifi_getFastConnectApInfo(Qhal_wifi_fastConnectedApInfo_t **info)
{
    UNUSED(info);
    return OPRT_NOT_SUPPORTED;
}

oprt_ret Qhal_wifi_stationFastConnect(Qhal_wifi_fastConnectedApInfo_t *info)
{
    UNUSED(info);
    return OPRT_NOT_SUPPORTED;
}

oprt_ret Qhal_wifi_stationGetSsid(char ssid[QHAL_WIFI_SSID_LEN + 1])
{
    char state[32];

    if (NULL == ssid)
    {
        return OPRT_INVALID_PARM;
    }
    ssid[0] = '\0';
    if (wifi_wpa_status_get("wpa_state", state, sizeof(state)) != 0 ||
        strcmp(state, "COMPLETED") != 0)
    {
        return OPRT_WIFI_GET_MAC_FAILED;
    }
    if (wifi_wpa_status_get("ssid", ssid, QHAL_WIFI_SSID_LEN + 1) != 0)
    {
        return OPRT_WIFI_GET_MAC_FAILED;
    }
    return OPRT_OK;
}

oprt_ret Qhal_wifi_stationGetBssid(quint8_t *mac)
{
    char state[32];
    char bssid_str[32];

    if (NULL == mac)
    {
        return OPRT_INVALID_PARM;
    }
    memset(mac, 0, QHAL_WIFI_MAC_LEN);
    if (wifi_wpa_status_get("wpa_state", state, sizeof(state)) != 0 ||
        strcmp(state, "COMPLETED") != 0)
    {
        return OPRT_WIFI_GET_MAC_FAILED;
    }
    if (wifi_wpa_status_get("bssid", bssid_str, sizeof(bssid_str)) != 0)
    {
        return OPRT_WIFI_GET_MAC_FAILED;
    }
    wifi_mac_str_to_bytes(bssid_str, mac);
    return OPRT_OK;
}

oprt_ret Qhal_wifi_stationGetRssi(qint8_t *rssi)
{
    FILE *fp;
    char line[128];

    if (NULL == rssi)
    {
        return OPRT_INVALID_PARM;
    }
    *rssi = 0;
    fp = wifi_wpa_popen("signal_poll", "r");
    if (!fp)
    {
        return OPRT_WIFI_GET_MAC_FAILED;
    }
    while (fgets(line, sizeof(line), fp) != NULL)
    {
        if (strncmp(line, "RSSI=", 5) == 0 || strncmp(line, "rssi=", 5) == 0)
        {
            *rssi = (qint8_t)strtol(line + 5, NULL, 10);
            pclose(fp);
            return OPRT_OK;
        }
    }
    pclose(fp);
    return OPRT_WIFI_GET_MAC_FAILED;
}

oprt_ret Qhal_wifi_stationGetStatus(Qhal_wifi_stationStat_e *stat)
{
    char state[32];
    char ip[24];
    FILE *fp;
    char line[256];

    if (NULL == stat)
    {
        return OPRT_INVALID_PARM;
    }
    *stat = QHAL_WIFI_STATION_STAT_IDLE;

    if (g_connect_thread_run)
    {
        *stat = QHAL_WIFI_STATION_STAT_CONNECTING;
        return OPRT_OK;
    }
    wifi_ensure_env_ready();
    if (wifi_wpa_status_get("wpa_state", state, sizeof(state)) != 0)
    {
        return OPRT_OK;
    }
    if (strcmp(state, "COMPLETED") != 0)
    {
        if (strcmp(state, "SCANNING") == 0 || strcmp(state, "ASSOCIATING") == 0 ||
            strcmp(state, "ASSOCIATED") == 0 || strcmp(state, "4WAY_HANDSHAKE") == 0)
        {
            *stat = QHAL_WIFI_STATION_STAT_CONNECTING;
        }
        return OPRT_OK;
    }

    /* 已关联，检查是否有 IP */
    fp = popen("ip -4 addr show " QHAL_WIFI_IFACE, "r");
    if (!fp)
    {
        *stat = QHAL_WIFI_STATION_STAT_CONN_SUCCESS;
        return OPRT_OK;
    }
    while (fgets(line, sizeof(line), fp) != NULL)
    {
        if (strstr(line, "inet ") != NULL && 1 == sscanf(line, "%*[^0-9]%23[0-9.]", ip))
        {
            *stat = QHAL_WIFI_STATION_STAT_GOT_IP;
            break;
        }
    }
    pclose(fp);
    if (*stat != QHAL_WIFI_STATION_STAT_GOT_IP)
    {
        *stat = QHAL_WIFI_STATION_STAT_CONN_SUCCESS;
    }
    return OPRT_OK;
}

qbool Qhal_wifi_getStaScanSupported(void)
{
    return TRUE;
}
