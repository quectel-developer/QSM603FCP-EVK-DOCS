#include "qhal_ble_server.h"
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
#include <glib.h>
#include <gio/gio.h>

/* 事件上报入口（qhal_ble_base.c 定义，转发至 setNoticeCb 注册的上层回调） */
extern void ble_event_handler(Qhal_ble_notice_e notice, void *param);

/* ========================================================================== */
/* 全局状态                                                                    */
/* ========================================================================== */
static GDBusConnection *g_dbus_conn = NULL;
static GMainLoop *g_main_loop = NULL;
static GThread *g_main_loop_thread = NULL;
static GDBusProxy *g_gatt_manager_proxy = NULL;
static GDBusNodeInfo *gatt_node_info = NULL;
static char g_app_root_path[64] = "/org/qthsdk/ble/app0";
static char g_service_path[96] = "/org/qthsdk/ble/app0/service0";
static char g_service_uuid_str[37] = {0};

/* 连接状态（BlueZ Device1 对象跟踪） */
static guint g_sig_props_changed = 0;
static guint g_sig_ifaces_added = 0;
static guint g_sig_ifaces_removed = 0;
static volatile quint8_t g_ble_connected = 0;
static volatile quint8_t g_self_disconnect = 0;
static char g_conn_dev_path[128] = {0};

/* GATT 数据库 */
typedef struct
{
    Qhal_ble_dbCfg_t cfg;
    quint8_t initialized;
} ble_db_t;

static ble_db_t g_ble_db = {0};

typedef struct
{
    char path[128];
    char uuid_str[37]; /* 128-bit UUID 字符串（16-bit UUID 展开到标准 BASE UUID） */
    quint16_t att_idx; /* att_db 数组下标，cloud 层契约：写事件/notify 均以此索引 */
    quint8_t properties;
    quint8_t permissions;
    quint8_t *value;
    quint16_t value_cap; /* 分配的值缓冲区容量 */
    quint16_t value_len;
} ble_gatt_char_t;

static ble_gatt_char_t g_ble_gatt_chars[10] = {{0}}; /* 最多 10 个特征 */
static quint8_t g_ble_gatt_char_count = 0;
static guint g_char_obj_ids[10] = {0};
static quint8_t g_char_notify_enabled[10] = {0};

/* raw HCI 广播状态 */
typedef struct
{
    quint8_t adv_data[QHAL_BLE_MAX_ADV_DATA_LEN + 1];
    quint8_t adv_data_len;
    quint8_t resp_data[QHAL_BLE_MAX_ADV_DATA_LEN + 1];
    quint8_t resp_data_len;
    quint16_t interval_min; /* 0.625ms 单位 */
    quint16_t interval_max; /* 0.625ms 单位 */
} ble_adv_t;

static ble_adv_t g_ble_adv = {0};
static volatile quint8_t g_adv_active = 0;

/* ========================================================================== */
/* D-Bus 常量与基础                                                            */
/* ========================================================================== */
#define BLUEZ_SERVICE_NAME "org.bluez"
#define BLUEZ_GATT_MANAGER_INTERFACE "org.bluez.GattManager1"
#define BLUEZ_DEVICE_INTERFACE "org.bluez.Device1"
#define BLUEZ_PROPERTIES_INTERFACE "org.freedesktop.DBus.Properties"

static gpointer main_loop_runner(gpointer data)
{
    g_main_loop_run((GMainLoop *)data);
    return NULL;
}

static oprt_ret ble_dbus_init(void)
{
    GError *error = NULL;
    if (g_dbus_conn)
    {
        return OPRT_OK;
    }
    Qhal_log_output("dbus init: getting system bus...\n");
    g_dbus_conn = g_bus_get_sync(G_BUS_TYPE_SYSTEM, NULL, &error);
    if (!g_dbus_conn)
    {
        if (error)
        {
            g_error_free(error);
        }
        return OPRT_COM_ERROR;
    }
    g_main_loop = g_main_loop_new(NULL, FALSE);
    if (!g_main_loop)
    {
        g_object_unref(g_dbus_conn);
        g_dbus_conn = NULL;
        return OPRT_COM_ERROR;
    }
    return OPRT_OK;
}

static oprt_ret ble_get_gatt_manager_proxy(void)
{
    GError *error = NULL;
    if (!g_dbus_conn && ble_dbus_init() != OPRT_OK)
    {
        return OPRT_COM_ERROR;
    }
    g_gatt_manager_proxy = g_dbus_proxy_new_sync(g_dbus_conn,
                                                 G_DBUS_PROXY_FLAGS_NONE,
                                                 NULL,
                                                 BLUEZ_SERVICE_NAME,
                                                 "/org/bluez/hci0",
                                                 BLUEZ_GATT_MANAGER_INTERFACE,
                                                 NULL,
                                                 &error);
    if (!g_gatt_manager_proxy)
    {
        if (error)
        {
            g_error_free(error);
        }
        return OPRT_COM_ERROR;
    }
    return OPRT_OK;
}

/* ========================================================================== */
/* UUID 工具：cloud 层 16-bit UUID（小端，uuid[0]低字节）展开为标准 BASE UUID   */
/* ========================================================================== */
static quint16_t ble_uuid_to_uuid16(const quint8_t uuid[16])
{
    return (quint16_t)(uuid[0] | (uuid[1] << 8));
}

static void ble_uuid16_to_str(quint16_t uuid16, char out[37])
{
    snprintf(out, 37, "0000%04x-0000-1000-8000-00805f9b34fb", uuid16);
}

/* 声明类属性（服务/特征声明、描述符）不注册为 GattCharacteristic1 */
static qbool ble_is_declaration_attr(quint16_t uuid16)
{
    if ((uuid16 >= 0x2800 && uuid16 <= 0x2803) || (uuid16 >= 0x2900 && uuid16 <= 0x290F))
    {
        return TRUE;
    }
    return FALSE;
}

/* ========================================================================== */
/* GATT 对象（D-Bus 导出给 BlueZ）                                             */
/* ========================================================================== */
static const gchar gatt_introspection_xml[] =
    "<node>"
    "  <interface name='org.bluez.GattService1'>"
    "    <property name='UUID' type='s' access='read'/>"
    "    <property name='Primary' type='b' access='read'/>"
    "  </interface>"
    "  <interface name='org.bluez.GattCharacteristic1'>"
    "    <method name='ReadValue'>"
    "      <arg type='a{sv}' name='options' direction='in'/>"
    "      <arg type='ay' name='value' direction='out'/>"
    "    </method>"
    "    <method name='WriteValue'>"
    "      <arg type='ay' name='value' direction='in'/>"
    "      <arg type='a{sv}' name='options' direction='in'/>"
    "    </method>"
    "    <method name='StartNotify'/>"
    "    <method name='StopNotify'/>"
    "    <property name='UUID' type='s' access='read'/>"
    "    <property name='Service' type='o' access='read'/>"
    "    <property name='Value' type='ay' access='read'/>"
    "    <property name='Flags' type='as' access='read'/>"
    "  </interface>"
    "  <interface name='org.freedesktop.DBus.ObjectManager'>"
    "    <method name='GetManagedObjects'>"
    "      <arg type='a{oa{sa{sv}}}' name='objects' direction='out'/>"
    "    </method>"
    "  </interface>"
    "</node>";

#define BLUEZ_GATT_SERVICE_INTERFACE "org.bluez.GattService1"
#define BLUEZ_GATT_CHARACTERISTIC_INTERFACE "org.bluez.GattCharacteristic1"

static int find_char_index_by_path(const char *path)
{
    int i;
    for (i = 0; i < (int)g_ble_gatt_char_count; i++)
    {
        if (strcmp(g_ble_gatt_chars[i].path, path) == 0)
        {
            return i;
        }
    }
    return -1;
}

static int find_char_index_by_att_idx(quint16_t att_idx)
{
    int i;
    for (i = 0; i < (int)g_ble_gatt_char_count; i++)
    {
        if (g_ble_gatt_chars[i].att_idx == att_idx)
        {
            return i;
        }
    }
    return -1;
}

