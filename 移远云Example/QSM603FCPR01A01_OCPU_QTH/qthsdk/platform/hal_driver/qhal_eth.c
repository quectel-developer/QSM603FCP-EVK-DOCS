/*************************************************************************
** @version : 0.0.1
** @date : 2025.11.20
** @brief : Ethernet HAL implementation (i.MX93 Linux)
** @note  网口由 Linux 内核网络栈管理：
**        - 链路/地址事件通过 rtnetlink 监听（NETLINK_ROUTE）
**        - PHY 状态读 /sys/class/net/<if>/carrier
**        - IP/掩码/MAC 通过 ioctl 获取，网关解析 /proc/net/route
**        - DHCP：SRG093XW 用 busybox udhcpc（-b 后台等待）；SH603ZA 用 dhclient
** @copyright Copyright 2022-2025 Quectel Inc. All Rights Reserved.
*************************************************************************/

#include "qhal_eth.h"
#include "qhal_errorCode.h"
#include "qhal_log.h"
#include "qhal_os_define.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <pthread.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <net/if.h>
#include <netinet/in.h>
#include <linux/netlink.h>
#include <linux/rtnetlink.h>

/* 部分交叉工具链的 <net/if.h> 不暴露 IFF_LOWER_UP（在 __USE_MISC 条件内），补定义 */
#ifndef IFF_LOWER_UP
#define IFF_LOWER_UP 0x10000
#endif

/* 有线网口选择：i.MX93 双口（eth0=FEC / eth1=DWMAC），init 时自动选择
 * 插线的网口（pdpcid 仅作通道标识透传） */
#ifdef CONFIG_PLATFORM_BRANCH_QSM603FCP_OC
/* QSM603FCP（MT8371）：enp3s0/enp4s0/end0 三口，均为可预测命名 */
#define QHAL_ETH_IFACE_CANDS {"enp3s0", "enp4s0", "end0"}
#define QHAL_ETH_IFACE_DEFAULT "enp3s0"
#else
#define QHAL_ETH_IFACE_CANDS {"eth0", "eth1"}
#define QHAL_ETH_IFACE_DEFAULT "eth0"
#endif
static char g_eth_ifname[IFNAMSIZ] = QHAL_ETH_IFACE_DEFAULT;
#ifdef CONFIG_PLATFORM_BRANCH_SRG093XW_OC
#define QHAL_ETH_UDHCPC_LEASE_RETRY (5)  /* udhcpc -t：单轮 Discover 次数 */
#define QHAL_ETH_UDHCPC_LEASE_TIMEOUT_S (3) /* udhcpc -T：单次等待秒数 */
#endif
#ifdef CONFIG_PLATFORM_BRANCH_QSM603FCP_OC
#define QHAL_ETH_UDHCPC_LEASE_RETRY (5)  /* udhcpc -t：单轮 Discover 次数 */
#define QHAL_ETH_UDHCPC_LEASE_TIMEOUT_S (3) /* udhcpc -T：单次等待秒数 */
#endif

typedef struct
{
    qbool init_flag;
    quint8_t pdpcid;
    Qhal_eth_eventCb_f event_cb;
    unsigned int ifindex;   /* eth0 接口索引（netlink 事件过滤用） */
    pthread_t nl_thread;
    volatile quint8_t nl_run;
    int nl_fd;
    qbool last_lower_up;    /* 上次 IFF_LOWER_UP（去抖） */
    qbool last_has_v4;      /* 上次是否已有 IPv4 地址（去抖） */
} qhal_eth_ctx_t;

static qhal_eth_ctx_t g_eth_ctx = {0};

/******************************************************************************
 * 底层工具：ioctl 读接口 flags / 地址
 ******************************************************************************/
static int eth_socket_open(void)
{
    return socket(AF_INET, SOCK_DGRAM, 0);
}

static unsigned int eth_get_flags(int fd)
{
    struct ifreq ifr;
    memset(&ifr, 0, sizeof(ifr));
    snprintf(ifr.ifr_name, sizeof(ifr.ifr_name), "%s", g_eth_ifname);
    if (ioctl(fd, SIOCGIFFLAGS, &ifr) < 0)
    {
        return 0;
    }
    return (unsigned int)ifr.ifr_flags;
}

