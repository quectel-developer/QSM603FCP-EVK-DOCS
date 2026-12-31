#include "qhal_wifi_base.h"
#include "qhal_errorCode.h"
#include "qhal_log.h"

#include <string.h>
#include <net/if.h>
#include <netinet/in.h>
#include <sys/ioctl.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>

#if defined(CONFIG_PLATFORM_BRANCH_SRG093XW_OC)
#define WIFI_INTERFACE_NAME "mlan0" /* SRG093XW：NXP moal（SDIO） */
#elif defined(CONFIG_PLATFORM_BRANCH_SH603ZA_OC) || defined(CONFIG_PLATFORM_BRANCH_QSM603FCP_OC)
#define WIFI_INTERFACE_NAME "wlan0" /* SH603ZA：AIC8800（SDIO）；QSM603FCP：SKWIFI6621S（built-in） */
#endif

Qhal_wifi_eventCb_f wifi_eventCb = NULL;

/* 板级环境自拉起（幂等，仅首次生效）：驱动未加载则按板型加载，
 * wpa_supplicant 未运行则拉起（station 层全部经 wpa_cli 操作）。
 * SRG093XW（i.MX93）：NXP moal，出厂由 bt_combo.sh 手动 modprobe，
 * 系统重启后无人执行会导致 mlan0 消失、配网无法收网，此处保证自包含。 */
/* 驱动层自愈：接口在则直接返回，缺失才加载。独立导出供 BLE 侧调用
 *（combo 芯片：moal 固件加载会 reset wifi+BT 整芯，BT 必须在 wifi
 * 驱动之后初始化，对齐出厂 bt_combo.sh 的 mlan→moal→btnxpuart 顺序） */
/* 返回 1 = 本次执行了驱动加载（可能 reset 过 combo 芯片，调用方据此
 * 决定是否需要重建 BT）；返回 0 = 驱动已就绪，未做任何变动 */
quint8_t wifi_ensure_drivers_loaded(void)
{
    FILE *fp;
    int i;
    static quint8_t s_reloaded = 0;

    if (access("/sys/class/net/" WIFI_INTERFACE_NAME, F_OK) == 0)
    {
        return 0; /* 接口在，驱动正常，不动 */
    }

#ifdef CONFIG_PLATFORM_BRANCH_SRG093XW_OC
    /* moal 的 mod_para 参数文件是 rootfs 资产，且不同批次镜像文件名不同
     * （官方为 wifi_mod_para.conf，含校准数据；部分镜像为 wifi_mod_param.conf）。
     * 优先用官方名，两个都缺失时自生成空 conf 兜底（空参数 = 驱动全默认） */
    if (access("/lib/firmware/nxp/wifi_mod_para.conf", F_OK) == 0)
    {
        system("modprobe mlan >/dev/null 2>&1");
        system("modprobe moal mod_para=nxp/wifi_mod_para.conf >/dev/null 2>&1");
    }
    else
    {
        if (access("/lib/firmware/nxp/wifi_mod_param.conf", F_OK) != 0)
        {
            system("mkdir -p /lib/firmware/nxp >/dev/null 2>&1");
            fp = fopen("/lib/firmware/nxp/wifi_mod_param.conf", "w");
            if (fp)
            {
                fclose(fp);
            }
            Qhal_log_output("wifi_mod_param.conf missing, created empty\n");
        }
        system("modprobe mlan >/dev/null 2>&1");
        system("modprobe moal mod_para=nxp/wifi_mod_param.conf >/dev/null 2>&1");
    }
    for (i = 0; i < 25; i++) /* 驱动注册接口最多等 5s */
    {
        if (access("/sys/class/net/" WIFI_INTERFACE_NAME, F_OK) == 0)
        {
            break;
        }
        usleep(200 * 1000);
    }
    if (access("/sys/class/net/" WIFI_INTERFACE_NAME, F_OK) != 0 && !s_reloaded)
    {
        /* 带参数加载失败（conf 参数与固件不匹配等）：卸载后降级
         * 不带 mod_para 重载，由驱动使用内置默认参数。仅降级一次：
         * rmmod moal 会 reset combo 芯片打断 BT，禁止反复 reload */
        s_reloaded = 1;
        system("rmmod moal >/dev/null 2>&1");
        usleep(500 * 1000);
        system("modprobe moal >/dev/null 2>&1");
        for (i = 0; i < 25; i++)
        {
            if (access("/sys/class/net/" WIFI_INTERFACE_NAME, F_OK) == 0)
            {
                break;
            }
            usleep(200 * 1000);
        }
        Qhal_log_output("retry modprobe without mod_para\n");
    }
#endif
    Qhal_log_output("%s %s\n", WIFI_INTERFACE_NAME,
                    access("/sys/class/net/" WIFI_INTERFACE_NAME, F_OK) == 0 ? "ready" : "MISSING");
    return 1; /* 本次执行了加载动作，芯片可能被 reset */
}

