#include "qhal_ble_base.h"
#include "qhal_errorCode.h"
#include "qhal_memory.h"
#include "qhal_log.h"
#include "qhal_sdk_config.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#if 1 == CONFIG_PLATFORM_ENABLE_BLE
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <bluetooth/bluetooth.h>
#include <bluetooth/hci.h>
#include <bluetooth/hci_lib.h>
extern oprt_ret Qhal_ble_serverDeinit(void);
#endif

// 全局变量
static Qhal_ble_noticeCb_f g_notice_func = NULL;
static Qhal_ble_actvState_e g_ble_state = QHAL_BLE_ACTV_IDLE;
static int g_ble_fd = -1;
static uint8_t g_ble_mac[QHAL_BLE_MAC_LEN] = {0x00, 0x11, 0x22, 0x33, 0x44, 0x55};
extern void ble_event_handler(Qhal_ble_notice_e notice, void *param);

// BLUEZ相关定义
#if 1 == CONFIG_PLATFORM_ENABLE_BLE
#define HCI_MAX_DEVICES 10
#define HCI_SCAN_INTERVAL 0x0010
#define HCI_SCAN_WINDOW 0x0010

#if defined(CONFIG_PLATFORM_BRANCH_SH603ZA_OC) || defined(CONFIG_PLATFORM_BRANCH_QSM603FCP_OC)
#define BLUEZ_MAIN_CONF_PATH "/etc/bluetooth/main.conf"
#define BLUEZ_MAIN_CONF_TMP "/etc/bluetooth/main.conf.qthtmp"

/* 判断一行配置值中是否已包含某插件名(按逗号/空白分隔,避免 midi 误匹配) */
static int ble_conf_line_has_plugin(const char *line, const char *plugin)
{
    size_t len = strlen(plugin);
    const char *p = line;

    while ((p = strstr(p, plugin)) != NULL)
    {
        if ((p == line || p[-1] == ',' || p[-1] == ' ' || p[-1] == '\t' || p[-1] == '=') &&
            (p[len] == '\0' || p[len] == ',' || p[len] == ' ' || p[len] == '\t' ||
             p[len] == '\r' || p[len] == '\n'))
        {
            return 1;
        }
        p += len;
    }
    return 0;
}

/**
 * @brief 幂等确保 BlueZ 配置禁用 deviceinfo/midi 插件
 * @return 1 表示文件被修改(需重启 bluetoothd 生效),0 表示无需改动
 * @note deviceinfo 注册 DIS 服务 0x180A,与 SDK 配网服务 UUID 冲突;
 *       midi 注册 BLE-MIDI 服务,同样会污染本地 GATT 表
 */
static int ble_bluez_disable_plugins(void)
{
    FILE *fp;
    FILE *out;
    char line[512];
    char *p;
    int in_general = 0;
    int found = 0;
    int need_patch = 0;

    fp = fopen(BLUEZ_MAIN_CONF_PATH, "r");
    if (NULL == fp)
    {
        return 0;
    }

    /* 第一遍:定位 [General] 段内的 DisablePlugins 行,判断是否已含两个插件 */
    while (fgets(line, sizeof(line), fp) != NULL)
    {
        p = line;
        while (*p == ' ' || *p == '\t')
        {
            p++;
        }
        if (*p == '[')
        {
            in_general = (0 == strncmp(p, "[General]", 9));
            continue;
        }
        if (in_general && 0 == strncmp(p, "DisablePlugins", 14))
        {
            found = 1;
            if (!ble_conf_line_has_plugin(p, "deviceinfo") || !ble_conf_line_has_plugin(p, "midi"))
            {
                need_patch = 1;
            }
            break;
        }
    }
    rewind(fp);

    if (found && !need_patch)
    {
        fclose(fp);
        return 0;
    }

    out = fopen(BLUEZ_MAIN_CONF_TMP, "w");
    if (NULL == out)
    {
        fclose(fp);
        return 0;
    }

    /* 第二遍:无该行则在 [General] 段首插入,有则补齐缺失插件 */
    in_general = 0;
    while (fgets(line, sizeof(line), fp) != NULL)
    {
        p = line;
        while (*p == ' ' || *p == '\t')
        {
            p++;
        }
        if (*p == '[')
        {
            in_general = (0 == strncmp(p, "[General]", 9));
            fputs(line, out);
            if (in_general && !found)
            {
                fputs("DisablePlugins=deviceinfo,midi\n", out);
            }
            continue;
        }
        if (in_general && 0 == strncmp(p, "DisablePlugins", 14))
        {
            char value[256] = {0};
            char *eq = strchr(p, '=');
            size_t vlen;

            if (NULL != eq)
            {
                eq++;
                while (*eq == ' ' || *eq == '\t')
                {
                    eq++;
                }
                vlen = strcspn(eq, "\r\n");
                if (vlen >= sizeof(value))
                {
                    vlen = sizeof(value) - 1;
                }
                memcpy(value, eq, vlen);
                while (vlen > 0 && (value[vlen - 1] == ' ' || value[vlen - 1] == '\t'))
                {
                    value[--vlen] = '\0';
                }
            }
            if (!ble_conf_line_has_plugin(value, "deviceinfo"))
            {
                strncat(value, (0 == value[0]) ? "deviceinfo" : ",deviceinfo",
                        sizeof(value) - strlen(value) - 1);
            }
            if (!ble_conf_line_has_plugin(value, "midi"))
            {
                strncat(value, (0 == value[0]) ? "midi" : ",midi",
                        sizeof(value) - strlen(value) - 1);
            }
            fprintf(out, "DisablePlugins=%s\n", value);
            continue;
        }
        fputs(line, out);
    }
    fclose(fp);
    fclose(out);

    if (rename(BLUEZ_MAIN_CONF_TMP, BLUEZ_MAIN_CONF_PATH) != 0)
    {
        unlink(BLUEZ_MAIN_CONF_TMP);
        return 0;
    }
    return 1;
}
#endif /* SH603ZA_OC || QSM603FCP_OC */