static GVariant *gatt_property_get(GDBusConnection *connection,
                                   const char *sender,
                                   const char *object_path,
                                   const char *interface_name,
                                   const char *property_name,
                                   GError **error,
                                   gpointer user_data)
{
    (void)connection;
    (void)sender;
    (void)user_data;
    (void)error;
    if (strcmp(interface_name, BLUEZ_GATT_SERVICE_INTERFACE) == 0)
    {
        if (strcmp(property_name, "UUID") == 0)
        {
            return g_variant_new_string(g_service_uuid_str);
        }
        if (strcmp(property_name, "Primary") == 0)
        {
            return g_variant_new_boolean(TRUE);
        }
    }
    else if (strcmp(interface_name, BLUEZ_GATT_CHARACTERISTIC_INTERFACE) == 0)
    {
        int idx = find_char_index_by_path(object_path);
        if (idx < 0)
        {
            return NULL;
        }
        if (strcmp(property_name, "UUID") == 0)
        {
            return g_variant_new_string(g_ble_gatt_chars[idx].uuid_str);
        }
        if (strcmp(property_name, "Service") == 0)
        {
            return g_variant_new_object_path(g_service_path);
        }
        if (strcmp(property_name, "Value") == 0)
        {
            GVariantBuilder b;
            int i;
            g_variant_builder_init(&b, G_VARIANT_TYPE("ay"));
            for (i = 0; i < (int)g_ble_gatt_chars[idx].value_len; i++)
            {
                g_variant_builder_add(&b, "y", (guchar)g_ble_gatt_chars[idx].value[i]);
            }
            return g_variant_builder_end(&b);
        }
        if (strcmp(property_name, "Flags") == 0)
        {
            const char *flags[6];
            int n = 0;
            Qhal_log_output("char %s flags query: perm=0x%04x prop=0x%04x\n", object_path,
                    (unsigned)g_ble_gatt_chars[idx].permissions,
                    (unsigned)g_ble_gatt_chars[idx].properties);
            if (g_ble_gatt_chars[idx].permissions & QHAL_BLE_ACCESS_READ)
            {
                flags[n++] = "read";
            }
            if (g_ble_gatt_chars[idx].permissions & QHAL_BLE_ACCESS_WRITE_REQ)
            {
                flags[n++] = "write";
            }
            if (g_ble_gatt_chars[idx].permissions & QHAL_BLE_ACCESS_WRITE_CMD)
            {
                flags[n++] = "write-without-response";
            }
            if (g_ble_gatt_chars[idx].properties & QHAL_BLE_ACCESS_NTF)
            {
                flags[n++] = "notify";
            }
            if (g_ble_gatt_chars[idx].properties & QHAL_BLE_ACCESS_IND)
            {
                flags[n++] = "indicate";
            }
            return g_variant_new_strv(flags, n);
        }
    }
    return NULL;
}

static void gatt_method_call(GDBusConnection *connection,
                             const char *sender,
                             const char *object_path,
                             const char *interface_name,
                             const char *method_name,
                             GVariant *parameters,
                             GDBusMethodInvocation *invocation,
                             gpointer user_data)
{
    (void)connection;
    (void)sender;
    (void)interface_name;
    (void)user_data;
    int idx = find_char_index_by_path(object_path);
    if (idx < 0)
    {
        g_dbus_method_invocation_return_dbus_error(invocation,
                                                   "org.bluez.Error.NotSupported",
                                                   "unknown object");
        return;
    }
    if (strcmp(method_name, "ReadValue") == 0)
    {
        GVariantBuilder b;
        int i;
        g_variant_builder_init(&b, G_VARIANT_TYPE("ay"));
        for (i = 0; i < (int)g_ble_gatt_chars[idx].value_len; i++)
        {
            g_variant_builder_add(&b, "y", (guchar)g_ble_gatt_chars[idx].value[i]);
        }
        g_dbus_method_invocation_return_value(invocation, g_variant_new("(ay)", g_variant_builder_end(&b)));
        return;
    }
    if (strcmp(method_name, "WriteValue") == 0)
    {
        /* 手机等中心设备写入下行数据：存储后必须上报 QHAL_BLE_5_WRITE_EVENT，
         * 否则 cloud 层完全收不到配网/控制数据 */
        GVariantIter *iter = NULL;
        GVariant *opts = NULL;
        guchar byte;
        int n = 0;
        Qhal_ble_writeReq_t w_req = {0};
        Qhal_log_output("WriteValue on %s\n", object_path);
        g_variant_get(parameters, "(ay@a{sv})", &iter, &opts);
        if (opts)
        {
            g_variant_unref(opts);
        }
        while (g_variant_iter_next(iter, "y", &byte))
        {
            if (n < (int)g_ble_gatt_chars[idx].value_cap)
            {
                g_ble_gatt_chars[idx].value[n++] = (quint8_t)byte;
            }
        }
        g_variant_iter_free(iter);
        g_ble_gatt_chars[idx].value_len = (quint16_t)n;
        g_dbus_method_invocation_return_value(invocation, NULL);
        Qhal_log_output("write evt: idx=%d len=%d\n", idx, n);

        w_req.conn_idx = 0;
        w_req.prf_id = g_ble_db.cfg.prf_task_id;
        w_req.att_idx = g_ble_gatt_chars[idx].att_idx;
        w_req.value = g_ble_gatt_chars[idx].value;
        w_req.len = g_ble_gatt_chars[idx].value_len;
        ble_event_handler(QHAL_BLE_5_WRITE_EVENT, &w_req);
        return;
    }
    if (strcmp(method_name, "StartNotify") == 0)
    {
        g_char_notify_enabled[idx] = 1;
        g_dbus_method_invocation_return_value(invocation, NULL);
        return;
    }
    if (strcmp(method_name, "StopNotify") == 0)
    {
        g_char_notify_enabled[idx] = 0;
        g_dbus_method_invocation_return_value(invocation, NULL);
        return;
    }
    g_dbus_method_invocation_return_dbus_error(invocation,
                                               "org.bluez.Error.NotSupported",
                                               "unknown method");
}

static const GDBusInterfaceVTable gatt_vtable = {gatt_method_call, gatt_property_get, NULL, {NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL}};

/* BlueZ RegisterApplication 要求 app 根对象实现 org.freedesktop.DBus.ObjectManager，
 * BlueZ 通过 GetManagedObjects(a{oa{sa{sv}}}) 发现服务与特征对象（参考 BlueZ example-gatt-server） */
static void om_method_call(GDBusConnection *connection,
                           const char *sender,
                           const char *object_path,
                           const char *interface_name,
                           const char *method_name,
                           GVariant *parameters,
                           GDBusMethodInvocation *invocation,
                           gpointer user_data)
{
    (void)connection;
    (void)sender;
    (void)object_path;
    (void)interface_name;
    (void)user_data;
    (void)parameters;
    if (strcmp(method_name, "GetManagedObjects") == 0)
    {
        GVariantBuilder ob; /* a{oa{sa{sv}}} */
        int i;
        g_variant_builder_init(&ob, G_VARIANT_TYPE("a{oa{sa{sv}}}"));
        /* 服务对象 */
        {
            GVariantBuilder ib; /* a{sa{sv}} */
            GVariantBuilder pb; /* a{sv} */
            g_variant_builder_init(&ib, G_VARIANT_TYPE("a{sa{sv}}"));
            g_variant_builder_init(&pb, G_VARIANT_TYPE("a{sv}"));
            g_variant_builder_add(&pb, "{sv}", "UUID", g_variant_new_string(g_service_uuid_str));
            g_variant_builder_add(&pb, "{sv}", "Primary", g_variant_new_boolean(TRUE));
            g_variant_builder_add(&ib, "{sa{sv}}", BLUEZ_GATT_SERVICE_INTERFACE, &pb);
            g_variant_builder_add(&ob, "{oa{sa{sv}}}", g_service_path, &ib);
        }
        /* 特征对象 */
        for (i = 0; i < (int)g_ble_gatt_char_count; i++)
        {
            GVariantBuilder ib;
            GVariantBuilder pb;
            const char *flags[6];
            int n = 0;
            g_variant_builder_init(&ib, G_VARIANT_TYPE("a{sa{sv}}"));
            g_variant_builder_init(&pb, G_VARIANT_TYPE("a{sv}"));
            g_variant_builder_add(&pb, "{sv}", "UUID", g_variant_new_string(g_ble_gatt_chars[i].uuid_str));
            g_variant_builder_add(&pb, "{sv}", "Service", g_variant_new_object_path(g_service_path));
            if (g_ble_gatt_chars[i].permissions & QHAL_BLE_ACCESS_READ)
            {
                flags[n++] = "read";
            }
            if (g_ble_gatt_chars[i].permissions & (QHAL_BLE_ACCESS_WRITE_REQ | QHAL_BLE_ACCESS_WRITE_CMD))
            {
                flags[n++] = "write";
            }
            if (g_ble_gatt_chars[i].permissions & QHAL_BLE_ACCESS_WRITE_CMD)
            {
                flags[n++] = "write-without-response";
            }
            if (g_ble_gatt_chars[i].properties & QHAL_BLE_ACCESS_NTF)
            {
                flags[n++] = "notify";
            }
            if (g_ble_gatt_chars[i].properties & QHAL_BLE_ACCESS_IND)
            {
                flags[n++] = "indicate";
            }
            g_variant_builder_add(&pb, "{sv}", "Flags", g_variant_new_strv(flags, n));
            g_variant_builder_add(&ib, "{sa{sv}}", BLUEZ_GATT_CHARACTERISTIC_INTERFACE, &pb);
            g_variant_builder_add(&ob, "{oa{sa{sv}}}", g_ble_gatt_chars[i].path, &ib);
        }
        g_dbus_method_invocation_return_value(invocation, g_variant_new("(a{oa{sa{sv}}})", &ob));
        return;
    }
    g_dbus_method_invocation_return_dbus_error(invocation,
                                               "org.freedesktop.DBus.Error.UnknownMethod",
                                               method_name);
}

