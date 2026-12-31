/**
 * @file qhal_wifi_base.h
 * @version 0.0.1
 * @date 2023.03.08
 * @brief Wi-Fi base HAL interface.
 * @note This file defines common Wi-Fi base capabilities such as events, MAC/IP access, work mode, and channel control.
 * @copyright Copyright 2022-2023 Quectel Inc. All Rights Reserved.
 */

#ifndef __QHAL_WIFI_BASE_H__
#define __QHAL_WIFI_BASE_H__

#include "qhal_types.h"

#ifdef __cplusplus
extern "C"
{
#endif

#define QHAL_WIFI_SSID_LEN 32   /**< Maximum SSID length without the null terminator */
#define QHAL_WIFI_PASSWD_LEN 64 /**< Maximum password length without the null terminator */
#define QHAL_WIFI_MAC_LEN 6     /**< MAC length in bytes */

    /**
     * @brief Wi-Fi event type.
     */
    typedef enum
    {
        QHAL_WIFI_EVENT_READY = 0,           /**< Wi-Fi ready */
        QHAL_WIFI_EVENT_STA_START,           /**< Station start */
        QHAL_WIFI_EVENT_STA_STOP,            /**< Station stop */
        QHAL_WIFI_EVENT_STA_CONNECTED,       /**< Station connected to AP */
        QHAL_WIFI_EVENT_STA_DISCONNECTED,    /**< Station disconnected from AP */
        QHAL_WIFI_EVENT_STA_AUTHMODE_CHANGE, /**< Station AP authmode changed */
        QHAL_WIFI_EVENT_STA_GTK_REKEY,       /**< Station AP GTK rekey */
        QHAL_WIFI_EVENT_STA_GOT_IP,          /**< Station got IP from connected AP */
        QHAL_WIFI_EVENT_STA_LOST_IP,         /**< Station lost IP and is waiting for reconnect */
        QHAL_WIFI_EVENT_STA_4WAY_HS_FAIL,    /**< Station 4-way handshake failed */
        QHAL_WIFI_EVENT_STA_WPS_ER_SUCCESS,  /**< Station WPS succeeds in enrollee mode */
        QHAL_WIFI_EVENT_STA_WPS_ER_FAILED,   /**< Station WPS fails in enrollee mode */
        QHAL_WIFI_EVENT_STA_WPS_ER_TIMEOUT,  /**< Station WPS timeout in enrollee mode */
        QHAL_WIFI_EVENT_STA_WPS_ER_PIN,      /**< Station WPS PIN code in enrollee mode */
        QHAL_WIFI_EVENT_STA_SAE_AUTH_FAIL,   /**< Station SAE authentication failed */
        QHAL_WIFI_EVENT_STA_SCAN_NO_AP,      /**< Station scan found no AP */
        QHAL_WIFI_EVENT_STA_RENEW_IP,        /**< Station DHCP renewed IP */
        QHAL_WIFI_EVENT_STA_PWD_ERROR,       /**< Station password error */
        QHAL_WIFI_EVENT_STA_BEACON_LOST,     /**< Station beacon lost */
        QHAL_WIFI_EVENT_STA_ASSOC_FULL,      /**< Station association rejected due to AP full */
        QHAL_WIFI_EVENT_STA_ASSOC_FAIL,      /**< Station association failed */
        QHAL_WIFI_EVENT_STA_CONNECT_FAIL,    /**< Station connection failed */
        QHAL_WIFI_EVENT_AP_START = 0X81,     /**< SoftAP start */
        QHAL_WIFI_EVENT_AP_STOP,             /**< SoftAP stop */
        QHAL_WIFI_EVENT_AP_STACONNECTED,     /**< A station connected to SoftAP */
        QHAL_WIFI_EVENT_AP_STADISCONNECTED,  /**< A station disconnected from SoftAP */
        QHAL_WIFI_EVENT_AP_STAIPASSIGNED,    /**< SoftAP assigned IP to station */
        QHAL_WIFI_EVENT_AP_PROBEREQRECVED,   /**< SoftAP received probe request */
    } Qhal_wifi_event_e;

    /**
     * @brief Wi-Fi interface selector.
     */
    typedef enum
    {
        QHAL_WIFI_IF_STATION = 0, /**< Station interface */
        QHAL_WIFI_IF_AP,          /**< Access Point interface */
    } Qhal_wifi_interface_e;

    /**
     * @brief Wi-Fi work mode.
     */
    typedef enum
    {
        QHAL_WIFI_WORK_MODE_POWERDOWN = 0, /**< Power down mode */
        QHAL_WIFI_WORK_MODE_SNIFFER,       /**< Sniffer mode */
        QHAL_WIFI_WORK_MODE_STATION,       /**< Station mode */
        QHAL_WIFI_WORK_MODE_SOFTAP,        /**< Soft Access Point mode */
        QHAL_WIFI_WORK_MODE_STATIONAP,     /**< Station + SoftAP mode */
        QHAL_WIFI_WORK_MODE_UNKNOWN,       /**< Unknown mode */
    } Qhal_wifi_workMode_e;

    /**
     * @brief Wi-Fi AP authentication mode.
     */
    typedef enum
    {
        QHAL_WIFI_AP_AUTH_MODE_OPEN = 0,     /**< Open (no authentication) */
        QHAL_WIFI_AP_AUTH_MODE_WEP,          /**< WEP authentication */
        QHAL_WIFI_AP_AUTH_MODE_WPA_PSK,      /**< WPA Pre-Shared Key */
        QHAL_WIFI_AP_AUTH_MODE_WPA2_PSK,     /**< WPA2 Pre-Shared Key */
        QHAL_WIFI_AP_AUTH_MODE_WPA_WPA2_PSK, /**< WPA/WPA2 mixed mode */
        QHAL_WIFI_AP_AUTH_MODE_WPA_WPA3_SAE, /**< WPA/WPA3-SAE mixed mode */
        QHAL_WIFI_AP_AUTH_MODE_UNKNOWN,      /**< Unknown authentication mode */
    } Qhal_wifi_apAuthMode_e;

    /**
     * @brief Scanned AP information.
     */
    typedef struct
    {
        quint8_t channel;                  /**< Channel number */
        qint8_t rssi;                      /**< RSSI in dBm */
        quint8_t bssid[6];                 /**< AP BSSID */
        char ssid[QHAL_WIFI_SSID_LEN + 1]; /**< SSID string */
        quint8_t s_len;                    /**< SSID length */
        Qhal_wifi_apAuthMode_e security;   /**< Authentication mode */
        quint8_t resv1;                    /**< Reserved */
        quint8_t data_len;                 /**< Extra data length */
        quint8_t data[0];                  /**< Platform-defined extra data */
    } Qhal_wifi_apInfo_t;

    /**
     * @brief IPv4 information.
     */
    typedef struct
    {
        quint8_t ip[16];   /**< IP address in string format (e.g., "192.168.1.100") */
        quint8_t mask[16]; /**< Subnet mask in string format (e.g., "255.255.255.0") */
        quint8_t gw[16];   /**< Gateway address in string format (e.g., "192.168.1.1") */
    } Qhal_wifi_ip_t;

    /**
     * @brief Wi-Fi event callback.
     * @param[in] event Event type.
     * @note Callbacks may run in driver or OS context; keep them short and non-blocking.
     */
    typedef void (*Qhal_wifi_eventCb_f)(Qhal_wifi_event_e event);

    /**
     * @brief Wi-Fi sniffer callback.
     * @param[in] buf Packet buffer.
     * @param[in] len Packet length in bytes.
     * @param[in] rssi RSSI in dBm.
     */
    typedef void (*Qhal_wifi_snifferCb_f)(quint8_t *buf, quint32_t len, qint8_t rssi);

    /**
     * @brief Register a Wi-Fi event callback.
     * @param[in] cb Event callback.
     * @return OPRT_OK on success, otherwise an error code.
     * @note Some platforms may accept callback storage but still return OPRT_NOT_SUPPORTED when event delivery is unavailable.
     * @note LTE_AT(optional)
     * @note LTE_Open(optional)
     * @note WIFI_HEX(optional)
     * @note WIFI_Open(optional)
     * @note BLE_HEX(optional)
     * @note BLE_Open(optional)
    *
    * @par Platform Adaptation Example
    * @code{.c}
    * static void wifi_event_cb(Qhal_wifi_event_e event)
    * {
    *     Qhal_log_output("wifi_event_cb event=%d\n", event);
    * }
    *
    * static void app_qhal_wifi_seteventcb_example(void)
    * {
    *     oprt_ret ret = Qhal_wifi_setEventCb(&wifi_event_cb);
    *     Qhal_log_output("Qhal_wifi_setEventCb ret=%d\n", ret);
    * }
    * @endcode
     */
    oprt_ret Qhal_wifi_setEventCb(Qhal_wifi_eventCb_f cb);

    /**
     * @brief Set the current Wi-Fi channel.
     * @param[in] chan Channel number.
     * @return OPRT_OK on success, otherwise an error code.
     * @note This API is optional and may return OPRT_NOT_SUPPORTED.
     * @note LTE_AT(optional)
     * @note LTE_Open(optional)
     * @note WIFI_HEX(optional)
     * @note WIFI_Open(optional)
     * @note BLE_HEX(optional)
     * @note BLE_Open(optional)
    *
    * @par Platform Adaptation Example
    * @code{.c}
    * static void app_qhal_wifi_setcurchannel_example(void)
    * {
    *     quint8_t chan = 6;
    *     oprt_ret ret = Qhal_wifi_setCurChannel(chan);
    *     Qhal_log_output("Qhal_wifi_setCurChannel ret=%d\n", ret);
    * }
    * @endcode
     */
    oprt_ret Qhal_wifi_setCurChannel(quint8_t chan);

    /**
     * @brief Get the current Wi-Fi channel.
     * @param[out] chan Output channel number.
     * @return OPRT_OK on success, otherwise an error code.
     * @note LTE_AT(optional)
     * @note LTE_Open(optional)
     * @note WIFI_HEX(optional)
     * @note WIFI_Open(optional)
     * @note BLE_HEX(optional)
     * @note BLE_Open(optional)
    *
    * @par Platform Adaptation Example
    * @code{.c}
    * static void app_qhal_wifi_getcurchannel_example(void)
    * {
    *     quint8_t chan_obj = 0;
    *     oprt_ret ret = Qhal_wifi_getCurChannel(&chan_obj);
    *     Qhal_log_output("Qhal_wifi_getCurChannel ret=%d\n", ret);
    * }
    * @endcode
     */
    oprt_ret Qhal_wifi_getCurChannel(quint8_t *chan);

    /**
     * @brief Enable or disable sniffer mode.
     * @param[in] enable TRUE to enable, FALSE to disable.
     * @param[in] cb Sniffer callback used when enabled.
     * @return OPRT_OK on success, otherwise an error code.
     * @note Sniffer mode is optional and may not coexist with normal networking on the same platform.
     * @note LTE_AT(optional)
     * @note LTE_Open(optional)
     * @note WIFI_HEX(optional)
     * @note WIFI_Open(optional)
     * @note BLE_HEX(optional)
     * @note BLE_Open(optional)
    *
    * @par Platform Adaptation Example
    * @code{.c}
    * static void wifi_sniffer_cb(quint8_t *buf, quint32_t len, qint8_t rssi)
    * {
    *     (void)buf;
    *     Qhal_log_output("wifi_sniffer_cb len %d rssi=%d\n", len, rssi);
    * }
    *
    * static void app_qhal_wifi_setsniffer_example(void)
    * {
    *     qbool enable = 1;
    *     oprt_ret ret = Qhal_wifi_setSniffer(enable, &wifi_sniffer_cb);
    *     Qhal_log_output("Qhal_wifi_setSniffer ret=%d\n", ret);
    * }
    * @endcode
     */
    oprt_ret Qhal_wifi_setSniffer(qbool enable, Qhal_wifi_snifferCb_f cb);

    /**
     * @brief Get interface IP information.
     * @param[in] interface Interface selector.
     * @param[out] ip Output IP information.
     * @return OPRT_OK on success, otherwise an error code.
     * @note LTE_AT(optional)
     * @note LTE_Open(optional)
     * @note WIFI_HEX(required)
     * @note WIFI_Open(required)
     * @note BLE_HEX(optional)
     * @note BLE_Open(optional)
    *
    * @par Platform Adaptation Example
    * @code{.c}
    * static void app_qhal_wifi_getip_example(void)
    * {
    *     Qhal_wifi_interface_e interface = QHAL_WIFI_IF_STATION;
    *     Qhal_wifi_ip_t ip_obj = {0};
    *     oprt_ret ret = Qhal_wifi_getIp(interface, &ip_obj);
    *     Qhal_log_output("Qhal_wifi_getIp ret=%d\n", ret);
    * }
    * @endcode
     */
    oprt_ret Qhal_wifi_getIp(Qhal_wifi_interface_e interface, Qhal_wifi_ip_t *ip);

    /**
     * @brief Set interface MAC address.
     * @param[in] interface Interface selector.
     * @param[in] mac 6-byte MAC address.
     * @return OPRT_OK on success, otherwise an error code.
     * @note This API is optional and may return OPRT_NOT_SUPPORTED.
     * @note LTE_AT(optional)
     * @note LTE_Open(optional)
     * @note WIFI_HEX(optional)
     * @note WIFI_Open(optional)
     * @note BLE_HEX(optional)
     * @note BLE_Open(optional)
    *
    * @par Platform Adaptation Example
    * @code{.c}
    * static void app_qhal_wifi_setmac_example(void)
    * {
    *     Qhal_wifi_interface_e interface = QHAL_WIFI_IF_STATION;
    *     quint8_t mac[QHAL_WIFI_MAC_LEN] = {0};
    *     oprt_ret ret = Qhal_wifi_setMac(interface, mac);
    *     Qhal_log_output("Qhal_wifi_setMac ret=%d\n", ret);
    * }
    * @endcode
     */
    oprt_ret Qhal_wifi_setMac(Qhal_wifi_interface_e interface, quint8_t mac[QHAL_WIFI_MAC_LEN]);

    /**
     * @brief Get interface MAC address.
     * @param[in] interface Interface selector.
     * @param[out] mac Output 6-byte MAC address.
     * @return OPRT_OK on success, otherwise an error code.
     * @note LTE_AT(optional)
     * @note LTE_Open(optional)
     * @note WIFI_HEX(required)
     * @note WIFI_Open(required)
     * @note BLE_HEX(optional)
     * @note BLE_Open(optional)
    *
    * @par Platform Adaptation Example
    * @code{.c}
    * static void app_qhal_wifi_getmac_example(void)
    * {
    *     Qhal_wifi_interface_e interface = QHAL_WIFI_IF_STATION;
    *     quint8_t mac[QHAL_WIFI_MAC_LEN] = {0};
    *     oprt_ret ret = Qhal_wifi_getMac(interface, mac);
    *     Qhal_log_output("Qhal_wifi_getMac ret=%d\n", ret);
    * }
    * @endcode
     */
    oprt_ret Qhal_wifi_getMac(Qhal_wifi_interface_e interface, quint8_t mac[QHAL_WIFI_MAC_LEN]);

    /**
     * @brief Set Wi-Fi work mode.
     * @param[in] mode Target work mode.
     * @return OPRT_OK on success, otherwise an error code.
     * @note LTE_AT(optional)
     * @note LTE_Open(optional)
     * @note WIFI_HEX(optional)
     * @note WIFI_Open(optional)
     * @note BLE_HEX(optional)
     * @note BLE_Open(optional)
    *
    * @par Platform Adaptation Example
    * @code{.c}
    * static void app_qhal_wifi_setworkmode_example(void)
    * {
    *     Qhal_wifi_workMode_e mode = QHAL_WIFI_WORK_MODE_STATION;
    *     oprt_ret ret = Qhal_wifi_setWorkMode(mode);
    *     Qhal_log_output("Qhal_wifi_setWorkMode ret=%d\n", ret);
    * }
    * @endcode
     */
    oprt_ret Qhal_wifi_setWorkMode(Qhal_wifi_workMode_e mode);

    /**
     * @brief Get Wi-Fi work mode.
     * @param[out] mode Output work mode.
     * @return OPRT_OK on success, otherwise an error code.
     * @note LTE_AT(optional)
     * @note LTE_Open(optional)
     * @note WIFI_HEX(optional)
     * @note WIFI_Open(optional)
     * @note BLE_HEX(optional)
     * @note BLE_Open(optional)
    *
    * @par Platform Adaptation Example
    * @code{.c}
    * static void app_qhal_wifi_getworkmode_example(void)
    * {
    *     Qhal_wifi_workMode_e mode_obj = QHAL_WIFI_WORK_MODE_UNKNOWN;
    *     oprt_ret ret = Qhal_wifi_getWorkMode(&mode_obj);
    *     Qhal_log_output("Qhal_wifi_getWorkMode ret=%d\n", ret);
    * }
    * @endcode
     */
    oprt_ret Qhal_wifi_getWorkMode(Qhal_wifi_workMode_e *mode);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* __QHAL_WIFI_BASE_H__ */
