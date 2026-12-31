#include "qhal_ble_client.h"
#include "qhal_ble_server.h"
#include "qhal_errorCode.h"
#include "qhal_memory.h"
#include "qhal_log.h"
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
#include <bluetooth/l2cap.h>
#include <bluetooth/sdp.h>
#include <bluetooth/sdp_lib.h>
#include <glib.h>
#include <gio/gio.h>
#endif

// Global variables
static quint8_t g_scan_active = 0;

#if 1 == CONFIG_PLATFORM_ENABLE_BLE
// 全局变量（仅在BLE启用时编译）
static GDBusConnection *g_dbus_conn = NULL;
static GDBusProxy *g_adapter_proxy = NULL;
static GMainLoop *g_main_loop = NULL;
static guint g_signal_handler_id = 0;
static GMutex g_ble_mutex;

 

// 连接管理结构体
typedef struct {
    int sock;               // L2CAP socket
    bdaddr_t remote_addr;   // 远程设备地址
    uint8_t connected;      // 连接状态
    uint16_t mtu;           // MTU大小
} ble_conn_t;

static ble_conn_t g_ble_conns[10] = {0}; // 支持最多10个连接
typedef struct {
    quint16_t handle;
    char path[128];
} ble_char_map_t;
static ble_char_map_t g_char_map[64];
static quint16_t g_char_map_count = 0;

// D-Bus相关常量
#define BLUEZ_SERVICE_NAME "org.bluez"
#define BLUEZ_ADAPTER_INTERFACE "org.bluez.Adapter1"
#define BLUEZ_DEVICE_INTERFACE "org.bluez.Device1"
#define BLUEZ_GATT_SERVICE_INTERFACE "org.bluez.GattService1"
#define BLUEZ_GATT_CHARACTERISTIC_INTERFACE "org.bluez.GattCharacteristic1"

// 外部声明
extern void ble_event_handler(Qhal_ble_notice_e notice, void *param);
#if 1 == CONFIG_PLATFORM_ENABLE_BLE
static void ble_gatt_characteristic_notify(GDBusProxy *proxy, GVariant *changed_properties);
#endif
static gpointer main_loop_runner(gpointer data)
{
    g_main_loop_run((GMainLoop*)data);
    return NULL;
}
static void start_notify_for_char_path(const char *char_path)
{
#if 1 == CONFIG_PLATFORM_ENABLE_BLE
    GError *error = NULL;
    GDBusProxy *char_proxy = g_dbus_proxy_new_sync(g_dbus_conn,
                                                   G_DBUS_PROXY_FLAGS_NONE,
                                                   NULL,
                                                   BLUEZ_SERVICE_NAME,
                                                   char_path,
                                                   BLUEZ_GATT_CHARACTERISTIC_INTERFACE,
                                                   NULL,
                                                   &error);
    if (!char_proxy) {
        if (error) { g_error_free(error); }
        return;
    }
    g_signal_connect(char_proxy, "g-properties-changed",
                    G_CALLBACK(ble_gatt_characteristic_notify), NULL);
    GError *nerr = NULL;
    GVariant *nres = g_dbus_proxy_call_sync(char_proxy,
                                            "StartNotify",
                                            NULL,
                                            G_DBUS_CALL_FLAGS_NONE,
                                            -1,
                                            NULL,
                                            &nerr);
    if (!nres && nerr) {
        g_error_free(nerr);
    } else if (nres) {
        g_variant_unref(nres);
    }
    // Keep proxy referenced by GLib internally; no global store for simplicity
    g_object_unref(char_proxy);
#endif
}

/**
 * @brief 字符串替换函数
 * @param str 原始字符串
 * @param old 要替换的子串
 * @param new 替换后的子串
 * @return 替换后的字符串（需要手动释放内存）
 */
static char *str_replace(const char *str, const char *old, const char *new)
{
    if (!str || !old || !new) {
        return NULL;
    }
    
    size_t old_len = strlen(old);
    size_t new_len = strlen(new);
    size_t str_len = strlen(str);
    
    if (old_len == 0) {
        // C89-compatible: replace strdup with malloc + memcpy
        {
            char *dup_str = (char *)malloc(str_len + 1);
            if (!dup_str) {
                return NULL;
            }
            memcpy(dup_str, str, str_len + 1);
            return dup_str;
        }
    }
    
    // 计算替换后的字符串长度
    size_t count = 0;
    const char *p = str;
    while ((p = strstr(p, old)) != NULL) {
        count++;
        p += old_len;
    }
    
    size_t new_str_len = str_len + count * (new_len - old_len) + 1;
    char *new_str = (char *)malloc(new_str_len);
    if (!new_str) {
        return NULL;
    }
    
    // 执行替换
    char *q = new_str;
    p = str;
    while (*p) {
        if (strncmp(p, old, old_len) == 0) {
            strcpy(q, new);
            q += new_len;
            p += old_len;
        } else {
            *q++ = *p++;
        }
    }
    
    *q = '\0';
    
    return new_str;
}

/**
 * @brief D-Bus连接初始化
 * @return OPRT_OK成功，否则失败
 */
static oprt_ret ble_dbus_init(void)
{
    GError *error = NULL;
    
    // 连接到D-Bus系统总线
    g_dbus_conn = g_bus_get_sync(G_BUS_TYPE_SYSTEM, NULL, &error);
    if (!g_dbus_conn) {
        Qhal_log_output("Failed to connect to D-Bus: %s\n", error->message);
        g_error_free(error);
        return OPRT_COM_ERROR;
    }
    
    g_main_loop = g_main_loop_new(NULL, FALSE);
    if (!g_main_loop) {
        g_object_unref(g_dbus_conn);
        g_dbus_conn = NULL;
        return OPRT_COM_ERROR;
    }
    g_mutex_init(&g_ble_mutex);
    
    return OPRT_OK;
}