/* 读 /sys/class/net/eth0/carrier：1=插线 0/读失败=未连接 */
static int eth_get_carrier(void)
{
    char path[64];
    char buf[8];
    int fd;
    ssize_t n;

    snprintf(path, sizeof(path), "/sys/class/net/%s/carrier", g_eth_ifname);
    fd = open(path, O_RDONLY);
    if (fd < 0)
    {
        return 0; /* 接口 down 时该文件可能返回 EINVAL，视为未连接 */
    }
    n = read(fd, buf, sizeof(buf) - 1);
    close(fd);
    if (n <= 0)
    {
        return 0;
    }
    buf[n] = '\0';
    return (buf[0] == '1') ? 1 : 0;
}

/******************************************************************************
 * 事件上报（netlink 线程内调用）
 ******************************************************************************/
#if defined(CONFIG_PLATFORM_BRANCH_SRG093XW_OC) || defined(CONFIG_PLATFORM_BRANCH_QSM603FCP_OC)
static void eth_udhcpc_stop(void);
static void eth_udhcpc_start(void);
/* 调用点统一使用 eth_dhcp_* 名称，SRG093XW/QSM603FCP 分支映射回 udhcpc 实现 */
#define eth_dhcp_stop eth_udhcpc_stop
#define eth_dhcp_start eth_udhcpc_start
#elif defined(CONFIG_PLATFORM_BRANCH_SH603ZA_OC)
static void eth_dhcp_stop(void);
static void eth_dhcp_start(void);
#endif

static void eth_report_event(Qhal_eth_event_e event)
{
    Qhal_log_output("[QHAL-ETH] event:%d\r\n", (int)event);
    if (g_eth_ctx.event_cb)
    {
        g_eth_ctx.event_cb(event, NULL);
    }
}

/******************************************************************************
 * rtnetlink 监听线程：PHY 载波变化 + IPv4 地址变化
 ******************************************************************************/
static void eth_nl_handle_link(struct ifinfomsg *ifi)
{
    qbool lower_up;

    if (ifi->ifi_index != (int)g_eth_ctx.ifindex)
    {
        return;
    }
    lower_up = (ifi->ifi_flags & IFF_LOWER_UP) ? TRUE : FALSE;
    if (lower_up != g_eth_ctx.last_lower_up)
    {
        g_eth_ctx.last_lower_up = lower_up;
        eth_report_event(lower_up ? QHAL_ETH_EVENT_PHY_CONNECTED
                                  : QHAL_ETH_EVENT_PHY_DISCONNECTED);
        if (lower_up)
        {
            /* 载波出现时确保 DHCP 客户端在跑：connect 时若无载波，
             * udhcpc 会因接口 down 初始化失败退出，此处补启动 */
            eth_dhcp_start();
        }
        else
        {
            /* 拔线即失去 IP（carrier off 后内核清地址） */
            g_eth_ctx.last_has_v4 = FALSE;
        }
    }
}

static void eth_nl_handle_addr(struct ifaddrmsg *ifa, int is_del)
{
    if (ifa->ifa_index != g_eth_ctx.ifindex || ifa->ifa_family != AF_INET)
    {
        return;
    }
    if (is_del)
    {
        g_eth_ctx.last_has_v4 = FALSE;
    }
    else if (!g_eth_ctx.last_has_v4)
    {
        g_eth_ctx.last_has_v4 = TRUE;
        /* 地址配置成功即视为 DHCP 成功（udhcpc 配地址触发本事件） */
        eth_report_event(QHAL_ETH_EVENT_DHCP_SUCCESS);
    }
}