static const GDBusInterfaceVTable om_vtable = {om_method_call, NULL, NULL, {NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL}};
static guint g_om_obj_id = 0;

/* ========================================================================== */
/* GATT 应用注册                                                               */
/* ========================================================================== */
static void ble_unregister_gatt_app(void);

static oprt_ret ble_register_gatt_app(void)
{
    GError *error = NULL;
    const GDBusInterfaceInfo *iface_service = NULL;
    const GDBusInterfaceInfo *iface_char = NULL;
    const GDBusInterfaceInfo *iface_om = NULL;
    guint service_obj_id = 0;
    int i;

    Qhal_log_output("register_gatt_app: enter\n");

    if (!gatt_node_info)
    {
        gatt_node_info = g_dbus_node_info_new_for_xml(gatt_introspection_xml, NULL);
        if (!gatt_node_info)
        {
            return OPRT_COM_ERROR;
        }
    }
    iface_service = g_dbus_node_info_lookup_interface(gatt_node_info, BLUEZ_GATT_SERVICE_INTERFACE);
    iface_char = g_dbus_node_info_lookup_interface(gatt_node_info, BLUEZ_GATT_CHARACTERISTIC_INTERFACE);
    iface_om = g_dbus_node_info_lookup_interface(gatt_node_info, "org.freedesktop.DBus.ObjectManager");
    if (!iface_service || !iface_char || !iface_om)
    {
        return OPRT_COM_ERROR;
    }

    /* 先注销 BlueZ 中可能残留的同路径旧应用（进程被 kill 后 bluetoothd 侧未注销时，
     * gatt_db 会累积克隆特征，App 重新服务发现后订到克隆导致 notify 永久失效）。
     * 必须在对象注册之前执行，避免误注销本轮新注册的对象 */
    Qhal_log_output("register_gatt_app: cleanup stale app...\n");
    if (ble_get_gatt_manager_proxy() == OPRT_OK)
    {
        Qhal_log_output("register_gatt_app: proxy ok, unregistering stale...\n");
        ble_unregister_gatt_app();
        Qhal_log_output("register_gatt_app: stale unregistered\n");
    }
    else
    {
        Qhal_log_output("register_gatt_app: gatt manager proxy unavailable\n");
    }

    service_obj_id = g_dbus_connection_register_object(g_dbus_conn,
                                                       g_service_path,
                                                       (GDBusInterfaceInfo *)iface_service,
                                                       &gatt_vtable,
                                                       NULL,
                                                       NULL,
                                                       &error);
    if (service_obj_id == 0)
    {
        if (error)
        {
            Qhal_log_output("service register fail: %s\n", error->message);
            g_error_free(error);
        }
        return OPRT_COM_ERROR;
    }
    for (i = 0; i < (int)g_ble_gatt_char_count; i++)
    {
        error = NULL;
        g_char_obj_ids[i] = g_dbus_connection_register_object(g_dbus_conn,
                                                              g_ble_gatt_chars[i].path,
                                                              (GDBusInterfaceInfo *)iface_char,
                                                              &gatt_vtable,
                                                              NULL,
                                                              NULL,
                                                              &error);
        if (g_char_obj_ids[i] == 0)
        {
            if (error)
            {
                g_error_free(error);
            }
        }
    }

    /* app 根路径注册 ObjectManager（BlueZ 发现服务的必要条件），须在 RegisterApplication 之前 */
    error = NULL;
    g_om_obj_id = g_dbus_connection_register_object(g_dbus_conn,
                                                    g_app_root_path,
                                                    (GDBusInterfaceInfo *)iface_om,
                                                    &om_vtable,
                                                    NULL,
                                                    NULL,
                                                    &error);
    if (g_om_obj_id == 0)
    {
        if (error)
        {
            Qhal_log_output("om register fail: %s\n", error->message);
            g_error_free(error);
        }
        return OPRT_COM_ERROR;
    }

    if (ble_get_gatt_manager_proxy() != OPRT_OK)
    {
        Qhal_log_output("gatt manager proxy fail\n");
        return OPRT_COM_ERROR;
    }
    GVariant *res = g_dbus_proxy_call_sync(g_gatt_manager_proxy,
                                           "RegisterApplication",
                                           g_variant_new("(oa{sv})", g_app_root_path, NULL),
                                           G_DBUS_CALL_FLAGS_NONE,
                                           -1,
                                           NULL,
                                           &error);
    if (!res)
    {
        if (error)
        {
            Qhal_log_output("RegisterApplication fail: %s\n", error->message);
            g_error_free(error);
        }
        return OPRT_COM_ERROR;
    }
    g_variant_unref(res);
    Qhal_log_output("RegisterApplication ok, service:%s chars:%d\n", g_service_path, (int)g_ble_gatt_char_count);
    return OPRT_OK;
}

static void ble_unregister_gatt_app(void)
{
    GError *error = NULL;
    GVariant *res;
    int i;
    if (!g_gatt_manager_proxy)
    {
        return;
    }
    res = g_dbus_proxy_call_sync(g_gatt_manager_proxy,
                                 "UnregisterApplication",
                                 g_variant_new("(o)", g_app_root_path),
                                 G_DBUS_CALL_FLAGS_NONE,
                                 3000,
                                 NULL,
                                 &error);
    if (res)
    {
        g_variant_unref(res);
    }
    else if (error)
    {
        g_error_free(error);
    }
    for (i = 0; i < (int)g_ble_gatt_char_count; i++)
    {
        if (g_char_obj_ids[i])
        {
            g_dbus_connection_unregister_object(g_dbus_conn, g_char_obj_ids[i]);
            g_char_obj_ids[i] = 0;
        }
    }
    if (g_om_obj_id)
    {
        g_dbus_connection_unregister_object(g_dbus_conn, g_om_obj_id);
        g_om_obj_id = 0;
    }
}

/* ========================================================================== */
/* ATT MTU 协商监听（BlueZ 无 D-Bus 接口查询协商 MTU，经内核 HCI monitor 通道    */
/* 嗅探 ATT Exchange MTU 请求/响应，取 min(client, server) 作为实际 ATT MTU）    */
/* ========================================================================== */
#include <pthread.h>

#define QTH_MON_ACL_TX_PKT 0x0005 /* monitor 协议：主机 -> 控制器 ACL 包 */
#define QTH_MON_ACL_RX_PKT 0x0006 /* monitor 协议：控制器 -> 主机 ACL 包 */
#define QTH_ATT_CID 0x0004        /* LE ATT 固定通道 */
#define QTH_ATT_OP_MTU_REQ 0x02   /* ATT Exchange MTU Request */
#define QTH_ATT_OP_MTU_RSP 0x03   /* ATT Exchange MTU Response */

#ifndef HCI_CHANNEL_MONITOR
#define HCI_CHANNEL_MONITOR 3
#endif

static volatile quint16_t g_att_mtu = 0;       /* 实际 ATT MTU；0 = 未连接 */
static volatile quint8_t g_mtu_negotiated = 0; /* Exchange MTU 已完成 */
static volatile quint16_t g_mtu_peer_req = 0;  /* 最近一次 Request 携带的客户端 MTU */
static quint16_t g_min_char_cap = 512;         /* 已注册特征的最小值缓冲区容量 */

/* 供 qhal_ble_base.c 的 Qhal_ble_gattMtuGet 查询（替代硬编码 23） */
quint16_t Qhal_ble_attMtuGet(void)
{
    return g_att_mtu;
}

static void ble_mtu_on_negotiated(quint16_t mtu)
{
    Qhal_ble_mtuChange_t m_ind = {0};

    if (mtu < 23)
    {
        mtu = 23;
    }
    /* cloud 层按 MTU-3 分片，必须不超过特征值缓冲区容量，否则
     * ble_gatts_send_value 会静默截断导致分片数据丢失。
     * 另外实测部分 Android App 对 >247 的大分片 notify 解析异常
     * （扫描列表数据损坏显示空列表），保守 cap 到 247 */
    if (mtu > (quint16_t)(g_min_char_cap + 3))
    {
        mtu = (quint16_t)(g_min_char_cap + 3);
        Qhal_log_output("att mtu capped to %u by char value_cap %u\n", (unsigned)mtu, (unsigned)g_min_char_cap);
    }
    if (mtu > 247)
    {
        mtu = 247;
        Qhal_log_output("att mtu capped to 247 for app compat\n");
    }
    g_att_mtu = mtu;
    g_mtu_negotiated = 1;
    m_ind.conn_idx = 0;
    m_ind.mtu_size = mtu;
    Qhal_log_output("att mtu negotiated: %u\n", (unsigned)mtu);
    /* 上报 cloud 层（qth_ble.c 的 QHAL_BLE_5_MTU_CHANGE 分支） */
    ble_event_handler(QHAL_BLE_5_MTU_CHANGE, &m_ind);
}