/**
 * @brief 获取蓝牙适配器
 * @return OPRT_OK成功，否则失败
 */
static oprt_ret ble_get_adapter(void)
{
    GError *error = NULL;
    
    // 获取默认适配器
    g_adapter_proxy = g_dbus_proxy_new_sync(g_dbus_conn,
                                           G_DBUS_PROXY_FLAGS_NONE,
                                           NULL,
                                           BLUEZ_SERVICE_NAME,
                                           "/org/bluez/hci0",
                                           BLUEZ_ADAPTER_INTERFACE,
                                           NULL,
                                           &error);
    
    if (!g_adapter_proxy) {
        Qhal_log_output("Failed to get adapter proxy: %s\n", error->message);
        g_error_free(error);
        return OPRT_COM_ERROR;
    }
    
    return OPRT_OK;
}

/**
 * @brief 设备属性变化回调
 * @param proxy D-Bus代理
 * @param changed_properties 变化的属性
 */
#if 1 == CONFIG_PLATFORM_ENABLE_BLE
static void ble_device_properties_changed(GDBusProxy *proxy,
                                         GVariant *changed_properties)
{
    GVariantIter *iter;
    const char *key;
    GVariant *value;
    // Declarations moved to block top for C89 compliance
    GVariant *addr_var;
    const char *addr_str;
    GVariant *name_var;
    const char *name_str;
    gint16 rssi;
    bdaddr_t bdaddr;
    Qhal_ble_recvAdv_t adv_data;
    quint8_t adv_data_buf[31];
    quint8_t len;
    
    // 解析变化的属性
    g_variant_get(changed_properties, "a{sv}", &iter);
    while (g_variant_iter_next(iter, "{&sv}", &key, &value)) {
        if (g_strcmp0(key, "RSSI") == 0) {
            // no-op
            
            // Get device address
            addr_var = g_dbus_proxy_get_cached_property(proxy, "Address");
            addr_str = g_variant_get_string(addr_var, NULL);
            
            // Get device name
            name_var = g_dbus_proxy_get_cached_property(proxy, "Name");
            name_str = name_var ? g_variant_get_string(name_var, NULL) : "Unknown";
            
            // Get RSSI value
            rssi = g_variant_get_int16(value);
            
            // Convert address format
            str2ba(addr_str, &bdaddr);
            
            // Build scan result
            memset(&adv_data, 0, sizeof(Qhal_ble_recvAdv_t));
            adv_data.actv_idx = 0;
            adv_data.evt_type = 0;
            adv_data.adv_addr_type = 0;
            memcpy(adv_data.adv_addr, bdaddr.b, 6);
            adv_data.rssi = (quint8_t)rssi;
            
            // Build advertising data (simplified)
            memset(adv_data_buf, 0, sizeof(adv_data_buf));
            len = (quint8_t)(strlen(name_str) + 2);
            adv_data_buf[0] = len;
            adv_data_buf[1] = 0x09; // Complete Local Name
            memcpy(&adv_data_buf[2], name_str, strlen(name_str));
            
            adv_data.data = adv_data_buf;
            adv_data.data_len = len;
            
            ble_event_handler(QHAL_BLE_5_REPORT_ADV, &adv_data);
            
            g_variant_unref(addr_var);
            if (name_var) {
                g_variant_unref(name_var);
            }
        }
        
        g_variant_unref(value);
    }
    
    g_variant_iter_free(iter);
}
#endif

/**
 * @brief 设备添加信号处理
 * @param conn D-Bus连接
 * @param interface_name 接口名称
 * @param signal_name 信号名称
 * @param parameters 信号参数
 */
static void ble_interface_added(GDBusConnection *conn,
                               const char *sender_name,
                               const char *object_path,
                               const char *interface_name,
                               const char *signal_name,
                               GVariant *parameters,
                               gpointer user_data)
{
    GError *error = NULL;
    GDBusProxy *device_proxy;
    // Declarations moved to block top for C89 compliance
    GVariantIter *interfaces_iter;
    gboolean is_device = FALSE;
    GVariantIter *properties_iter;
    const char *interface;
    GVariant *properties;
    
    // 检查是否是设备添加信号
    (void)sender_name; (void)user_data;
    if (g_strcmp0(interface_name, "org.freedesktop.DBus.ObjectManager") != 0 ||
        g_strcmp0(signal_name, "InterfacesAdded") != 0) {
        return;
    }
    
    // 解析参数
    g_variant_get(parameters, "(oa{sa{sv}})", &object_path, &interfaces_iter);
    
    // 检查是否是设备接口
    while (g_variant_iter_next(interfaces_iter, "{&sa{sv}}", &interface, &properties)) {
        if (g_strcmp0(interface, BLUEZ_DEVICE_INTERFACE) == 0) {
            is_device = TRUE;
            break;
        }
        g_variant_unref(properties);
    }
    
    if (!is_device) {
        g_variant_iter_free(interfaces_iter);
        return;
    }
    
    // 创建设备代理
    device_proxy = g_dbus_proxy_new_sync(conn,
                                        G_DBUS_PROXY_FLAGS_NONE,
                                        NULL,
                                        BLUEZ_SERVICE_NAME,
                                        object_path,
                                        BLUEZ_DEVICE_INTERFACE,
                                        NULL,
                                        &error);
    
    if (!device_proxy) {
        Qhal_log_output("Failed to create device proxy: %s\n", error->message);
        g_error_free(error);
        g_variant_iter_free(interfaces_iter);
        return;
    }
    
    // 连接设备属性变化信号
    g_signal_connect(device_proxy, "g-properties-changed",
                    G_CALLBACK(ble_device_properties_changed),
                    NULL);
    
    // 释放资源
    g_object_unref(device_proxy);
    g_variant_iter_free(interfaces_iter);
}