static void *eth_nl_thread(void *arg)
{
    char buf[4096];
    struct sockaddr_nl sa;
    int fd;

    UNUSED(arg);

    memset(&sa, 0, sizeof(sa));
    sa.nl_family = AF_NETLINK;
    sa.nl_groups = RTMGRP_LINK | RTMGRP_IPV4_IFADDR;

    fd = socket(AF_NETLINK, SOCK_RAW, NETLINK_ROUTE);
    if (fd < 0)
    {
        Qhal_log_output("[QHAL-ETH] netlink socket failed:%d\r\n", errno);
        return NULL;
    }
    if (bind(fd, (struct sockaddr *)&sa, sizeof(sa)) < 0)
    {
        Qhal_log_output("[QHAL-ETH] netlink bind failed:%d\r\n", errno);
        close(fd);
        return NULL;
    }
    g_eth_ctx.nl_fd = fd;

    while (g_eth_ctx.nl_run)
    {
        struct pollfd pfd;
        ssize_t len;
        struct nlmsghdr *nh;
        int pret;

        /* netlink socket 不支持 shutdown()，无法从外部唤醒阻塞的 recv，
         * 用 poll + 超时轮询 nl_run，保证 deinit 时线程能自然退出 */
        pfd.fd = fd;
        pfd.events = POLLIN;
        pret = poll(&pfd, 1, 500);
        if (pret < 0)
        {
            if (EINTR == errno)
            {
                continue;
            }
            break;
        }
        if (0 == pret)
        {
            continue; /* 超时，回查 nl_run */
        }
        len = recv(fd, buf, sizeof(buf), 0);
        if (len <= 0)
        {
            if (len < 0 && (EINTR == errno))
            {
                continue;
            }
            break;
        }
        for (nh = (struct nlmsghdr *)buf; NLMSG_OK(nh, (unsigned)len);
             nh = NLMSG_NEXT(nh, len))
        {
            if (nh->nlmsg_type == NLMSG_DONE || nh->nlmsg_type == NLMSG_ERROR)
            {
                continue;
            }
            if (nh->nlmsg_type == RTM_NEWLINK || nh->nlmsg_type == RTM_DELLINK)
            {
                eth_nl_handle_link((struct ifinfomsg *)NLMSG_DATA(nh));
            }
            else if (nh->nlmsg_type == RTM_NEWADDR)
            {
                eth_nl_handle_addr((struct ifaddrmsg *)NLMSG_DATA(nh), 0);
            }
            else if (nh->nlmsg_type == RTM_DELADDR)
            {
                eth_nl_handle_addr((struct ifaddrmsg *)NLMSG_DATA(nh), 1);
            }
        }
    }

    close(fd);
    g_eth_ctx.nl_fd = -1;
    return NULL;
}

/******************************************************************************
 * DHCP 进程管理
 ******************************************************************************/
#if defined(CONFIG_PLATFORM_BRANCH_SRG093XW_OC) || defined(CONFIG_PLATFORM_BRANCH_QSM603FCP_OC)
static void eth_udhcpc_stop(void)
{
    char cmd[128];
    /* 不用 pid 文件：udhcpc -b 转后台后 pid 会变化，pid 文件不可靠，
     * 按命令行模式精确匹配本接口的 udhcpc 实例 */
    snprintf(cmd, sizeof(cmd), "pkill -f 'udhcpc -i %s' 2>/dev/null", g_eth_ifname);
    (void)system(cmd);
}

static void eth_udhcpc_start(void)
{
    char cmd[256];
    /* 先清旧实例再启动，避免重复 lease 维护；
     * -t/-T：单轮 Discover 重试 5 次 x 3s；
     * 无载波时 udhcpc 会初始化失败退出，载波出现时由 netlink 线程补启动 */
    eth_udhcpc_stop();
    snprintf(cmd, sizeof(cmd),
             "udhcpc -i %s -b -t %d -T %d >/dev/null 2>&1 &",
             g_eth_ifname, QHAL_ETH_UDHCPC_LEASE_RETRY,
             QHAL_ETH_UDHCPC_LEASE_TIMEOUT_S);
    (void)system(cmd);
}
#elif defined(CONFIG_PLATFORM_BRANCH_SH603ZA_OC)
static void eth_dhcp_stop(void)
{
    char cmd[128];
    /* 释放租约并按接口清理残留 dhclient 进程 */
    snprintf(cmd, sizeof(cmd), "dhclient -r %s >/dev/null 2>&1", g_eth_ifname);
    (void)system(cmd);
    snprintf(cmd, sizeof(cmd), "pkill -f \"dhclient.*%s\" 2>/dev/null", g_eth_ifname);
    (void)system(cmd);
}