static void ble_mtu_parse_att(const quint8_t *att, quint16_t len)
{
    if (len < 3)
    {
        return;
    }
    if (att[0] == QTH_ATT_OP_MTU_REQ)
    {
        g_mtu_peer_req = (quint16_t)(att[1] | (att[2] << 8));
    }
    else if (att[0] == QTH_ATT_OP_MTU_RSP)
    {
        quint16_t srv = (quint16_t)(att[1] | (att[2] << 8));
        quint16_t cli = g_mtu_peer_req ? g_mtu_peer_req : srv;
        ble_mtu_on_negotiated(cli < srv ? cli : srv);
    }
}

static void *ble_mtu_monitor_thread(void *arg)
{
    struct sockaddr_hci addr;
    unsigned char buf[512];
    int fd;

    (void)arg;
    fd = socket(AF_BLUETOOTH, SOCK_RAW | SOCK_CLOEXEC, BTPROTO_HCI);
    if (fd < 0)
    {
        Qhal_log_output("mtu monitor socket fail: %s\n", strerror(errno));
        return NULL;
    }
    memset(&addr, 0, sizeof(addr));
    addr.hci_family = AF_BLUETOOTH;
    addr.hci_dev = HCI_DEV_NONE;
    addr.hci_channel = HCI_CHANNEL_MONITOR;
    if (bind(fd, (struct sockaddr *)&addr, sizeof(addr)) < 0)
    {
        Qhal_log_output("mtu monitor bind fail: %s\n", strerror(errno));
        close(fd);
        return NULL;
    }
    Qhal_log_output("mtu monitor thread running\n");
    for (;;)
    {
        int n = recv(fd, buf, sizeof(buf), 0);
        quint16_t op, len;
        const quint8_t *p;
        int rem;
        quint16_t l2len, cid;

        if (n < 6)
        {
            continue;
        }
        op = (quint16_t)(buf[0] | (buf[1] << 8));
        len = (quint16_t)(buf[4] | (buf[5] << 8)); /* buf[2..3] 为 index，忽略 */
        if ((op != QTH_MON_ACL_TX_PKT && op != QTH_MON_ACL_RX_PKT) || len < 1)
        {
            continue;
        }
        p = buf + 6;
        rem = n - 6;
        /* HCI ACL 头(4B: handle+flags, dlen) + L2CAP 头(4B: len, cid) + ATT PDU */
        if (rem < 8)
        {
            continue;
        }
        l2len = (quint16_t)(p[4] | (p[5] << 8));
        cid = (quint16_t)(p[6] | (p[7] << 8));
        if (cid != QTH_ATT_CID || l2len < 1 || 8 + (int)l2len > rem)
        {
            continue;
        }
        ble_mtu_parse_att(p + 8, l2len);
    }
    return NULL;
}

static void ble_mtu_monitor_start(void)
{
    pthread_t tid;
    pthread_attr_t attr;

    pthread_attr_init(&attr);
    pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);
    if (pthread_create(&tid, &attr, ble_mtu_monitor_thread, NULL) == 0)
    {
        Qhal_log_output("mtu monitor thread started\n");
    }
    pthread_attr_destroy(&attr);
}

/* ========================================================================== */
/* 连接状态监控（D-Bus 信号）                                                   */
/* ========================================================================== */
static void ble_fetch_dev_addr(const char *dev_path, quint8_t addr[6], quint8_t *addr_type)
{
    (void)dev_path;
    (void)addr;
    (void)addr_type;
}

/* 断连处理：上报事件 + 若广播开关仍处于打开状态则重新使能广播 */
static void ble_handle_disconnected(void);
static void ble_adv_apply(qbool enable);

static void ble_handle_disconnected(void)
{
    Qhal_ble_disconInd_t disc = {0};

    if (!g_ble_connected)
    {
        return;
    }
    g_ble_connected = 0;
    g_att_mtu = 0;          /* 未连接：gattMtuGet 返回 0（连接状态判定依据） */
    g_mtu_negotiated = 0;
    g_mtu_peer_req = 0;
    disc.conn_idx = 0;
    if (g_self_disconnect)
    {
        disc.reason = 0x16; /* HCI: connection terminated by local host */
        ble_event_handler(QHAL_BLE_DISCONNECTED_BY_SELF, &disc);
    }
    else
    {
        /* BlueZ D-Bus 不提供断连原因码，无法区分对端断连与超时，统一按对端断连上报 */
        disc.reason = 0x13; /* HCI: remote user terminated connection */
        ble_event_handler(QHAL_BLE_DISCONNECTED_BY_PEER, &disc);
    }
    g_self_disconnect = 0;
    g_conn_dev_path[0] = '\0';

    /* 控制器在连接建立后会自动停止广播，断连后如需继续广播须重新使能 */
    if (g_adv_active)
    {
        ble_adv_apply(TRUE);
    }
}

/* 连接建立后异步获取对端地址并上报 CONNECT 事件：
 * 不能在信号回调内 g_dbus_connection_call_sync 同步取属性（依赖主循环分发回复），
 * 改为 GetAll 异步调用，回调中再上报，同时打印面包屑用于定位信号分发问题 */
static void ble_on_dev_props_done(GObject *source, GAsyncResult *res, gpointer user_data)
{
    GVariant *result = NULL;
    GError *error = NULL;
    Qhal_ble_connInd_t conn = {0};
    GVariantIter iter;
    const char *key = NULL;
    GVariant *val = NULL;
    char addr_str[24] = {0};
    const char *tmp_str = NULL;
    unsigned int b[6] = {0};
    int i;

    (void)user_data;
    result = g_dbus_connection_call_finish(G_DBUS_CONNECTION(source), res, &error);
    if (!result)
    {
        if (error)
        {
            Qhal_log_output("getall fail: %s\n", error->message);
            g_error_free(error);
        }
    }
    else
    {
        g_variant_iter_init(&iter, g_variant_get_child_value(result, 0));
        while (g_variant_iter_next(&iter, "{&sv}", &key, &val))
        {
            if (strcmp(key, "Address") == 0 && g_variant_is_of_type(val, G_VARIANT_TYPE_STRING))
            {
                tmp_str = g_variant_get_string(val, NULL);
                snprintf(addr_str, sizeof(addr_str), "%s", tmp_str ? tmp_str : "");
            }
            else if (strcmp(key, "AddressType") == 0 && g_variant_is_of_type(val, G_VARIANT_TYPE_STRING))
            {
                tmp_str = g_variant_get_string(val, NULL);
                if (tmp_str && strcmp(tmp_str, "random") == 0)
                {
                    conn.peer_addr_type = 1;
                }
            }
            g_variant_unref(val);
        }
        g_variant_unref(result);
    }
    if (6 == sscanf(addr_str, "%02X:%02X:%02X:%02X:%02X:%02X", &b[0], &b[1], &b[2], &b[3], &b[4], &b[5]))
    {
        for (i = 0; i < 6; i++)
        {
            conn.peer_addr[i] = (quint8_t)b[i];
        }
    }
    conn.conn_idx = 0;
    /* 连接默认 ATT MTU=23（协商未完成时）；若 monitor 已先捕获 Exchange MTU
     * 结果（D-Bus 信号晚于空口协商），保留协商值 */
    if (!g_mtu_negotiated)
    {
        g_att_mtu = 23;
    }
    Qhal_log_output("connect evt, peer=%s type=%d mtu=%u\n", addr_str, (int)conn.peer_addr_type, (unsigned)g_att_mtu);
    ble_event_handler(QHAL_BLE_5_CONNECT_EVENT, &conn);
}