/**
 * @brief 连接状态变化回调
 * @param proxy D-Bus代理
 * @param changed_properties 变化的属性
 */
static void ble_connection_state_changed(GDBusProxy *proxy,
                                         GVariant *changed_properties)
{
    GVariantIter *iter;
    const char *key;
    GVariant *value;
    // Declarations moved to block top for C89 compliance
    gboolean connected;
    GVariant *addr_var;
    const char *addr_str;
    bdaddr_t bdaddr;
    quint32_t i;
    Qhal_ble_connInd_t conn_ind;
    Qhal_ble_disconInd_t discon_ind;
    
    // 解析变化的属性
    g_variant_get(changed_properties, "a{sv}", &iter);
    while (g_variant_iter_next(iter, "{&sv}", &key, &value)) {
        if (g_strcmp0(key, "Connected") == 0) {
            connected = g_variant_get_boolean(value);
            
            // Get device address
            addr_var = g_dbus_proxy_get_cached_property(proxy, "Address");
            addr_str = g_variant_get_string(addr_var, NULL);
            
            // Find connection index
            str2ba(addr_str, &bdaddr);
            i = 0;
            for (i = 0; i < sizeof(g_ble_conns) / sizeof(g_ble_conns[0]); i++) {
                if (bacmp(&g_ble_conns[i].remote_addr, &bdaddr) == 0) {
                    g_ble_conns[i].connected = connected ? 1 : 0;
                    
                    // Send connection event notice
                    memset(&conn_ind, 0, sizeof(Qhal_ble_connInd_t));
                    conn_ind.conn_idx = i;
                    conn_ind.peer_addr_type = 0;
                    memcpy(conn_ind.peer_addr, bdaddr.b, 6);
                    
                    if (connected) {
                        // Connection established
                        ble_event_handler(QHAL_BLE_5_CONNECT_EVENT, &conn_ind);
                    } else {
                        // Connection disconnected
                        memset(&discon_ind, 0, sizeof(Qhal_ble_disconInd_t));
                        discon_ind.conn_idx = i;
                        discon_ind.reason = 0;
                        ble_event_handler(QHAL_BLE_5_INIT_DISCONNECT_EVENT, &discon_ind);
                    }
                    
                    break;
                }
            }
            
            g_variant_unref(addr_var);
        }
        
        g_variant_unref(value);
    }
    
    g_variant_iter_free(iter);
}


#endif

/**
 * @brief 启动BLE扫描
 * @param actv_idx 活动索引
 * @param scan_param 扫描参数
 * @return OPRT_OK成功，否则失败
 */
oprt_ret Qhal_ble_scanStart(quint8_t actv_idx, Qhal_ble_scanParam_t *scan_param)
{
    // Avoid unused parameter warnings in C89
    (void)actv_idx;
    (void)scan_param;
    
#if 1 == CONFIG_PLATFORM_ENABLE_BLE
    GError *error = NULL;
    GVariant *result = NULL;
    if (g_scan_active) {
        return OPRT_BLE_BUSY;
    }
    
    // 初始化D-Bus连接
    if (!g_dbus_conn) {
        if (ble_dbus_init() != OPRT_OK) {
            return OPRT_COM_ERROR;
        }
    }
    
    // 获取适配器
    if (!g_adapter_proxy) {
        if (ble_get_adapter() != OPRT_OK) {
            return OPRT_COM_ERROR;
        }
    }
    
    // 清除现有设备
    result = g_dbus_proxy_call_sync(g_adapter_proxy,
                                   "RemoveAllDevices",
                                   NULL,
                                   G_DBUS_CALL_FLAGS_NONE,
                                   -1,
                                   NULL,
                                   &error);
    
    if (!result) {
        Qhal_log_output("Failed to remove all devices: %s\n", error->message);
        g_error_free(error);
        // 继续执行，不返回错误
    } else {
        g_variant_unref(result);
    }
    
    // 设置扫描参数
    g_dbus_proxy_set_cached_property(g_adapter_proxy, "Discoverable", g_variant_new_boolean(FALSE));
    g_dbus_proxy_set_cached_property(g_adapter_proxy, "Pairable", g_variant_new_boolean(FALSE));
    
    // 连接设备添加信号
    g_signal_handler_id = g_dbus_connection_signal_subscribe(g_dbus_conn,
                                                           BLUEZ_SERVICE_NAME,
                                                           "org.freedesktop.DBus.ObjectManager",
                                                           "InterfacesAdded",
                                                           "/",
                                                           NULL,
                                                           G_DBUS_SIGNAL_FLAGS_NONE,
                                                           ble_interface_added,
                                                           NULL,
                                                           NULL);
    
    // 启动扫描
    result = g_dbus_proxy_call_sync(g_adapter_proxy,
                                   "StartDiscovery",
                                   NULL,
                                   G_DBUS_CALL_FLAGS_NONE,
                                   -1,
                                   NULL,
                                   &error);
    
    if (!result) {
        Qhal_log_output("Failed to start discovery: %s\n", error->message);
        g_error_free(error);
        g_dbus_connection_signal_unsubscribe(g_dbus_conn, g_signal_handler_id);
        return OPRT_COM_ERROR;
    }
    
    g_variant_unref(result);
    g_scan_active = 1;
    
    // 启动主循环（非阻塞方式）
    g_thread_new("ble-scan-thread", main_loop_runner, g_main_loop);
    
    return OPRT_OK;
#else
    // BLE功能已禁用
    return OPRT_NOT_SUPPORTED;
#endif
}