void wifi_ensure_env_ready(void)
{
    FILE *fp;
    int i;

    /* 非一次性幂等：每次入口快速校验（access/pidof 开销可忽略），环境
     * 齐备立即返回，缺失才修复——驱动/wpa_supplicant 中途挂掉后，
     * 后续任意接口调用均可自愈，无需重启程序 */
    wifi_ensure_drivers_loaded();

    /* 以 ctrl 接口可用性判活（进程在跑但失去接口绑定时 pidof 会误判"就绪"，
     * 典型场景：驱动降载/接口消失重现后 wpa_supplicant 僵死）。
     * ctrl 不可用则清残留实例/socket 后重新拉起。
     * 各平台统一：station 层全部经 wpa_cli 操作，必须保证 ctrl 可用 */
    if (system("wpa_cli -i " WIFI_INTERFACE_NAME " status >/dev/null 2>&1") != 0)
    {
        if (access("/etc/wpa_supplicant.conf", F_OK) != 0)
        {
            fp = fopen("/etc/wpa_supplicant.conf", "w");
            if (fp)
            {
                fputs("ctrl_interface=/var/run/wpa_supplicant\nupdate_config=1\n", fp);
                fclose(fp);
            }
        }
        system("killall wpa_supplicant >/dev/null 2>&1");
        usleep(200 * 1000); /* 等残留实例退出，避免抢占接口 */
        system("rm -f /var/run/wpa_supplicant/" WIFI_INTERFACE_NAME " >/dev/null 2>&1");
        system("wpa_supplicant -B -i " WIFI_INTERFACE_NAME
               " -c /etc/wpa_supplicant.conf >/dev/null 2>&1");
        for (i = 0; i < 15; i++) /* ctrl socket 最多等 3s */
        {
            if (system("wpa_cli -i " WIFI_INTERFACE_NAME " status >/dev/null 2>&1") == 0)
            {
                break;
            }
            usleep(200 * 1000);
        }
        Qhal_log_output("wpa_supplicant %s\n",
                        system("wpa_cli -i " WIFI_INTERFACE_NAME " status >/dev/null 2>&1") == 0 ? "ready" : "MISSING");
    }
}

oprt_ret Qhal_wifi_setEventCb(Qhal_wifi_eventCb_f cb)
{
    wifi_ensure_env_ready();
    wifi_eventCb = cb;
    return OPRT_OK;
}

oprt_ret Qhal_wifi_setCurChannel(quint8_t chan)
{
    UNUSED(chan);
    return OPRT_NOT_SUPPORTED;
}

oprt_ret Qhal_wifi_getCurChannel(quint8_t *chan)
{
    UNUSED(chan);
    return OPRT_NOT_SUPPORTED;
}

#ifdef LINUX_UBUNTU_PI4B_OC
// 前缀长度转点分十进制子网掩码
static void prefix_to_netmask(int prefix, uint8_t *mask)
{
    uint32_t netmask = 0;
    for (int i = 0; i < prefix; i++)
    {
        netmask |= (1 << (31 - i));
    }
    memcpy(mask, &netmask, sizeof(netmask));
}
#endif

oprt_ret Qhal_wifi_setSniffer(qbool enable, Qhal_wifi_snifferCb_f cb)
{
    UNUSED(enable);
    UNUSED(cb);
    return OPRT_NOT_SUPPORTED;
}