static void ble_on_properties_changed(GDBusConnection *connection,
                                      const char *sender_name,
                                      const char *object_path,
                                      const char *interface_name,
                                      const char *signal_name,
                                      GVariant *parameters,
                                      gpointer user_data)
{
    (void)connection;
    (void)sender_name;
    (void)interface_name;
    (void)signal_name;
    (void)user_data;
    const char *iface = NULL;
    GVariantIter *changed = NULL;
    GVariantIter *invalidated = NULL;
    const char *key = NULL;
    GVariant *val = NULL;

    Qhal_log_output("props-changed: obj=%s\n", object_path);
    /* (s a{sv} as)：a{sv} 以 GVariantIter* 形式取出，as（失效属性名列表）不需要 */
    g_variant_get(parameters, "(&sa{sv}as)", &iface, &changed, &invalidated);
    if (invalidated)
    {
        g_variant_iter_free(invalidated);
    }
    if (strcmp(iface, BLUEZ_DEVICE_INTERFACE) != 0)
    {
        g_variant_iter_free(changed);
        return;
    }
    while (g_variant_iter_next(changed, "{&sv}", &key, &val))
    {
        Qhal_log_output("props-changed key=%s\n", key ? key : "(null)");
        if (strcmp(key, "Connected") == 0 && g_variant_is_of_type(val, G_VARIANT_TYPE_BOOLEAN))
        {
            gboolean connected = g_variant_get_boolean(val);
            Qhal_log_output("dev %s Connected=%d\n", object_path, (int)connected);
            if (connected && !g_ble_connected)
            {
                g_ble_connected = 1;
                snprintf(g_conn_dev_path, sizeof(g_conn_dev_path), "%s", object_path);
                g_dbus_connection_call(g_dbus_conn, BLUEZ_SERVICE_NAME, object_path,
                                       BLUEZ_PROPERTIES_INTERFACE, "GetAll",
                                       g_variant_new("(s)", BLUEZ_DEVICE_INTERFACE),
                                       G_VARIANT_TYPE("(a{sv})"), G_DBUS_CALL_FLAGS_NONE, -1, NULL,
                                       ble_on_dev_props_done, NULL);
            }
            else if (!connected && g_ble_connected && strcmp(object_path, g_conn_dev_path) == 0)
            {
                ble_handle_disconnected();
            }
        }
        g_variant_unref(val);
    }
    g_variant_iter_free(changed);
}

static void ble_on_interfaces_added(GDBusConnection *connection,
                                    const char *sender_name,
                                    const char *object_path,
                                    const char *interface_name,
                                    const char *signal_name,
                                    GVariant *parameters,
                                    gpointer user_data)
{
    (void)connection;
    (void)sender_name;
    (void)object_path;
    (void)interface_name;
    (void)signal_name;
    (void)user_data;
    /* (oa{sa{sv}})：对象路径 + 接口名→属性表 */
    const char *obj = NULL;
    GVariantIter *ifaces = NULL;
    const char *iface_name = NULL;
    GVariant *props = NULL;

    g_variant_get(parameters, "(&oa{sa{sv}})", &obj, &ifaces);
    Qhal_log_output("ifaces-added: obj=%s\n", obj ? obj : "(null)");
    while (g_variant_iter_next(ifaces, "{&s@a{sv}}", &iface_name, &props))
    {
        if (strcmp(iface_name, BLUEZ_DEVICE_INTERFACE) == 0)
        {
            const char *key = NULL;
            GVariant *val = NULL;
            GVariantIter *changed = g_variant_iter_new(props);
            while (g_variant_iter_next(changed, "{&sv}", &key, &val))
            {
                if (strcmp(key, "Connected") == 0 && g_variant_is_of_type(val, G_VARIANT_TYPE_BOOLEAN) &&
                    g_variant_get_boolean(val) && !g_ble_connected)
                {
                    Qhal_log_output("ifaces-added dev %s Connected=true\n", obj);
                    g_ble_connected = 1;
                    snprintf(g_conn_dev_path, sizeof(g_conn_dev_path), "%s", obj);
                    g_dbus_connection_call(g_dbus_conn, BLUEZ_SERVICE_NAME, obj,
                                           BLUEZ_PROPERTIES_INTERFACE, "GetAll",
                                           g_variant_new("(s)", BLUEZ_DEVICE_INTERFACE),
                                           G_VARIANT_TYPE("(a{sv})"), G_DBUS_CALL_FLAGS_NONE, -1, NULL,
                                           ble_on_dev_props_done, NULL);
                }
                g_variant_unref(val);
            }
            g_variant_iter_free(changed);
        }
        g_variant_unref(props);
    }
    g_variant_iter_free(ifaces);
}

static void ble_on_interfaces_removed(GDBusConnection *connection,
                                      const char *sender_name,
                                      const char *object_path,
                                      const char *interface_name,
                                      const char *signal_name,
                                      GVariant *parameters,
                                      gpointer user_data)
{
    (void)connection;
    (void)sender_name;
    (void)interface_name;
    (void)signal_name;
    (void)parameters;
    (void)user_data;
    /* Device1 对象被移除（多数为断连后的清理），作为断连信号的兜底 */
    if (g_ble_connected && strcmp(object_path, g_conn_dev_path) == 0)
    {
        ble_handle_disconnected();
    }
}

static void ble_subscribe_conn_signals(void)
{
    if (!g_dbus_conn || g_sig_props_changed)
    {
        return;
    }
    g_sig_props_changed = g_dbus_connection_signal_subscribe(g_dbus_conn,
                                                             BLUEZ_SERVICE_NAME,
                                                             BLUEZ_PROPERTIES_INTERFACE,
                                                             "PropertiesChanged",
                                                             NULL,
                                                             BLUEZ_DEVICE_INTERFACE,
                                                             G_DBUS_SIGNAL_FLAGS_NONE,
                                                             ble_on_properties_changed,
                                                             NULL,
                                                             NULL);
    g_sig_ifaces_added = g_dbus_connection_signal_subscribe(g_dbus_conn,
                                                            BLUEZ_SERVICE_NAME,
                                                            "org.freedesktop.DBus.ObjectManager",
                                                            "InterfacesAdded",
                                                            NULL,
                                                            NULL,
                                                            G_DBUS_SIGNAL_FLAGS_NONE,
                                                            ble_on_interfaces_added,
                                                            NULL,
                                                            NULL);
    g_sig_ifaces_removed = g_dbus_connection_signal_subscribe(g_dbus_conn,
                                                              BLUEZ_SERVICE_NAME,
                                                              "org.freedesktop.DBus.ObjectManager",
                                                              "InterfacesRemoved",
                                                              NULL,
                                                              NULL,
                                                              G_DBUS_SIGNAL_FLAGS_NONE,
                                                              ble_on_interfaces_removed,
                                                              NULL,
                                                              NULL);
    Qhal_log_output("signals subscribed: props=%u ifadd=%u ifrem=%u\n", (unsigned)g_sig_props_changed,
            (unsigned)g_sig_ifaces_added, (unsigned)g_sig_ifaces_removed);
}

static void ble_unsubscribe_conn_signals(void)
{
    if (g_sig_props_changed)
    {
        g_dbus_connection_signal_unsubscribe(g_dbus_conn, g_sig_props_changed);
        g_sig_props_changed = 0;
    }
    if (g_sig_ifaces_added)
    {
        g_dbus_connection_signal_unsubscribe(g_dbus_conn, g_sig_ifaces_added);
        g_sig_ifaces_added = 0;
    }
    if (g_sig_ifaces_removed)
    {
        g_dbus_connection_signal_unsubscribe(g_dbus_conn, g_sig_ifaces_removed);
        g_sig_ifaces_removed = 0;
    }
}

/* ========================================================================== */
/* 广播（内核 mgmt ADD_ADVERTISING，与 bluetoothd 同通道）                      */
/*                                                                             */
/* cloud 层下发的 advData/respData 为标准 EIR 字节流，作为广播/扫描响应数据    */
/* 经 mgmt 套接字直接下发：                                                    */
/* 1) raw HCI 广播命令会被内核拒绝（Command Disallowed）——bluetoothd 经 mgmt  */
/*    拥有 hci0；mgmt ADD_ADVERTISING 是内核正式的多实例广播接口，可与          */
/*    bluetoothd 共存（内核允许多个 mgmt 套接字，连接仍由 bluetoothd 管理）；   */
/* 2) BlueZ LEAdvertisement1 D-Bus 接口不可用：移远格式用到的 0xFF/0x16/0x02/  */
/*    0x08 等 AD 类型在 Data 属性中被 BlueZ 拒绝（须走专用属性），且数据全部   */
/*    填入 adv_data（>31 字节需扩展广播），本控制器不支持扩展广播。            */
/* ========================================================================== */
#include <poll.h>
#include <errno.h>

#define QTH_MGMT_OP_ADD_ADVERTISING 0x003E
#define QTH_MGMT_OP_REMOVE_ADVERTISING 0x003F
#define QTH_MGMT_OP_ADD_EXT_ADV_PARAMS 0x0054
#define QTH_MGMT_OP_ADD_EXT_ADV_DATA 0x0055
#define QTH_MGMT_EV_CMD_COMPLETE 0x0001
#define QTH_MGMT_EV_CMD_STATUS 0x0002
#define QTH_MGMT_ADV_FLAG_CONNECTABLE 0x00000001u
#define QTH_MGMT_ADV_PARAM_INTERVALS 0x00004000u
#define QTH_MGMT_ADV_INSTANCE 1 /* 内核限制广播实例号 1~HCI_MAX_ADV_INSTANCES(5) */
#define QTH_MGMT_ADV_DATA_MAX 31