/**
 * @brief 停止BLE扫描
 * @param actv_idx 活动索引
 * @return OPRT_OK成功，否则失败
 */
oprt_ret Qhal_ble_scanStop(quint8_t actv_idx)
{
    UNUSED(actv_idx);
    
#if 1 != CONFIG_PLATFORM_ENABLE_BLE
    return OPRT_NOT_SUPPORTED;
#else
    
    if (!g_scan_active) {
        return OPRT_OK;
    }
    
    GError *error = NULL;
    GVariant *result = NULL;
    
    // 停止扫描
    result = g_dbus_proxy_call_sync(g_adapter_proxy,
                                   "StopDiscovery",
                                   NULL,
                                   G_DBUS_CALL_FLAGS_NONE,
                                   -1,
                                   NULL,
                                   &error);
    
    if (!result) {
        Qhal_log_output("Failed to stop discovery: %s\n", error->message);
        g_error_free(error);
        // 继续执行，不返回错误
    } else {
        g_variant_unref(result);
    }
    
    // 断开信号连接
    g_dbus_connection_signal_unsubscribe(g_dbus_conn, g_signal_handler_id);
    
    // 停止主循环
    if (g_main_loop) {
        g_main_loop_quit(g_main_loop);
        g_thread_yield();
    }
    
    g_scan_active = 0;
    
    return OPRT_OK;
#endif
}

/**
 * @brief 创建BLE连接
 * @param actv_idx 活动索引
 * @param con_interval 连接间隔
 * @param con_latency 连接延迟
 * @param sup_to 超时时间
 * @return OPRT_OK成功，否则失败
 */
oprt_ret Qhal_ble_createConn(quint8_t actv_idx, quint16_t con_interval, quint16_t con_latency, quint16_t sup_to)
{
    UNUSED(actv_idx);
    UNUSED(con_interval);
    UNUSED(con_latency);
    UNUSED(sup_to);
    /** Only parameter preparation here; real connection occurs in startConn */
#if 1 != CONFIG_PLATFORM_ENABLE_BLE
    return OPRT_NOT_SUPPORTED;
#else
    return OPRT_OK;
#endif
}

/**
 * @brief 设置连接设备地址
 * @param actv_idx 活动索引
 * @param bdaddr 设备地址
 * @param addr_type 地址类型
 * @return OPRT_OK成功，否则失败
 */
oprt_ret Qhal_ble_setConnectDevAddr(quint8_t actv_idx, quint8_t *bdaddr, quint8_t addr_type)
{
    UNUSED(addr_type);
#if 1 != CONFIG_PLATFORM_ENABLE_BLE
    UNUSED(actv_idx);
    UNUSED(bdaddr);
    return OPRT_NOT_SUPPORTED;
#else
    if (actv_idx >= sizeof(g_ble_conns) / sizeof(g_ble_conns[0])) {
        return OPRT_INVALID_PARM;
    }
    /** Convert to bdaddr_t format */
    bacpy(&g_ble_conns[actv_idx].remote_addr, (bdaddr_t *)bdaddr);
    return OPRT_OK;
#endif
}

/**
 * @brief 连接状态变化回调
 * @param proxy D-Bus代理
 * @param changed_properties 变化的属性
 */

/**
 * @brief 启动BLE连接
 * @param actv_idx 活动索引
 * @return OPRT_OK成功，否则失败
 */