static void eth_dhcp_start(void)
{
    char cmd[256];
    /* 先清旧实例再启动；-1 单次尝试后退出，后台执行避免阻塞 netlink 线程；
     * 无载波时 dhclient 获取失败退出，载波出现时由 netlink 线程补启动 */
    eth_dhcp_stop();
    snprintf(cmd, sizeof(cmd), "dhclient -1 -4 %s >/dev/null 2>&1 &", g_eth_ifname);
    (void)system(cmd);
}
#endif

/******************************************************************************
 * HAL 接口实现
 ******************************************************************************/
/* 双网口自动选择：优先取 carrier=1（插线）的网口，否则取第一个存在的网口 */
static void eth_pick_iface(void)
{
    static const char *cands[] = QHAL_ETH_IFACE_CANDS;
    char path[64];
    char buf[8];
    int fd;
    ssize_t n;
    quint32_t i;

    for (i = 0; i < sizeof(cands) / sizeof(cands[0]); i++)
    {
        snprintf(path, sizeof(path), "/sys/class/net/%s/carrier", cands[i]);
        fd = open(path, O_RDONLY);
        if (fd < 0)
        {
            continue;
        }
        n = read(fd, buf, sizeof(buf) - 1);
        close(fd);
        if (n > 0)
        {
            buf[n] = '\0';
            if (buf[0] == '1')
            {
                snprintf(g_eth_ifname, sizeof(g_eth_ifname), "%s", cands[i]);
                return;
            }
        }
    }
    /* 都无载波：取第一个存在的网口（默认口在本板不存在时 init 会失败） */
    for (i = 0; i < sizeof(cands) / sizeof(cands[0]); i++)
    {
        snprintf(path, sizeof(path), "/sys/class/net/%s", cands[i]);
        if (access(path, F_OK) == 0)
        {
            snprintf(g_eth_ifname, sizeof(g_eth_ifname), "%s", cands[i]);
            return;
        }
    }
}

oprt_ret Qhal_eth_init(quint8_t pdpcid, Qhal_eth_eventCb_f cb)
{
    int fd;
    unsigned int ifindex;

    if (g_eth_ctx.init_flag)
    {
        return OPRT_OK;
    }

    eth_pick_iface();
    fd = eth_socket_open();
    if (fd < 0)
    {
        return OPRT_ETH_INIT_FAILED;
    }
    /* 确认网口存在 */
    ifindex = if_nametoindex(g_eth_ifname);
    if (0 == ifindex)
    {
        close(fd);
        Qhal_log_output("[QHAL-ETH] iface %s not found\r\n", g_eth_ifname);
        return OPRT_ETH_INIT_FAILED;
    }

    memset(&g_eth_ctx, 0, sizeof(g_eth_ctx));
    g_eth_ctx.pdpcid = pdpcid;
    g_eth_ctx.event_cb = cb;
    g_eth_ctx.ifindex = ifindex;
    g_eth_ctx.nl_fd = -1;
    g_eth_ctx.init_flag = TRUE;
    /* 记录当前基线（载波/已有 v4 地址），避免监听线程启动时重复上报 */
    g_eth_ctx.last_lower_up = (eth_get_flags(fd) & IFF_LOWER_UP) ? TRUE : FALSE;
    close(fd);
    {
        Qhal_eth_ip_t tmp;
        memset(&tmp, 0, sizeof(tmp));
        g_eth_ctx.last_has_v4 = (OPRT_OK == Qhal_eth_getIp(pdpcid, &tmp)) ? TRUE : FALSE;
    }

    g_eth_ctx.nl_run = 1;
    if (pthread_create(&g_eth_ctx.nl_thread, NULL, eth_nl_thread, NULL) != 0)
    {
        g_eth_ctx.init_flag = FALSE;
        g_eth_ctx.nl_run = 0;
        memset(&g_eth_ctx, 0, sizeof(g_eth_ctx));
        return OPRT_ETH_INIT_FAILED;
    }
    Qhal_log_output("[QHAL-ETH] init ok, pdpcid:%d ifindex:%u carrier:%d\r\n",
                    pdpcid, ifindex, eth_get_carrier());
    return OPRT_OK;
}