#ifndef HCI_CHANNEL_CONTROL
#define HCI_CHANNEL_CONTROL 2
#endif
#ifndef HCI_DEV_NONE
#define HCI_DEV_NONE 0xffff
#endif

/* mgmt 报文头（小端；aarch64/x86_64 均为小端主机） */
typedef struct __attribute__((packed))
{
    quint16_t opcode;
    quint16_t index;
    quint16_t len;
} qth_mgmt_hdr_t;

typedef struct __attribute__((packed))
{
    quint8_t instance;
    quint32_t flags;
    quint16_t duration;
    quint16_t timeout;
    quint8_t adv_data_len;
    quint8_t scan_rsp_len;
    quint8_t data[2 * QTH_MGMT_ADV_DATA_MAX];
} qth_mgmt_add_adv_cp_t;

typedef struct __attribute__((packed))
{
    quint8_t instance;
    quint32_t flags;
    quint16_t duration;
    quint16_t timeout;
    quint32_t min_interval; /* 毫秒 */
    quint32_t max_interval; /* 毫秒 */
    quint8_t tx_power;
} qth_mgmt_ext_adv_params_cp_t;

typedef struct __attribute__((packed))
{
    quint8_t instance;
    quint8_t adv_data_len;
    quint8_t scan_rsp_len;
    quint8_t data[2 * QTH_MGMT_ADV_DATA_MAX];
} qth_mgmt_ext_adv_data_cp_t;

typedef struct __attribute__((packed))
{
    quint16_t opcode;
    quint8_t status;
} qth_mgmt_ev_cmd_status_t;

static int g_mgmt_fd = -1;
static volatile quint8_t g_adv_added = 0;

static int ble_mgmt_open(void)
{
    struct sockaddr_hci addr;

    if (g_mgmt_fd >= 0)
    {
        return g_mgmt_fd;
    }
    g_mgmt_fd = socket(AF_BLUETOOTH, SOCK_RAW | SOCK_CLOEXEC, BTPROTO_HCI);
    if (g_mgmt_fd < 0)
    {
        Qhal_log_output("mgmt socket fail: %s\n", strerror(errno));
        return -1;
    }
    memset(&addr, 0, sizeof(addr));
    addr.hci_family = AF_BLUETOOTH;
    addr.hci_dev = HCI_DEV_NONE;
    addr.hci_channel = HCI_CHANNEL_CONTROL;
    if (bind(g_mgmt_fd, (struct sockaddr *)&addr, sizeof(addr)) < 0)
    {
        Qhal_log_output("mgmt bind fail: %s\n", strerror(errno));
        close(g_mgmt_fd);
        g_mgmt_fd = -1;
        return -1;
    }
    return g_mgmt_fd;
}

/* 等待指定命令结果：成功回 COMMAND_COMPLETE（状态码通常 0x00），失败回
 * COMMAND_STATUS（错误码）；返回状态码（0xFF = 超时/异常） */
static quint8_t ble_mgmt_wait_result(int fd, quint16_t expect_op, int timeout_ms)
{
    unsigned char buf[512];

    while (timeout_ms > 0)
    {
        struct pollfd pfd = {fd, POLLIN, 0};
        qth_mgmt_hdr_t *hdr = NULL;
        qth_mgmt_ev_cmd_status_t *st = NULL;
        int ret = poll(&pfd, 1, timeout_ms);
        int n;
        if (ret <= 0)
        {
            break;
        }
        n = read(fd, buf, sizeof(buf));
        if (n < (int)(sizeof(qth_mgmt_hdr_t) + sizeof(qth_mgmt_ev_cmd_status_t)))
        {
            continue;
        }
        hdr = (qth_mgmt_hdr_t *)buf;
        if (hdr->opcode != QTH_MGMT_EV_CMD_STATUS &&
            hdr->opcode != QTH_MGMT_EV_CMD_COMPLETE)
        {
            continue;
        }
        st = (qth_mgmt_ev_cmd_status_t *)&buf[sizeof(qth_mgmt_hdr_t)];
        if (st->opcode != expect_op)
        {
            continue;
        }
        return st->status;
    }
    return 0xFF;
}

static quint8_t ble_mgmt_send(int fd, quint16_t opcode, const void *cp, quint16_t cp_len)
{
    unsigned char pkt[sizeof(qth_mgmt_hdr_t) + 80];
    qth_mgmt_hdr_t hdr;

    if (cp_len > 80)
    {
        return 0xFF;
    }
    hdr.opcode = opcode;
    hdr.index = 0; /* hci0 */
    hdr.len = cp_len;
    memcpy(pkt, &hdr, sizeof(hdr));
    memcpy(pkt + sizeof(hdr), cp, cp_len);
    if (write(fd, pkt, (size_t)(sizeof(hdr)) + cp_len) <= 0)
    {
        Qhal_log_output("mgmt send 0x%04x fail: %s\n", opcode, strerror(errno));
        return 0xFF;
    }
    return ble_mgmt_wait_result(fd, opcode, 2000);
}

static void ble_adv_apply(qbool enable)
{
    int fd;
    qth_mgmt_ext_adv_params_cp_t xp;
    qth_mgmt_ext_adv_data_cp_t xd;
    qth_mgmt_add_adv_cp_t cp;
    struct
    {
        quint8_t instance;
    } __attribute__((packed)) rm_cp = {QTH_MGMT_ADV_INSTANCE};
    quint8_t adv_len, rsp_len, status;

    fd = ble_mgmt_open();
    if (fd < 0)
    {
        return;
    }

    if (!enable)
    {
        if (g_adv_added)
        {
            ble_mgmt_send(fd, QTH_MGMT_OP_REMOVE_ADVERTISING, &rm_cp, sizeof(rm_cp));
            g_adv_added = 0;
        }
        return;
    }

    if (g_adv_added)
    {
        return; /* 已添加（断连后内核自动恢复该实例广播），幂等返回 */
    }

    adv_len = (g_ble_adv.adv_data_len > QTH_MGMT_ADV_DATA_MAX)
                  ? QTH_MGMT_ADV_DATA_MAX
                  : g_ble_adv.adv_data_len;
    rsp_len = (g_ble_adv.resp_data_len > QTH_MGMT_ADV_DATA_MAX)
                  ? QTH_MGMT_ADV_DATA_MAX
                  : g_ble_adv.resp_data_len;

    /* 1) 扩展广播参数：设置广播间隔（cloud 0.625ms 单位 → 毫秒）。
     *    控制器不支持时（COMMAND_STATUS 非 0）回退 ADD_ADVERTISING */
    memset(&xp, 0, sizeof(xp));
    xp.instance = QTH_MGMT_ADV_INSTANCE;
    xp.flags = QTH_MGMT_ADV_FLAG_CONNECTABLE | QTH_MGMT_ADV_PARAM_INTERVALS;
    xp.min_interval = (quint32_t)g_ble_adv.interval_min * 5 / 8;
    xp.max_interval = (quint32_t)g_ble_adv.interval_max * 5 / 8;
    if (xp.max_interval < xp.min_interval)
    {
        xp.max_interval = xp.min_interval;
    }
    status = ble_mgmt_send(fd, QTH_MGMT_OP_ADD_EXT_ADV_PARAMS, &xp, sizeof(xp));
    if (0 == status)
    {
        /* 2) 扩展广播数据（同时使能广播） */
        memset(&xd, 0, sizeof(xd));
        xd.instance = QTH_MGMT_ADV_INSTANCE;
        xd.adv_data_len = adv_len;
        xd.scan_rsp_len = rsp_len;
        memcpy(xd.data, g_ble_adv.adv_data, adv_len);
        memcpy(xd.data + adv_len, g_ble_adv.resp_data, rsp_len);
        status = ble_mgmt_send(fd, QTH_MGMT_OP_ADD_EXT_ADV_DATA, &xd,
                               (quint16_t)(3 + adv_len + rsp_len));
        if (0 == status)
        {
            g_adv_added = 1;
            g_adv_active = 1;
            Qhal_log_output("mgmt ext adv added: adv=%u rsp=%u itv=%u-%ums\n",
                    (unsigned)adv_len, (unsigned)rsp_len,
                    (unsigned)xp.min_interval, (unsigned)xp.max_interval);
            return;
        }
        Qhal_log_output("mgmt ext adv data status: 0x%02x\n", status);
        return;
    }

    /* 回退：legacy ADD_ADVERTISING（内核默认间隔 1.28s） */
    Qhal_log_output("mgmt ext params status: 0x%02x, fallback to ADD_ADVERTISING\n", status);
    memset(&cp, 0, sizeof(cp));
    cp.instance = QTH_MGMT_ADV_INSTANCE;
    cp.flags = QTH_MGMT_ADV_FLAG_CONNECTABLE;
    cp.adv_data_len = adv_len;
    cp.scan_rsp_len = rsp_len;
    memcpy(cp.data, g_ble_adv.adv_data, adv_len);
    memcpy(cp.data + adv_len, g_ble_adv.resp_data, rsp_len);
    status = ble_mgmt_send(fd, QTH_MGMT_OP_ADD_ADVERTISING, &cp,
                           (quint16_t)(11 + adv_len + rsp_len));
    if (0 == status)
    {
        g_adv_added = 1;
        g_adv_active = 1;
        Qhal_log_output("mgmt adv added: adv=%u rsp=%u\n", (unsigned)adv_len, (unsigned)rsp_len);
    }
    else
    {
        Qhal_log_output("mgmt add adv status: 0x%02x\n", status);
    }
}