oprt_ret Qhal_ble_startConn(quint8_t actv_idx)
{
#if 1 != CONFIG_PLATFORM_ENABLE_BLE
    UNUSED(actv_idx);
    return OPRT_NOT_SUPPORTED;
#else
    if (actv_idx >= sizeof(g_ble_conns) / sizeof(g_ble_conns[0])) {
        return OPRT_INVALID_PARM;
    }
    ble_conn_t *conn = &g_ble_conns[actv_idx];
    if (conn->connected) {
        return OPRT_BLE_BUSY;
    }
    GError *error = NULL;
    GVariant *result = NULL;
    if (!g_dbus_conn) {
        if (ble_dbus_init() != OPRT_OK) {
            return OPRT_COM_ERROR;
        }
    }
    /** Convert address to string */
    char addr_str[18];
    ba2str(&conn->remote_addr, addr_str);
    /** Replace ':' with '_' */
    char *fixed_addr = str_replace(addr_str, ":", "_");
    if (!fixed_addr) {
        return OPRT_COM_ERROR;
    }
    /** Build device object path */
    char device_path[128];
    snprintf(device_path, sizeof(device_path), "/org/bluez/hci0/dev_%s", fixed_addr);
    free(fixed_addr);
    /** Create device proxy */
    GDBusProxy *device_proxy = g_dbus_proxy_new_sync(g_dbus_conn,
                                                   G_DBUS_PROXY_FLAGS_NONE,
                                                   NULL,
                                                   BLUEZ_SERVICE_NAME,
                                                   device_path,
                                                   BLUEZ_DEVICE_INTERFACE,
                                                   NULL,
                                                   &error);
    if (!device_proxy) {
        Qhal_log_output("Failed to create device proxy: %s\n", error->message);
        g_error_free(error);
        return OPRT_COM_ERROR;
    }
    /** Subscribe connection state changes */
    g_signal_connect(device_proxy, "g-properties-changed",
                    G_CALLBACK(ble_connection_state_changed),
                    NULL);
    /** Connect */
    result = g_dbus_proxy_call_sync(device_proxy,
                                   "Connect",
                                   NULL,
                                   G_DBUS_CALL_FLAGS_NONE,
                                   -1,
                                   NULL,
                                   &error);
    if (!result) {
        Qhal_log_output("Failed to connect to device: %s\n", error->message);
        g_error_free(error);
        g_object_unref(device_proxy);
        return OPRT_COM_ERROR;
    }
    g_variant_unref(result);
    /** Try to pair */
    {
        GVariant *pair_res = g_dbus_proxy_call_sync(device_proxy,
                                   "Pair",
                                   NULL,
                                   G_DBUS_CALL_FLAGS_NONE,
                                   -1,
                                   NULL,
                                   &error);
        if (!pair_res && error) {
            Qhal_log_output("Failed to pair device: %s\n", error->message);
            g_error_free(error);
            error = NULL;
        } else if (pair_res) {
            g_variant_unref(pair_res);
        }
    }
    /** Set Trusted=true */
    {
        GError *prop_err = NULL;
        GVariant *prop_res = g_dbus_connection_call_sync(g_dbus_conn,
                                                         BLUEZ_SERVICE_NAME,
                                                         device_path,
                                                         "org.freedesktop.DBus.Properties",
                                                         "Set",
                                                         g_variant_new("(ssv)", BLUEZ_DEVICE_INTERFACE, "Trusted", g_variant_new("b", TRUE)),
                                                         NULL,
                                                         G_DBUS_CALL_FLAGS_NONE,
                                                         -1,
                                                         NULL,
                                                         &prop_err);
        if (!prop_res && prop_err) {
            Qhal_log_output("Failed to set Trusted: %s\n", prop_err->message);
            g_error_free(prop_err);
        } else if (prop_res) {
            g_variant_unref(prop_res);
        }
    }
    g_object_unref(device_proxy);
    conn->connected = 1;
    conn->mtu = 23;
    if (g_main_loop) {
        g_thread_new("ble-conn-thread", main_loop_runner, g_main_loop);
    }
    return OPRT_OK;
#endif
}

/**
 * @brief 停止BLE连接
 * @param actv_idx 活动索引
 * @return OPRT_OK成功，否则失败
 */
oprt_ret Qhal_ble_stopConn(quint8_t actv_idx)
{
#if 1 != CONFIG_PLATFORM_ENABLE_BLE
    UNUSED(actv_idx);
    return OPRT_NOT_SUPPORTED;
#else
    if (actv_idx >= sizeof(g_ble_conns) / sizeof(g_ble_conns[0])) {
        return OPRT_INVALID_PARM;
    }
    ble_conn_t *conn = &g_ble_conns[actv_idx];
    if (!conn->connected) {
        return OPRT_OK;
    }
    GError *error = NULL;
    GVariant *result = NULL;
    char addr_str[18];
    ba2str(&conn->remote_addr, addr_str);
    char *fixed_addr = str_replace(addr_str, ":", "_");
    if (!fixed_addr) {
        return OPRT_COM_ERROR;
    }
    char device_path[128];
    snprintf(device_path, sizeof(device_path), "/org/bluez/hci0/dev_%s", fixed_addr);
    free(fixed_addr);
    GDBusProxy *device_proxy = g_dbus_proxy_new_sync(g_dbus_conn,
                                                   G_DBUS_PROXY_FLAGS_NONE,
                                                   NULL,
                                                   BLUEZ_SERVICE_NAME,
                                                   device_path,
                                                   BLUEZ_DEVICE_INTERFACE,
                                                   NULL,
                                                   &error);
    if (!device_proxy) {
        Qhal_log_output("Failed to create device proxy: %s\n", error->message);
        g_error_free(error);
        return OPRT_COM_ERROR;
    }
    result = g_dbus_proxy_call_sync(device_proxy,
                                   "Disconnect",
                                   NULL,
                                   G_DBUS_CALL_FLAGS_NONE,
                                   -1,
                                   NULL,
                                   &error);
    if (!result) {
        Qhal_log_output("Failed to disconnect from device: %s\n", error->message);
        g_error_free(error);
        g_object_unref(device_proxy);
        return OPRT_COM_ERROR;
    }
    g_variant_unref(result);
    g_object_unref(device_proxy);
    conn->connected = 0;
    return OPRT_OK;
#endif
}

/**
 * @brief 设置GATT MTU大小
 * @param conn_idx 连接索引
 * @param mtu_size MTU大小
 * @return OPRT_OK成功，否则失败
 */
oprt_ret Qhal_ble_gattMtuSet(quint8_t conn_idx, quint16_t mtu_size)
{
#if 1 != CONFIG_PLATFORM_ENABLE_BLE
    UNUSED(conn_idx);
    UNUSED(mtu_size);
    return OPRT_NOT_SUPPORTED;
#else
    if (conn_idx >= sizeof(g_ble_conns) / sizeof(g_ble_conns[0])) {
        return OPRT_INVALID_PARM;
    }
    ble_conn_t *conn = &g_ble_conns[conn_idx];
    if (!conn->connected) {
        return OPRT_COM_ERROR;
    }
    if (mtu_size < 23 || mtu_size > 517) {
        return OPRT_INVALID_PARM;
    }
    conn->mtu = mtu_size;
    Qhal_ble_mtuChange_t mtu_change;
    memset(&mtu_change, 0, sizeof(Qhal_ble_mtuChange_t));
    mtu_change.conn_idx = conn_idx;
    mtu_change.mtu_size = mtu_size;
    ble_event_handler(QHAL_BLE_5_MTU_CHANGE, &mtu_change);
    return OPRT_OK;
#endif
}