oprt_ret Qhal_eth_deinit(quint8_t pdpcid)
{
    UNUSED(pdpcid);

    if (!g_eth_ctx.init_flag)
    {
        return OPRT_OK;
    }

    eth_dhcp_stop();

    g_eth_ctx.nl_run = 0;
    if (g_eth_ctx.nl_fd >= 0)
    {
        shutdown(g_eth_ctx.nl_fd, SHUT_RDWR);
    }
    pthread_join(g_eth_ctx.nl_thread, NULL);

    memset(&g_eth_ctx, 0, sizeof(g_eth_ctx));
    Qhal_log_output("[QHAL-ETH] deinit ok\r\n");
    return OPRT_OK;
}

oprt_ret Qhal_eth_connect(quint8_t pdpcid)
{
    int fd;
    struct ifreq ifr;

    if (!g_eth_ctx.init_flag)
    {
        return OPRT_ETH_INIT_FAILED;
    }

    /* 拉起接口（ioctl 置 IFF_UP，等价 ip link set eth0 up） */
    fd = eth_socket_open();
    if (fd < 0)
    {
        return OPRT_ETH_CONNECT_FAILED;
    }
    memset(&ifr, 0, sizeof(ifr));
    snprintf(ifr.ifr_name, sizeof(ifr.ifr_name), "%s", g_eth_ifname);
    if (ioctl(fd, SIOCGIFFLAGS, &ifr) < 0)
    {
        close(fd);
        return OPRT_ETH_CONNECT_FAILED;
    }
    ifr.ifr_flags |= (short)IFF_UP;
    if (ioctl(fd, SIOCSIFFLAGS, &ifr) < 0)
    {
        close(fd);
        return OPRT_ETH_CONNECT_FAILED;
    }
    close(fd);

    /* 启动 DHCP 客户端；carrier 就绪后自动完成获取，
     * 地址配置触发 netlink RTM_NEWADDR -> 上报 DHCP_SUCCESS */
    eth_dhcp_start();

    Qhal_log_output("[QHAL-ETH] connect, pdpcid:%d\r\n", pdpcid);
    return OPRT_OK;
}

oprt_ret Qhal_eth_disconnect(quint8_t pdpcid)
{
    int fd;
    struct ifreq ifr;

    if (!g_eth_ctx.init_flag)
    {
        return OPRT_OK;
    }

    eth_dhcp_stop();

    fd = eth_socket_open();
    if (fd < 0)
    {
        return OPRT_ETH_DISCONNECT_FAILED;
    }
    memset(&ifr, 0, sizeof(ifr));
    snprintf(ifr.ifr_name, sizeof(ifr.ifr_name), "%s", g_eth_ifname);
    if (ioctl(fd, SIOCGIFFLAGS, &ifr) < 0)
    {
        close(fd);
        return OPRT_ETH_DISCONNECT_FAILED;
    }
    ifr.ifr_flags &= (short)~IFF_UP;
    if (ioctl(fd, SIOCSIFFLAGS, &ifr) < 0)
    {
        close(fd);
        return OPRT_ETH_DISCONNECT_FAILED;
    }
    close(fd);

    Qhal_log_output("[QHAL-ETH] disconnect, pdpcid:%d\r\n", pdpcid);
    return OPRT_OK;
}

qbool Qhal_eth_getStatus(quint8_t pdpcid)
{
    UNUSED(pdpcid);

    if (!g_eth_ctx.init_flag)
    {
        return FALSE;
    }
    /* PHY 载波状态：是否插入网线 */
    return eth_get_carrier() ? TRUE : FALSE;
}