/* ========================================================================== */
/* 对外 API（qhal_ble_server.h）                                                */
/* ========================================================================== */

/**
 * @brief 创建 GATT 数据库并注册到 BlueZ
 */
oprt_ret Qhal_ble_createDb(Qhal_ble_dbCfg_t *ble_db_cfg)
{
    int i;
    quint16_t perm_bit = 0;

    if (NULL == ble_db_cfg)
    {
        return OPRT_INVALID_PARM;
    }
    if (g_ble_db.initialized)
    {
        return OPRT_OK; /* 幂等：重复创建直接返回 */
    }
    if (ble_dbus_init() != OPRT_OK)
    {
        Qhal_log_output("dbus init fail\n");
        return OPRT_COM_ERROR;
    }

    memcpy(&g_ble_db.cfg, ble_db_cfg, sizeof(Qhal_ble_dbCfg_t));

    /* 服务 UUID：16-bit 小端展开为标准 BASE UUID 字符串 */
    ble_uuid16_to_str(ble_uuid_to_uuid16(ble_db_cfg->uuid), g_service_uuid_str);

    /* 解析属性表：跳过声明/描述符，仅特征值注册为 GattCharacteristic1 */
    g_ble_gatt_char_count = 0;
    for (i = 0; i < (int)ble_db_cfg->att_db_nb && g_ble_gatt_char_count < 10; i++)
    {
        quint16_t uuid16 = ble_uuid_to_uuid16(ble_db_cfg->att_db[i].uuid);
        ble_gatt_char_t *char_info = NULL;

        if (ble_is_declaration_attr(uuid16))
        {
            continue;
        }
        char_info = &g_ble_gatt_chars[g_ble_gatt_char_count];
        memset(char_info, 0, sizeof(*char_info));
        snprintf(char_info->path, sizeof(char_info->path), "%s/char%d", g_service_path, g_ble_gatt_char_count);
        ble_uuid16_to_str(uuid16, char_info->uuid_str);
        /* cloud 契约：att_idx 为 att_db 数组下标（写事件/notify 均使用该索引匹配） */
        char_info->att_idx = (quint16_t)i;
        char_info->value_cap = (0 == ble_db_cfg->att_db[i].max_size) ? 512 : ble_db_cfg->att_db[i].max_size;
        if (g_min_char_cap > char_info->value_cap)
        {
            g_min_char_cap = char_info->value_cap;
        }
        char_info->value = (quint8_t *)malloc(char_info->value_cap);
        if (NULL == char_info->value)
        {
            return OPRT_MALLOC_FAILED;
        }
        memset(char_info->value, 0, char_info->value_cap);
        char_info->value_len = 0;
        char_info->permissions = 0;
        char_info->properties = 0;
        /* perm 位由本平台 Qhal_ble_setAccess 返回值定义 */
        perm_bit = Qhal_ble_setAccess(QHAL_BLE_ACCESS_READ, TRUE);
        if (ble_db_cfg->att_db[i].perm & perm_bit)
        {
            char_info->permissions |= QHAL_BLE_ACCESS_READ;
        }
        perm_bit = Qhal_ble_setAccess(QHAL_BLE_ACCESS_WRITE_REQ, TRUE);
        if (ble_db_cfg->att_db[i].perm & perm_bit)
        {
            char_info->permissions |= QHAL_BLE_ACCESS_WRITE_REQ;
        }
        perm_bit = Qhal_ble_setAccess(QHAL_BLE_ACCESS_WRITE_CMD, TRUE);
        if (ble_db_cfg->att_db[i].perm & perm_bit)
        {
            char_info->permissions |= QHAL_BLE_ACCESS_WRITE_CMD;
        }
        perm_bit = Qhal_ble_setAccess(QHAL_BLE_ACCESS_NTF, TRUE);
        if (ble_db_cfg->att_db[i].perm & perm_bit)
        {
            char_info->properties |= QHAL_BLE_ACCESS_NTF;
        }
        perm_bit = Qhal_ble_setAccess(QHAL_BLE_ACCESS_IND, TRUE);
        if (ble_db_cfg->att_db[i].perm & perm_bit)
        {
            char_info->properties |= QHAL_BLE_ACCESS_IND;
        }
        g_ble_gatt_char_count++;
    }
    if (0 == g_ble_gatt_char_count)
    {
        return OPRT_INVALID_PARM;
    }

    /* D-Bus 事件循环必须先于 RegisterApplication 启动：
     * BlueZ 处理 RegisterApplication 时会同步回调 GetManagedObjects，
     * 事件循环未跑则回调无法分发，双方互等死锁 */
    if (!g_main_loop_thread)
    {
        g_main_loop_thread = g_thread_new("qth-ble-dbus", main_loop_runner, g_main_loop);
    }
    /* 注册 GATT 对象（服务 + 特征）并调用 RegisterApplication */
    if (ble_register_gatt_app() != OPRT_OK)
    {
        return OPRT_COM_ERROR;
    }

    /* 连接/断连信号订阅 */
    ble_subscribe_conn_signals();

    /* ATT MTU 协商嗅探线程（须在首个 BLE 连接前启动） */
    ble_mtu_monitor_start();

    g_ble_db.initialized = 1;
    return OPRT_OK;
}

/**
 * @brief 配置并启动广播（内核 mgmt ADD_ADVERTISING）
 * @note cloud 下发的 advData/respData 为标准 EIR 字节流，原样作为广播/扫描
 *       响应数据经 mgmt 套接字下发（与 bluetoothd 同通道，连接/GATT 仍由
 *       bluetoothd 经 mgmt/D-Bus 管理，二者共存）。
 */
oprt_ret Qhal_ble_advStart(quint8_t actv_idx, Qhal_ble_advParam_t *adv_param)
{
    (void)actv_idx;
    if (NULL == adv_param)
    {
        return OPRT_INVALID_PARM;
    }
    if (adv_param->advDataLen > 0)
    {
        if (adv_param->advDataLen > (quint8_t)sizeof(g_ble_adv.adv_data))
        {
            adv_param->advDataLen = (quint8_t)sizeof(g_ble_adv.adv_data);
        }
        memcpy(g_ble_adv.adv_data, adv_param->advData, adv_param->advDataLen);
        g_ble_adv.adv_data_len = adv_param->advDataLen;
    }
    if (adv_param->respDataLen > 0)
    {
        if (adv_param->respDataLen > (quint8_t)sizeof(g_ble_adv.resp_data))
        {
            adv_param->respDataLen = (quint8_t)sizeof(g_ble_adv.resp_data);
        }
        memcpy(g_ble_adv.resp_data, adv_param->respData, adv_param->respDataLen);
        g_ble_adv.resp_data_len = adv_param->respDataLen;
    }
    g_ble_adv.interval_min = adv_param->interval_min;
    g_ble_adv.interval_max = adv_param->interval_max;
    if (0 == g_ble_adv.interval_min || 0 == g_ble_adv.interval_max)
    {
        g_ble_adv.interval_min = 0x00A0; /* 100ms 默认值 */
        g_ble_adv.interval_max = 0x00A0;
    }

    if (0 == g_ble_adv.adv_data_len)
    {
        return OPRT_INVALID_PARM;
    }
    ble_adv_apply(TRUE);
    if (!g_adv_added)
    {
        return OPRT_COM_ERROR;
    }
    return OPRT_OK;
}

/**
 * @brief 停止广播
 */
oprt_ret Qhal_ble_advStop(quint8_t actv_idx)
{
    (void)actv_idx;
    g_adv_active = 0;
    ble_adv_apply(FALSE);
    return OPRT_OK;
}