/**
 * @brief 断开GATT客户端连接
 * @param conn_idx 连接索引
 * @param reason 断开原因
 * @return OPRT_OK成功，否则失败
 */
oprt_ret Qhal_ble_gattcDisconnect(quint8_t conn_idx, quint8_t reason)
{
#if 1 != CONFIG_PLATFORM_ENABLE_BLE
    UNUSED(conn_idx);
    UNUSED(reason);
    return OPRT_NOT_SUPPORTED;
#else
    UNUSED(reason);
    if (conn_idx >= sizeof(g_ble_conns) / sizeof(g_ble_conns[0])) {
        return OPRT_INVALID_PARM;
    }
    ble_conn_t *conn = &g_ble_conns[conn_idx];
    if (!conn->connected) {
        return OPRT_OK;
    }
    GError *error = NULL;
    GVariant *result = NULL;
    char addr_str[18];
    ba2str(&conn->remote_addr, addr_str);
    char device_path[128];
    snprintf(device_path, sizeof(device_path), "/org/bluez/hci0/dev_%s", 
             str_replace(addr_str, ":", "_"));
    GDBusProxy *device_proxy = g_dbus_proxy_new_sync(g_dbus_conn,
                                                   G_DBUS_PROXY_FLAGS_NONE,
                                                   NULL,
                                                   BLUEZ_SERVICE_NAME,
                                                   device_path,
                                                   BLUEZ_DEVICE_INTERFACE,
                                                   NULL,
                                                   &error);
    if (!device_proxy) {
        Qhal_log_output("Failed to create device proxy: %s\n", error->message);
        g_error_free(error);
        return OPRT_COM_ERROR;
    }
    result = g_dbus_proxy_call_sync(device_proxy,
                                   "Disconnect",
                                   NULL,
                                   G_DBUS_CALL_FLAGS_NONE,
                                   -1,
                                   NULL,
                                   &error);
    if (!result) {
        Qhal_log_output("Failed to disconnect GATT client: %s\n", error->message);
        g_error_free(error);
        g_object_unref(device_proxy);
        return OPRT_COM_ERROR;
    }
    g_variant_unref(result);
    g_object_unref(device_proxy);
    conn->connected = 0;
    return OPRT_OK;
#endif
}

/**
 * @brief 发现GATT服务
 * @param conn_idx 连接索引
 * @return OPRT_OK成功，否则失败
 */
static oprt_ret ble_gatt_discover_services(quint8_t conn_idx)
{
#if 1 != CONFIG_PLATFORM_ENABLE_BLE
    UNUSED(conn_idx);
    return OPRT_NOT_SUPPORTED;
#else
    if (conn_idx >= sizeof(g_ble_conns) / sizeof(g_ble_conns[0])) {
        return OPRT_INVALID_PARM;
    }
    ble_conn_t *conn = &g_ble_conns[conn_idx];
    if (!conn->connected) {
        return OPRT_COM_ERROR;
    }
    GError *error = NULL;
    GVariant *result = NULL;
    GVariantIter *iter = NULL;
    char addr_str[18];
    ba2str(&conn->remote_addr, addr_str);
    char *fixed_addr = str_replace(addr_str, ":", "_");
    if (!fixed_addr) {
        return OPRT_COM_ERROR;
    }
    char device_path[128];
    snprintf(device_path, sizeof(device_path), "/org/bluez/hci0/dev_%s", fixed_addr);
    free(fixed_addr);
    GDBusProxy *device_proxy = g_dbus_proxy_new_sync(g_dbus_conn,
                                                   G_DBUS_PROXY_FLAGS_NONE,
                                                   NULL,
                                                   BLUEZ_SERVICE_NAME,
                                                   device_path,
                                                   "org.freedesktop.DBus.ObjectManager",
                                                   NULL,
                                                   &error);
    if (!device_proxy) {
        Qhal_log_output("Failed to create device proxy: %s\n", error->message);
        g_error_free(error);
        return OPRT_COM_ERROR;
    }
    result = g_dbus_proxy_call_sync(device_proxy,
                                   "GetManagedObjects",
                                   NULL,
                                   G_DBUS_CALL_FLAGS_NONE,
                                   -1,
                                   NULL,
                                   &error);
    if (!result) {
        Qhal_log_output("Failed to get managed objects: %s\n", error->message);
        g_error_free(error);
        g_object_unref(device_proxy);
        return OPRT_COM_ERROR;
    }
    GVariantIter *objects_iter;
    const char *object_path;
    GVariant *interfaces;
    g_variant_get(result, "(a{sa{sa{sv}}})", &objects_iter);
    while (g_variant_iter_next(objects_iter, "{&sa{sa{sv}}}", &object_path, &interfaces)) {
        GVariant *service_props = g_variant_lookup_value(interfaces, BLUEZ_GATT_SERVICE_INTERFACE, NULL);
        if (service_props) {
            GVariant *uuid_var = g_variant_lookup_value(service_props, "UUID", NULL);
            if (uuid_var) {
                const char *uuid_str = g_variant_get_string(uuid_var, NULL);
                Qhal_log_output("Found GATT service: %s at %s\n", uuid_str, object_path);
                g_variant_unref(uuid_var);
            }
            GVariantIter *ifaces_iter;
            const char *iface_name;
            GVariant *iface_props;
            g_variant_get(interfaces, "a{sa{sv}}", &ifaces_iter);
            while (g_variant_iter_next(ifaces_iter, "{&sa{sv}}", &iface_name, &iface_props)) {
                if (g_strcmp0(iface_name, BLUEZ_GATT_CHARACTERISTIC_INTERFACE) == 0) {
                    GVariant *handle_var = g_variant_lookup_value(iface_props, "Handle", NULL);
                    if (handle_var) {
                        uint16_t char_handle = g_variant_get_uint16(handle_var);
                        g_mutex_lock(&g_ble_mutex);
                        if (g_char_map_count < (quint16_t)(sizeof(g_char_map)/sizeof(g_char_map[0]))) {
                            g_char_map[g_char_map_count].handle = (quint16_t)char_handle;
                            strncpy(g_char_map[g_char_map_count].path, object_path, sizeof(g_char_map[g_char_map_count].path)-1);
                            g_char_map[g_char_map_count].path[sizeof(g_char_map[g_char_map_count].path)-1] = '\0';
                            start_notify_for_char_path(object_path);
                            g_char_map_count++;
                        }
                        g_mutex_unlock(&g_ble_mutex);
                        g_variant_unref(handle_var);
                    }
                }
                g_variant_unref(iface_props);
            }
            g_variant_iter_free(ifaces_iter);
            g_variant_unref(service_props);
        }
        g_variant_unref(interfaces);
    }
    g_variant_iter_free(objects_iter);
    g_variant_unref(result);
    g_object_unref(device_proxy);
    return OPRT_OK;
#endif
}