/**
 * @brief BLE事件处理函数
 * @param notice BLE通知事件类型
 * @param param 事件参数
 */
void ble_event_handler(Qhal_ble_notice_e notice, void *param)
{
    if (g_notice_func)
    {
        g_notice_func(notice, param);
    }
}

/**
 * @brief 初始化BLE设备
 * @return 成功返回0，失败返回-1
 */
static int ble_init_device(void)
{
    int dev_id, sock;
    struct hci_dev_info di;

    /* 程序上次退出时 rfkill 阻断了蓝牙（见 Qhal_ble_deinit），
     * 程序起来先解除阻断，再走各板型驱动补拉与上电流程 */
    system("rfkill unblock bluetooth >/dev/null 2>&1");

#if defined(CONFIG_PLATFORM_BRANCH_SH603ZA_OC) || defined(CONFIG_PLATFORM_BRANCH_QSM603FCP_OC)
    /* 禁用 BlueZ 内置 deviceinfo/midi 插件(占用 0x180A 等本地 GATT 服务),
     * 配置有改动时重启 bluetoothd 生效;随后由下方 busctl 重试重新上电 */
    if (ble_bluez_disable_plugins())
    {
        Qhal_log_output("[BLE] disabled bluez deviceinfo/midi plugins, restart bluetooth\n");
        system("systemctl restart bluetooth >/dev/null 2>&1");
        sleep(1);
    }
#endif

#ifdef CONFIG_PLATFORM_BRANCH_SRG093XW_OC
    /* combo 芯片（NXP moal 与 btnxpuart 同芯）：固件下载有所有权仲裁
     * （"not the winner"），加载顺序必须严格 mlan→moal→btnxpuart；
     * 且 moal 固件加载会 reset wifi+BT 整芯。系统开机自启已按正确
     * 顺序加载时不要动（返回 0）；仅当驱动缺失由本次补拉（返回 1，
     * 芯片被 reset）时才需要重载 btnxpuart 重建 HCI */
    {
        extern quint8_t wifi_ensure_drivers_loaded(void);
        if (wifi_ensure_drivers_loaded() && access("/sys/class/bluetooth/hci0", F_OK) == 0)
        {
            /* wifi 驱动本次刚被加载（芯片已被 reset）：卸载重载 btnxpuart
             * 重建 HCI（sysfs 残留的 hci0 不代表控制器可用） */
            system("rmmod btnxpuart >/dev/null 2>&1");
            usleep(500 * 1000);
        }
    }
#endif
    /* 板级驱动自拉起（幂等），hci0 缺失时按板型补齐：
     * SRG093XW（i.MX93）：蓝牙走 btnxpuart（UART HCI），出厂由 bt_combo.sh
     * 手动 modprobe，系统重启后可能未加载。 */
    if (access("/sys/class/bluetooth/hci0", F_OK) != 0)
    {
        int wait_ms;
#ifdef CONFIG_PLATFORM_BRANCH_SRG093XW_OC
        system("modprobe btnxpuart >/dev/null 2>&1");
#endif
        for (wait_ms = 0; wait_ms < 5000; wait_ms += 200)
        {
            if (access("/sys/class/bluetooth/hci0", F_OK) == 0)
            {
                break;
            }
            usleep(200 * 1000);
        }
    }

    // 打开HCI设备（bluetoothd 重启后 hci0 可能处于 powered off，hci_get_route
    // 只返回 UP 状态设备；此时经 BlueZ D-Bus 上电再重试）
    dev_id = hci_get_route(NULL);
    if (dev_id < 0)
    {
        /* hci0 冷启动竞态：btnxpuart 刚加载时 udev 才触发 bluetoothd 启动，
         * org.bluez 导出适配器对象之前 Powered 命令会失败（实测单次重试
         * 命中窗口概率约一半，BLE init 失败会令整个 devInit 中止）。
         * busctl 带 D-Bus 激活，bluetoothd 就绪后即可上电成功，循环重试 */
        int retry;
        for (retry = 0; retry < 8 && dev_id < 0; retry++)
        {
            system("busctl set-property org.bluez /org/bluez/hci0 "
                   "org.bluez.Adapter1 Powered b true >/dev/null 2>&1");
            sleep(1);
            dev_id = hci_get_route(NULL);
        }
    }
    if (dev_id < 0)
    {
        return -1;
    }

    sock = hci_open_dev(dev_id);
    if (sock < 0)
    {
        return -1;
    }

    // 获取设备信息
    if (hci_devinfo(dev_id, &di) < 0)
    {
        close(sock);
        return -1;
    }

    // 保存MAC地址
    memcpy(g_ble_mac, di.bdaddr.b, QHAL_BLE_MAC_LEN);

    return sock;
}
#endif