oprt_ret Qhal_eth_getIp(quint8_t pdpcid, Qhal_eth_ip_t *ip)
{
    int fd;
    struct ifreq ifr;
    struct sockaddr_in *sin;

    UNUSED(pdpcid);

    if (NULL == ip)
    {
        return OPRT_INVALID_PARM;
    }
    memset(ip, 0, sizeof(*ip));

    if (!g_eth_ctx.init_flag)
    {
        return OPRT_ETH_GET_IP_FAILED;
    }

    fd = eth_socket_open();
    if (fd < 0)
    {
        return OPRT_ETH_GET_IP_FAILED;
    }

    /* IP 地址 */
    memset(&ifr, 0, sizeof(ifr));
    snprintf(ifr.ifr_name, sizeof(ifr.ifr_name), "%s", g_eth_ifname);
    if (ioctl(fd, SIOCGIFADDR, &ifr) == 0)
    {
        sin = (struct sockaddr_in *)&ifr.ifr_addr;
        inet_ntop(AF_INET, &sin->sin_addr, (char *)ip->ip, sizeof(ip->ip));
    }

    /* 子网掩码 */
    memset(&ifr, 0, sizeof(ifr));
    snprintf(ifr.ifr_name, sizeof(ifr.ifr_name), "%s", g_eth_ifname);
    if (ioctl(fd, SIOCGIFNETMASK, &ifr) == 0)
    {
        sin = (struct sockaddr_in *)&ifr.ifr_netmask;
        inet_ntop(AF_INET, &sin->sin_addr, (char *)ip->mask, sizeof(ip->mask));
    }
    close(fd);

    if ('\0' == ((char *)ip->ip)[0])
    {
        return OPRT_NOT_FOUND;
    }

    /* 网关：解析 /proc/net/route，取 eth0 的默认路由网关 */
    {
        FILE *fp = fopen("/proc/net/route", "r");
        char line[256];
        char iface[IFNAMSIZ];
        unsigned long dest, gw;
        int found = 0;
        if (fp)
        {
            /* 跳过表头 */
            if (fgets(line, sizeof(line), fp))
            {
                while (fgets(line, sizeof(line), fp))
                {
                    if (sscanf(line, "%15s %lx %lx", iface, &dest, &gw) == 3)
                    {
                        if (strcmp(iface, g_eth_ifname) == 0 && 0 == dest && 0 != gw)
                        {
                            struct in_addr in;
                            in.s_addr = (in_addr_t)gw;
                            inet_ntop(AF_INET, &in, (char *)ip->gw, sizeof(ip->gw));
                            found = 1;
                            break;
                        }
                    }
                }
            }
            fclose(fp);
        }
        (void)found; /* 无默认路由时 gw 置空，不算失败 */
    }

    Qhal_log_output("[QHAL-ETH] ip:%s mask:%s gw:%s\r\n",
                    (char *)ip->ip, (char *)ip->mask, (char *)ip->gw);
    return OPRT_OK;
}

oprt_ret Qhal_eth_getMac(quint8_t pdpcid, quint8_t mac[QHAL_ETH_MAC_LEN])
{
    int fd;
    struct ifreq ifr;

    UNUSED(pdpcid);

    if (NULL == mac)
    {
        return OPRT_INVALID_PARM;
    }

    if (!g_eth_ctx.init_flag)
    {
        return OPRT_ETH_INIT_FAILED;
    }

    fd = eth_socket_open();
    if (fd < 0)
    {
        return OPRT_ETH_INIT_FAILED;
    }
    memset(&ifr, 0, sizeof(ifr));
    snprintf(ifr.ifr_name, sizeof(ifr.ifr_name), "%s", g_eth_ifname);
    if (ioctl(fd, SIOCGIFHWADDR, &ifr) < 0)
    {
        close(fd);
        return OPRT_ETH_INIT_FAILED;
    }
    close(fd);
    memcpy(mac, ifr.ifr_hwaddr.sa_data, QHAL_ETH_MAC_LEN);

    Qhal_log_output("[QHAL-ETH] mac:%02x:%02x:%02x:%02x:%02x:%02x\r\n",
                    mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
    return OPRT_OK;
}