/**
 * @brief GATT特征通知回调
 * @param proxy D-Bus代理
 * @param changed_properties 变化的属性
 */
#if 1 == CONFIG_PLATFORM_ENABLE_BLE
static void ble_gatt_characteristic_notify(GDBusProxy *proxy,
                                          GVariant *changed_properties)
{
    GVariantIter *iter;
    const char *key;
    GVariant *value;
    size_t i;
    g_variant_get(changed_properties, "a{sv}", &iter);
    while (g_variant_iter_next(iter, "{&sv}", &key, &value)) {
        if (g_strcmp0(key, "Value") == 0) {
            GVariantIter *value_iter;
            g_variant_get(value, "ay", &value_iter);
            uint8_t data[512];
            size_t data_len = 0;
            guchar byte;
            while (g_variant_iter_next(value_iter, "y", &byte)) {
                if (data_len < sizeof(data)) {
                    data[data_len++] = byte;
                }
            }
            GVariant *uuid_var = g_dbus_proxy_get_cached_property(proxy, "UUID");
            const char *uuid_str = g_variant_get_string(uuid_var, NULL);
            Qhal_log_output("Received GATT notification from %s: ", uuid_str);
            for (i = 0; i < data_len; i++) {
                Qhal_log_output("%02X ", data[i]);
            }
            Qhal_log_output("\n");
            g_variant_unref(uuid_var);
            g_variant_iter_free(value_iter);
        }
        g_variant_unref(value);
    }
    g_variant_iter_free(iter);
}
#endif

/**
 * @brief 读取GATT服务数据
 * @param conn_idx 连接索引
 * @param handle 属性句柄
 * @return OPRT_OK成功，否则失败
 */
oprt_ret Qhal_ble_gattcReadServiceDataReq(quint8_t conn_idx, quint16_t handle)
{
#if 1 != CONFIG_PLATFORM_ENABLE_BLE
    UNUSED(conn_idx);
    UNUSED(handle);
    return OPRT_NOT_SUPPORTED;
#else
    if (conn_idx >= sizeof(g_ble_conns) / sizeof(g_ble_conns[0])) {
        return OPRT_INVALID_PARM;
    }
    ble_conn_t *conn = &g_ble_conns[conn_idx];
    if (!conn->connected) {
        return OPRT_COM_ERROR;
    }
    GError *error = NULL;
    GVariant *result = NULL;
    char addr_str[18];
    ba2str(&conn->remote_addr, addr_str);
    char *fixed_addr = str_replace(addr_str, ":", "_");
    if (!fixed_addr) {
        return OPRT_COM_ERROR;
    }
    char device_path[128];
    snprintf(device_path, sizeof(device_path), "/org/bluez/hci0/dev_%s", fixed_addr);
    free(fixed_addr);
    char char_path[128];
    GError *error_read = NULL;
    GVariant *result_read = NULL;
    GDBusProxy *char_proxy = NULL;
    quint16_t i = 0;
    g_mutex_lock(&g_ble_mutex);
    for (i = 0; i < g_char_map_count; i++) {
        if (g_char_map[i].handle == handle) {
            strncpy(char_path, g_char_map[i].path, sizeof(char_path)-1);
            char_path[sizeof(char_path)-1] = '\0';
            break;
        }
    }
    g_mutex_unlock(&g_ble_mutex);
    if (i == g_char_map_count) {
        ble_gatt_discover_services(conn_idx);
        g_mutex_lock(&g_ble_mutex);
        for (i = 0; i < g_char_map_count; i++) {
            if (g_char_map[i].handle == handle) {
                strncpy(char_path, g_char_map[i].path, sizeof(char_path)-1);
                char_path[sizeof(char_path)-1] = '\0';
                break;
            }
        }
        g_mutex_unlock(&g_ble_mutex);
        if (i == g_char_map_count) {
            return OPRT_BLE_HANDLE_ERROR;
        }
    }
    char_proxy = g_dbus_proxy_new_sync(g_dbus_conn,
                                       G_DBUS_PROXY_FLAGS_NONE,
                                       NULL,
                                       BLUEZ_SERVICE_NAME,
                                       char_path,
                                       BLUEZ_GATT_CHARACTERISTIC_INTERFACE,
                                       NULL,
                                       &error_read);
    if (!char_proxy) {
        if (error_read) { g_error_free(error_read); }
        return OPRT_COM_ERROR;
    }
    GVariantBuilder opts_builder;
    g_variant_builder_init(&opts_builder, G_VARIANT_TYPE_VARDICT);
    GVariant *opts = g_variant_builder_end(&opts_builder);
    result_read = g_dbus_proxy_call_sync(char_proxy,
                                         "ReadValue",
                                         g_variant_new("(@a{sv})", opts),
                                         G_DBUS_CALL_FLAGS_NONE,
                                         -1,
                                         NULL,
                                         &error_read);
    if (!result_read) {
        if (error_read) { g_error_free(error_read); }
        g_object_unref(char_proxy);
        return OPRT_COM_ERROR;
    }
    g_variant_unref(result_read);
    g_object_unref(char_proxy);
    return OPRT_OK;
#endif
}

