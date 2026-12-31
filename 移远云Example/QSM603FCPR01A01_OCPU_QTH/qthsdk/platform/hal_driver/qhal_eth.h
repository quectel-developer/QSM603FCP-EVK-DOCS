/**
 * @file qhal_eth.h
 * @version 0.0.1
 * @date 2025.06.18
 * @brief Ethernet HAL driver interface.
 * @note All APIs in this document are optional for adaptation.
 * @copyright Copyright 2022-2025 Quectel Inc. All Rights Reserved.
 */

#ifndef __QHAL_ETH_H__
#define __QHAL_ETH_H__

#include "qhal_types.h"

#ifdef __cplusplus
extern "C"
{
#endif

#define QHAL_ETH_NAME_LEN (6) /**< Maximum interface-name length, excluding the null terminator */
#define QHAL_ETH_MAC_LEN  (6) /**< Ethernet MAC length in bytes */

    /**
     * @brief Ethernet event type.
     */
    typedef enum
    {
        QHAL_ETH_EVENT_PHY_CONNECTED = 0, /**< PHY layer connected */
        QHAL_ETH_EVENT_PHY_DISCONNECTED,  /**< PHY layer disconnected */
        QHAL_ETH_EVENT_DHCP_SUCCESS,      /**< DHCP configuration succeeded */
        QHAL_ETH_EVENT_DHCP_FAILED,       /**< DHCP configuration failed */
    } Qhal_eth_event_e;

    /**
     * @brief Ethernet IPv4 information.
     */
    typedef struct
    {
        quint8_t ip[16];   /**< IP address in string format (e.g., "192.168.1.100") */
        quint8_t mask[16]; /**< Subnet mask in string format (e.g., "255.255.255.0") */
        quint8_t gw[16];   /**< Gateway address in string format (e.g., "192.168.1.1") */
    } Qhal_eth_ip_t;

    /**
     * @brief Ethernet event callback.
     * @param[in] event Event type.
     * @param[in] arg Event-specific data provided by the platform adaptation.
     */
    typedef void (*Qhal_eth_eventCb_f)(Qhal_eth_event_e event, void *arg);

    /**
     * @brief Initialize an Ethernet interface.
     * @param[in] pdpcid PDP context ID.
     * @param[in] cb Ethernet event callback.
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
    * static void eth_event_cb(Qhal_eth_event_e event, void *arg)
    * {
    *     (void)arg;
    *     Qhal_log_output("Qhal_eth_event_cb event=%d\n", event);
    * }
    *
    * static void app_qhal_eth_init_example(void)
    * {
    *     oprt_ret ret = Qhal_eth_init(0, &eth_event_cb);
    *     Qhal_log_output("Qhal_eth_init ret=%d\n", ret);
    * }
    * @endcode
     */
    oprt_ret Qhal_eth_init(quint8_t pdpcid, Qhal_eth_eventCb_f cb);

    /**
     * @brief Deinitialize an Ethernet interface.
     * @param[in] pdpcid PDP context ID.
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
    * static void app_qhal_eth_deinit_example(void)
    * {
    *     oprt_ret ret = Qhal_eth_deinit(0);
    *     Qhal_log_output("Qhal_eth_deinit ret=%d\n", ret);
    * }
    * @endcode
     */
    oprt_ret Qhal_eth_deinit(quint8_t pdpcid);

    /**
     * @brief Bring up an Ethernet connection.
     * @param[in] pdpcid PDP context ID.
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
    * static void app_qhal_eth_connect_example(void)
    * {
    *     oprt_ret ret = Qhal_eth_connect(0);
    *     Qhal_log_output("Qhal_eth_connect ret=%d\n", ret);
    * }
    * @endcode
     */
    oprt_ret Qhal_eth_connect(quint8_t pdpcid);

    /**
     * @brief Bring down an Ethernet connection.
     * @param[in] pdpcid PDP context ID.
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
    * static void app_qhal_eth_disconnect_example(void)
    * {
    *     oprt_ret ret = Qhal_eth_disconnect(0);
    *     Qhal_log_output("Qhal_eth_disconnect ret=%d\n", ret);
    * }
    * @endcode
     */
    oprt_ret Qhal_eth_disconnect(quint8_t pdpcid);

    /**
     * @brief Get Ethernet link or connection status.
     * @param[in] pdpcid PDP context ID.
     * @return TRUE when connected, FALSE otherwise.
     * @note LTE_AT(optional)
     * @note LTE_Open(optional)
     * @note WIFI_HEX(optional)
     * @note WIFI_Open(optional)
     * @note BLE_HEX(optional)
     * @note BLE_Open(optional)
    *
    * @par Platform Adaptation Example
    * @code{.c}
    * static void app_qhal_eth_getstatus_example(void)
    * {
    *     qbool ret = Qhal_eth_getStatus(0);
    *     Qhal_log_output("Qhal_eth_getStatus ret=%d\n", ret);
    * }
    * @endcode
     */
    qbool Qhal_eth_getStatus(quint8_t pdpcid);

    /**
     * @brief Get Ethernet IP information.
     * @param[in] pdpcid PDP context ID.
     * @param[out] ip Output IP information.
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
    * static void app_qhal_eth_getip_example(void)
    * {
    *     Qhal_eth_ip_t ip_obj = {0};
    *     oprt_ret ret = Qhal_eth_getIp(0, &ip_obj);
    *     Qhal_log_output("Qhal_eth_getIp ret=%d\n", ret);
    * }
    * @endcode
     */
    oprt_ret Qhal_eth_getIp(quint8_t pdpcid, Qhal_eth_ip_t *ip);

    /**
     * @brief Get Ethernet MAC address.
     * @param[in] pdpcid PDP context ID.
     * @param[out] mac Output 6-byte MAC address.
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
    * static void app_qhal_eth_getmac_example(void)
    * {
    *     quint8_t mac[QHAL_ETH_MAC_LEN] = {0};
    *     oprt_ret ret = Qhal_eth_getMac(0, mac);
    *     Qhal_log_output("Qhal_eth_getMac ret=%d\n", ret);
    * }
    * @endcode
     */
    oprt_ret Qhal_eth_getMac(quint8_t pdpcid, quint8_t mac[QHAL_ETH_MAC_LEN]);

#ifdef __cplusplus
}
#endif

#endif /* __QHAL_ETH_H__ */