oprt_ret Qhal_wifi_getIp(Qhal_wifi_interface_e interface, Qhal_wifi_ip_t *ip)
{
    char cmd[256];
    char buffer[64];
    FILE *fp;
    int prefix = -1;

    UNUSED(interface);

    if (ip == NULL)
    {
        return OPRT_INVALID_PARM;
    }
    memset(ip, 0, sizeof(*ip));

    /* 获取 IP 地址和子网掩码前缀长度 */
    snprintf(cmd, sizeof(cmd),
             "ip -4 addr show " WIFI_INTERFACE_NAME
             " | grep -oP '(?<=inet\\s)\\d+(\\.\\d+){3}/\\d+'");
    fp = popen(cmd, "r");
    if (fp == NULL)
    {
        perror("popen");
        return OPRT_WIFI_GET_IP_FAILED;
    }
    if (fgets(buffer, sizeof(buffer), fp) != NULL)
    {
        buffer[strcspn(buffer, "\n")] = 0; /* 去除换行符 */
        char *slash = strchr(buffer, '/');
        if (slash)
        {
            *slash = '\0';
            prefix = atoi(slash + 1);
            snprintf((char *)ip->ip, sizeof(ip->ip), "%.15s", buffer);
        }
    }
    pclose(fp);

    if (prefix < 0)
    {
        return OPRT_NOT_FOUND;
    }

    /* 前缀长度转点分十进制子网掩码 */
    {
        quint32_t netmask = 0;
        int i;
        for (i = 0; i < prefix; i++)
        {
            netmask |= (1u << (31 - i));
        }
        snprintf((char *)ip->mask, sizeof(ip->mask), "%u.%u.%u.%u",
                 (netmask >> 24) & 0xFF, (netmask >> 16) & 0xFF, (netmask >> 8) & 0xFF,
                 netmask & 0xFF);
    }

    /* 获取网关 */
    snprintf(cmd, sizeof(cmd),
             "ip route show default dev " WIFI_INTERFACE_NAME
             " | grep -oP '(?<=via\\s)\\d+(\\.\\d+){3}'");
    fp = popen(cmd, "r");
    if (fp == NULL)
    {
        return OPRT_WIFI_GET_IP_FAILED;
    }
    if (fgets(buffer, sizeof(buffer), fp) != NULL)
    {
        buffer[strcspn(buffer, "\n")] = 0;
        snprintf((char *)ip->gw, sizeof(ip->gw), "%.15s", buffer);
    }
    pclose(fp);
    return OPRT_OK;
}

oprt_ret Qhal_wifi_setMac(Qhal_wifi_interface_e interface, quint8_t mac[QHAL_WIFI_MAC_LEN])
{
    UNUSED(interface);
    UNUSED(mac);
    return OPRT_NOT_SUPPORTED;
}

oprt_ret Qhal_wifi_getMac(Qhal_wifi_interface_e interface, quint8_t mac[QHAL_WIFI_MAC_LEN])
{
    struct ifreq ifr;
    int sock;

    UNUSED(interface);

    if (NULL == mac)
    {
        return OPRT_INVALID_PARM;
    }
    memset(mac, 0, QHAL_WIFI_MAC_LEN);

    sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_IP);
    if (-1 == sock)
    {
        return OPRT_COM_ERROR;
    }
    memset(&ifr, 0, sizeof(ifr));
    strncpy(ifr.ifr_name, WIFI_INTERFACE_NAME, IFNAMSIZ - 1);
    if (0 != ioctl(sock, SIOCGIFHWADDR, &ifr))
    {
        close(sock);
        return OPRT_COM_ERROR;
    }
    memcpy(mac, (unsigned char *)ifr.ifr_ifru.ifru_hwaddr.sa_data, QHAL_WIFI_MAC_LEN);
    close(sock);
    return OPRT_OK;
}

oprt_ret Qhal_wifi_setWorkMode(Qhal_wifi_workMode_e mode)
{
    UNUSED(mode);
    return OPRT_NOT_SUPPORTED;
}

oprt_ret Qhal_wifi_getWorkMode(Qhal_wifi_workMode_e *mode)
{
    UNUSED(mode);
    return OPRT_NOT_SUPPORTED;
}