/**
 * @brief 写入GATT服务数据
 * @param conn_idx 连接索引
 * @param handle 属性句柄
 * @param data_len 数据长度
 * @param data 数据指针
 * @return OPRT_OK成功，否则失败
 */
oprt_ret Qhal_ble_gattcWriteServiceDataReq(quint8_t conn_idx, quint16_t handle, quint16_t data_len, quint8_t *data)
{
#if 1 != CONFIG_PLATFORM_ENABLE_BLE
    UNUSED(conn_idx);
    UNUSED(handle);
    UNUSED(data_len);
    UNUSED(data);
    return OPRT_NOT_SUPPORTED;
#else
    if (conn_idx >= sizeof(g_ble_conns) / sizeof(g_ble_conns[0])) {
        return OPRT_INVALID_PARM;
    }
    ble_conn_t *conn = &g_ble_conns[conn_idx];
    if (!conn->connected) {
        return OPRT_COM_ERROR;
    }
    if (!data || data_len == 0 || data_len > 512) {
        return OPRT_INVALID_PARM;
    }
    GError *error = NULL;
    GVariant *result = NULL;
    char addr_str[18];
    ba2str(&conn->remote_addr, addr_str);
    char *fixed_addr = str_replace(addr_str, ":", "_");
    if (!fixed_addr) {
        return OPRT_COM_ERROR;
    }
    char device_path[128];
    snprintf(device_path, sizeof(device_path), "/org/bluez/hci0/dev_%s", fixed_addr);
    free(fixed_addr);
    char char_path[128];
    GError *error_write = NULL;
    GVariant *result_write = NULL;
    GDBusProxy *char_proxy = NULL;
    quint16_t i = 0;
    g_mutex_lock(&g_ble_mutex);
    for (i = 0; i < g_char_map_count; i++) {
        if (g_char_map[i].handle == handle) {
            strncpy(char_path, g_char_map[i].path, sizeof(char_path)-1);
            char_path[sizeof(char_path)-1] = '\0';
            break;
        }
    }
    g_mutex_unlock(&g_ble_mutex);
    if (i == g_char_map_count) {
        ble_gatt_discover_services(conn_idx);
        g_mutex_lock(&g_ble_mutex);
        for (i = 0; i < g_char_map_count; i++) {
            if (g_char_map[i].handle == handle) {
                strncpy(char_path, g_char_map[i].path, sizeof(char_path)-1);
                char_path[sizeof(char_path)-1] = '\0';
                break;
            }
        }
        g_mutex_unlock(&g_ble_mutex);
        if (i == g_char_map_count) {
            return OPRT_BLE_HANDLE_ERROR;
        }
    }
    char_proxy = g_dbus_proxy_new_sync(g_dbus_conn,
                                       G_DBUS_PROXY_FLAGS_NONE,
                                       NULL,
                                       BLUEZ_SERVICE_NAME,
                                       char_path,
                                       BLUEZ_GATT_CHARACTERISTIC_INTERFACE,
                                       NULL,
                                       &error_write);
    if (!char_proxy) {
        if (error_write) { g_error_free(error_write); }
        return OPRT_COM_ERROR;
    }
    GVariantBuilder data_builder;
    g_variant_builder_init(&data_builder, G_VARIANT_TYPE("ay"));
    for (i = 0; i < data_len; i++) {
        g_variant_builder_add(&data_builder, "y", (guchar)data[i]);
    }
    GVariant *data_array = g_variant_builder_end(&data_builder);
    GVariantBuilder opts_builder;
    g_variant_builder_init(&opts_builder, G_VARIANT_TYPE("a{sv}"));
    GVariant *opts = g_variant_builder_end(&opts_builder);
    result_write = g_dbus_proxy_call_sync(char_proxy,
                                          "WriteValue",
                                          g_variant_new("(@ay@a{sv})", data_array, opts),
                                          G_DBUS_CALL_FLAGS_NONE,
                                          -1,
                                          NULL,
                                          &error_write);
    if (!result_write) {
        if (error_write) { g_error_free(error_write); }
        g_object_unref(char_proxy);
        return OPRT_COM_ERROR;
    }
    g_variant_unref(result_write);
    g_object_unref(char_proxy);
    return OPRT_OK;
#endif
}