/**
 * @brief 更新连接参数
 * @note 【平台限制，实验结论（btmon 实测，日志 /root/btmon_connparam.log）】
 *       Linux/BlueZ 下 peripheral 无法主动发起连接参数更新，全部通道已验证：
 *       1) BlueZ D-Bus：无连接参数接口（GattServer1 不暴露）
 *       2) raw L2CAP socket 发 LE 信令 0x12：kernel 拒绝（send ENOTCONN /
 *          connect ECONNREFUSED，raw socket 无法关联既有 LE 连接）
 *       3) raw HCI socket 注入 ACL 数据：kernel HCI_CHANNEL_RAW 只放行
 *          HCI Command，ACLDATA 被 hci_sock_sendmsg 静默丢弃
 *       4) HCI_CHANNEL_USER：会从 bluetoothd 夺走 hci0（BLE 全断），不可用
 *       实际连接参数由 central（Android）主导：连接初 7.5ms，随后由系统
 *       省电策略主动调整为 48.75ms（超出设计 15~40ms 上限约 22%，仅影响
 *       功耗/响应，无功能影响）。
 */
oprt_ret Qhal_ble_updateParam(quint8_t conn_idx, quint16_t intv_min, quint16_t intv_max,
                              quint16_t latency, quint16_t sup_to)
{
    (void)conn_idx;
    (void)intv_min;
    (void)intv_max;
    (void)latency;
    (void)sup_to;
    return OPRT_NOT_SUPPORTED;
}

/**
 * @brief GATT 服务端主动断开连接（D-Bus Device1.Disconnect）
 */
oprt_ret Qhal_ble_gattsDisconnect(quint8_t conn_idx)
{
    GError *error = NULL;
    GVariant *res = NULL;

    (void)conn_idx;
    if (!g_ble_connected || '\0' == g_conn_dev_path[0])
    {
        return OPRT_INVALID_PARM;
    }
    g_self_disconnect = 1;
    res = g_dbus_connection_call_sync(g_dbus_conn, BLUEZ_SERVICE_NAME, g_conn_dev_path,
                                      BLUEZ_DEVICE_INTERFACE, "Disconnect",
                                      NULL, NULL, G_DBUS_CALL_FLAGS_NONE, -1, NULL, &error);
    if (!res)
    {
        if (error)
        {
            g_error_free(error);
        }
        g_self_disconnect = 0;
        return OPRT_COM_ERROR;
    }
    g_variant_unref(res);
    return OPRT_OK;
}

static oprt_ret ble_gatts_send_value(quint8_t conn_idx, quint16_t att_idx, quint32_t len, const quint8_t *buf)
{
    int idx = find_char_index_by_att_idx(att_idx);
    GVariantBuilder dict_b;
    GVariantBuilder ay_b;
    GVariant *changed = NULL;
    GVariant *invalidated = NULL;
    GError *error = NULL;
    int i;
    static struct timespec last_send = {0, 0};
    struct timespec now;
    (void)conn_idx;

    if (idx < 0)
    {
        return OPRT_INVALID_PARM;
    }
    if (!g_char_notify_enabled[idx])
    {
        Qhal_log_output("notify skipped (ccc off): att=%u len=%u\n", (unsigned)att_idx, (unsigned)len);
        return OPRT_OK; /* 对端未订阅 CCC，BlueZ 不会转发 */
    }

    /* 分片节流：两片 notify 之间至少间隔 65ms。
     * BLE 连接间隔实测 48.75ms，间隔必须大于它，否则 BlueZ 的
     * notification 队列会因上一个未发完而覆盖丢弃（78 片实测只剩 2 片） */
    clock_gettime(CLOCK_MONOTONIC, &now);
    {
        long delta_ms = (now.tv_sec - last_send.tv_sec) * 1000 +
                        (now.tv_nsec - last_send.tv_nsec) / 1000000;
        if (delta_ms >= 0 && delta_ms < 65 && (last_send.tv_sec != 0 || last_send.tv_nsec != 0))
        {
            usleep((65 - delta_ms) * 1000);
        }
    }
    clock_gettime(CLOCK_MONOTONIC, &last_send);

    if (len > g_ble_gatt_chars[idx].value_cap)
    {
        len = g_ble_gatt_chars[idx].value_cap;
    }
    memcpy(g_ble_gatt_chars[idx].value, buf, len);
    g_ble_gatt_chars[idx].value_len = len;

    g_variant_builder_init(&ay_b, G_VARIANT_TYPE("ay"));
    for (i = 0; i < (int)len; i++)
    {
        g_variant_builder_add(&ay_b, "y", (guchar)buf[i]);
    }
    g_variant_builder_init(&dict_b, G_VARIANT_TYPE("a{sv}"));
    g_variant_builder_add(&dict_b, "{sv}", "Value", g_variant_builder_end(&ay_b));
    changed = g_variant_builder_end(&dict_b);
    invalidated = g_variant_new_strv(NULL, 0);
    if (!g_dbus_connection_emit_signal(g_dbus_conn, NULL, g_ble_gatt_chars[idx].path,
                                       BLUEZ_PROPERTIES_INTERFACE, "PropertiesChanged",
                                       g_variant_new("(s@a{sv}@as)", BLUEZ_GATT_CHARACTERISTIC_INTERFACE, changed, invalidated),
                                       &error))
    {
        Qhal_log_output("notify emit fail: %s\n", error ? error->message : "unknown");
        if (error)
        {
            g_error_free(error);
        }
    }
    return OPRT_OK;
}

/**
 * @brief 发送 Notification
 */
oprt_ret Qhal_ble_gattsSendNtfValue(quint8_t conn_idx, quint32_t len, const quint8_t *buf, quint16_t att_idx)
{
    return ble_gatts_send_value(conn_idx, att_idx, len, buf);
}

/**
 * @brief 发送 Indication
 * @note BlueZ D-Bus GATT 服务端不区分 notify/indicate，均通过 PropertiesChanged
 *       的 Value 更新下发（是否带确认由 BlueZ 内部根据 CCC 配置决定）
 */
oprt_ret Qhal_ble_gattsSendIndValue(quint8_t conn_idx, quint32_t len, const quint8_t *buf, quint16_t att_idx)
{
    return ble_gatts_send_value(conn_idx, att_idx, len, buf);
}

/**
 * @brief 设置/获取访问权限位（本平台约定：bit = 1 << access）
 * @note cloud 层用返回值填充 dbCfg 的 perm/svc_perm/ext_perm 位段，
 *       createDb 再以相同位定义解析。
 */
quint16_t Qhal_ble_setAccess(Qhal_ble_access_e access, qbool enable)
{
    if (!enable)
    {
        return 0;
    }
    return (quint16_t)(1u << access);
}

/**
 * @brief 设置蓝牙设备名称（D-Bus Adapter1.Alias）
 */
oprt_ret Qhal_ble_setBleName(quint8_t *name, quint8_t len)
{
    GError *error = NULL;
    GVariant *res = NULL;
    char name_buf[249] = {0};

    if (NULL == name || 0 == len)
    {
        return OPRT_INVALID_PARM;
    }
    if (len > sizeof(name_buf) - 1)
    {
        len = sizeof(name_buf) - 1;
    }
    memcpy(name_buf, name, len);
    if (!g_dbus_conn && ble_dbus_init() != OPRT_OK)
    {
        return OPRT_COM_ERROR;
    }
    res = g_dbus_connection_call_sync(g_dbus_conn, BLUEZ_SERVICE_NAME, "/org/bluez/hci0",
                                      BLUEZ_PROPERTIES_INTERFACE, "Set",
                                      g_variant_new("(ssv)", "org.bluez.Adapter1", "Alias", g_variant_new_string(name_buf)),
                                      NULL, G_DBUS_CALL_FLAGS_NONE, -1, NULL, &error);
    if (!res)
    {
        if (error)
        {
            g_error_free(error);
        }
        return OPRT_COM_ERROR;
    }
    g_variant_unref(res);
    return OPRT_OK;
}

/**
 * @brief GATT 服务端反初始化（内部清理）
 */
oprt_ret Qhal_ble_serverDeinit(void)
{
    oprt_ret ret = OPRT_OK;

    if (g_adv_added)
    {
        g_adv_active = 0;
        ble_adv_apply(FALSE);
    }
    if (g_ble_connected && Qhal_ble_gattsDisconnect(0) != OPRT_OK)
    {
        Qhal_log_output("BLE disconnect failed during server deinit\n");
        ret = OPRT_COM_ERROR;
    }
    ble_unsubscribe_conn_signals();
    ble_unregister_gatt_app();
    if (g_main_loop && g_main_loop_thread)
    {
        g_main_loop_quit(g_main_loop);
        g_thread_join(g_main_loop_thread);
        g_main_loop_thread = NULL;
    }
    g_ble_connected = 0;
    g_conn_dev_path[0] = '\0';
    g_ble_db.initialized = 0;
    return ret;
}

#endif /* CONFIG_PLATFORM_ENABLE_BLE */