/**
 * @brief 初始化BLE堆栈
 * @return OPRT_OK成功，否则失败
 */
oprt_ret Qhal_ble_init(void)
{
#if 1 == CONFIG_PLATFORM_ENABLE_BLE
    // 初始化BLUEZ设备
    g_ble_fd = ble_init_device();
    if (g_ble_fd < 0)
    {
        return OPRT_COM_ERROR;
    }

    // 设置BLE状态
    g_ble_state = QHAL_BLE_ACTV_IDLE;

    // 发送BLE堆栈初始化成功事件
    ble_event_handler(QHAL_BLE_5_STACK_OK, NULL);

    return OPRT_OK;
#else
    // BLE功能已禁用
    return OPRT_NOT_SUPPORTED;
#endif
}

/**
 * @brief 反初始化BLE堆栈
 * @return OPRT_OK成功，否则失败
 */
oprt_ret Qhal_ble_deinit(void)
{
#if 1 == CONFIG_PLATFORM_ENABLE_BLE
    oprt_ret ret = Qhal_ble_serverDeinit();

    // 关闭HCI设备
    if (g_ble_fd >= 0)
    {
        close(g_ble_fd);
        g_ble_fd = -1;
    }

    /* 程序退出后蓝牙彻底关闭：BlueZ 下电 + rfkill 阻断；
     * 下次程序起来由 ble_init_device 解除阻断并重新上电 */
    system("busctl set-property org.bluez /org/bluez/hci0 "
           "org.bluez.Adapter1 Powered b false >/dev/null 2>&1");
    system("rfkill block bluetooth >/dev/null 2>&1");

    // 设置BLE状态
    g_ble_state = QHAL_BLE_ACTV_IDLE;

    return ret;
#else
    // BLE功能已禁用
    return OPRT_OK;
#endif
}

/**
 * @brief 获取空闲活动句柄索引
 * @return 空闲活动句柄索引
 */
quint8_t Qhal_ble_getIdleActvIdxHandle(void)
{
    return 0; // 简单实现，返回固定值
}

/**
 * @brief 获取BLE活动状态
 * @param actv_idx 活动索引
 * @return BLE活动状态
 */
Qhal_ble_actvState_e Qhal_ble_actvStateGet(quint8_t actv_idx)
{
    UNUSED(actv_idx);
    return g_ble_state;
}

/**
 * @brief 设置BLE事件通知回调
 * @param func 事件通知回调函数
 * @return OPRT_OK成功，否则失败
 */
oprt_ret Qhal_ble_setNoticeCb(Qhal_ble_noticeCb_f func)
{
    g_notice_func = func;
    return OPRT_OK;
}

/**
 * @brief 获取GATT MTU大小
 * @param conn_idx 连接索引
 * @return GATT MTU大小（0=未连接；连接后为 ATT 默认 23 或 BlueZ 协商值）
 * @note 实际值由 qhal_ble_server.c 的 HCI monitor 嗅探线程维护
 *       （ATT Exchange MTU 协商结果，取 min(client, server)）
 */
extern quint16_t Qhal_ble_attMtuGet(void);
quint16_t Qhal_ble_gattMtuGet(quint8_t conn_idx)
{
    UNUSED(conn_idx);
    return Qhal_ble_attMtuGet();
}

oprt_ret Qhal_ble_setMac(quint8_t mac[QHAL_BLE_MAC_LEN])
{
    if (!mac)
    {
        return OPRT_INVALID_PARM;
    }

    memcpy(g_ble_mac, mac, QHAL_BLE_MAC_LEN);
    return OPRT_OK;
}

oprt_ret Qhal_ble_getMac(quint8_t mac[QHAL_BLE_MAC_LEN])
{
    if (!mac)
    {
        return OPRT_INVALID_PARM;
    }

    memcpy(mac, g_ble_mac, QHAL_BLE_MAC_LEN);
    return OPRT_OK;
}
