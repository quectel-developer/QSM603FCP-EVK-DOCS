/**
 * @file qhal_ble_base.h
 * @version 0.0.1
 * @date 2023.03.08
 * @brief BLE base HAL interface.
 * @details This section mainly covers:
 * - BLE stack initialization.
 * - Event callback registration.
 * - MTU retrieval.
 * - BLE MAC retrieval.
 * - Device name configuration.
 *
 * @par Recommended APIs to Fully Implement
 * - `Qhal_ble_init()`: required. Initialize the BLE stack and register
 *   lower-layer event callbacks.
 * - `Qhal_ble_deinit()`: optional. Release BLE resources. If there is no
 *   explicit release flow, at least return `OPRT_OK`.
 * - `Qhal_ble_setNoticeCb()`: required. Store the upper-layer callback. This
 *   is the event reporting entry.
 * - `Qhal_ble_getIdleActvIdxHandle()`: required. Return an activity index or
 *   connection index accepted by the SDK.
 * - `Qhal_ble_actvStateGet()`: optional. If the platform has no activity-state
 *   model, at least return `QHAL_BLE_ACTV_IDLE`.
 * - `Qhal_ble_gattMtuGet()`: required. Used for packet-length control and
 *   notification sending.
 * - `Qhal_ble_setMac()`: optional. If unsupported, it may return
 *   `OPRT_NOT_SUPPORTED`.
 * - `Qhal_ble_getMac()`: required. Used by upper-layer configuration and
 *   device identification.
 * - `Qhal_ble_setBleName()`: required. Used for advertising display and
 *   device identification.
 *
 * @note All APIs in this file are optional for platform adaptation.
 * @copyright Copyright 2022-2023 Quectel Inc. All Rights Reserved.
 */

#ifndef __QHAL_BLE_BASE_H__
#define __QHAL_BLE_BASE_H__

#include "qhal_types.h"

#ifdef __cplusplus
extern "C"
{
#endif

#define QHAL_BLE_MAC_LEN 6 /**< BLE MAC address length in bytes */

    /**
     * @brief BLE notice or event type.
     */
    typedef enum
    {
        QHAL_BLE_5_STACK_OK,                   /**< BLE stack initialized successfully */
        QHAL_BLE_5_WRITE_EVENT,                /**< BLE write event */
        QHAL_BLE_5_READ_EVENT,                 /**< BLE read event */
        QHAL_BLE_5_REPORT_ADV,                 /**< BLE advertising report */
        QHAL_BLE_5_MTU_CHANGE,                 /**< BLE MTU change event */
        QHAL_BLE_5_CONNECT_EVENT,              /**< BLE connection event */
        QHAL_BLE_5_ATT_INFO_REQ,               /**< BLE ATT info request event */
        QHAL_BLE_5_CREATE_DB,                  /**< BLE database created event */
        QHAL_BLE_5_TX_DONE,                    /**< BLE transmit complete event */
        QHAL_BLE_5_INIT_CONNECT_EVENT,         /**< BLE initiator connect event */
        QHAL_BLE_5_INIT_DISCONNECT_EVENT,      /**< BLE initiator disconnect event */
        QHAL_BLE_5_INIT_CONNECT_FAILED_EVENT,  /**< BLE initiator connect failed event */
        QHAL_BLE_5_SDP_REGISTER_FAILED,        /**< BLE SDP register failed event */
        QHAL_BLE_DISCONNECTED_BY_PEER,         /**< Disconnected by peer */
        QHAL_BLE_DISCONNECTED_BY_SELF,         /**< Disconnected by self */
        QHAL_BLE_DISCONNECTED_BY_CON_TIMEOUT,  /**< Disconnected by supervision timeout */
        QHAL_BLE_DISCONNECTED_BY_OTHER_REASON, /**< Disconnected by other reason */
        QHAL_BLE_CONN_PARAM_UPDATE_EVENT,      /**< Connection parameter update event */
        QHAL_BLE_SLAVE_ENCRYPT_EVENT,          /**< Slave encrypt event */
        QHAL_BLE_SLAVE_RSSI_SET_EVENT,         /**< Slave RSSI report event */
        QHAL_BLE_ADV_DONE,                     /**< BLE advertising completed */
        QHAL_BLE_ADV_END,                      /**< Advertising end event */
    } Qhal_ble_notice_e;

    /**
     * @brief BLE attribute-access flag type.
     */
    typedef enum
    {
        QHAL_BLE_ACCESS_READ,          /**< Read access */
        QHAL_BLE_ACCESS_WRITE_CMD,     /**< Write command access */
        QHAL_BLE_ACCESS_WRITE_REQ,     /**< Write request access */
        QHAL_BLE_ACCESS_NTF,           /**< Notification access */
        QHAL_BLE_ACCESS_IND,           /**< Indication access */
        QHAL_BLE_ACCESS_RI,            /**< Authenticated or signed write related access */
        QHAL_BLE_ACCESS_CHAR_UUID_16,  /**< 16-bit characteristic UUID marker */
        QHAL_BLE_ACCESS_CHAR_UUID_128, /**< 128-bit characteristic UUID marker */
        QHAL_BLE_ACCESS_SVC_UUID_16,   /**< 16-bit service UUID marker */
        QHAL_BLE_ACCESS_SVC_UUID_128,  /**< 128-bit service UUID marker */
    } Qhal_ble_access_e;

    /**
     * @brief BLE activity state.
     */
    typedef enum
    {
        QHAL_BLE_ACTV_IDLE,             /**< BLE activity idle state */
        QHAL_BLE_ACTV_ADV_CREATED,      /**< Advertising activity created */
        QHAL_BLE_ACTV_ADV_STARTED,      /**< Advertising activity started */
        QHAL_BLE_ACTV_SCAN_CREATED,     /**< Scanning activity created */
        QHAL_BLE_ACTV_SCAN_STARTED,     /**< Scanning activity started */
        QHAL_BLE_ACTV_INIT_CREATED,     /**< Initiating activity created */
        QHAL_BLE_ACTV_PER_SYNC_CREATED, /**< Periodic sync activity created */
    } Qhal_ble_actvState_e;

    /**
     * @brief BLE notice callback.
     * @param[in] notice Notice or event type.
     * @param[in] param Pointer to event-specific data.
     *
     * @details This is the unified entry used by the platform layer to report
     * BLE events to the SDK or cloud layer. GAP and GATT events handled in
     * `qhal_ble_base.c` and `qhal_ble_server.c` should ultimately be forwarded
     * through the callback registered here.
     *
     * @par Recommended Event Mappings
     * - `CHIP_GAP_EVT_ALL_SVC_ADDED` -> `QHAL_BLE_5_STACK_OK`: required.
     * - `CHIP_GAP_EVT_SLAVE_CONNECT` -> `QHAL_BLE_5_CONNECT_EVENT`: required.
     * - `CHIP_GAP_EVT_DISCONNECT` -> `QHAL_BLE_DISCONNECTED_BY_*`: required.
     *   The mapping should be categorized by disconnect reason.
     * - `CHIP_GAP_EVT_MTU` -> `QHAL_BLE_5_MTU_CHANGE`: recommended.
     * - `CHIP_GAP_EVT_ADV_END` -> `QHAL_BLE_ADV_END`: implement as needed.
     * - `CHIP_GAP_EVT_ADV_REPORT` -> `QHAL_BLE_5_REPORT_ADV`: implement as
     *   needed.
     * - `CHIP_GAP_EVT_LINK_PARAM_UPDATE` ->
     *   `QHAL_BLE_CONN_PARAM_UPDATE_EVENT`: implement as needed.
     * - `CHIP_GAP_SEC_EVT_SLAVE_ENCRYPT` ->
     *   `QHAL_BLE_SLAVE_ENCRYPT_EVENT`: implement according to pairing or
     *   security requirements.
     * - `chip_ble_rssi_ind()` -> `QHAL_BLE_SLAVE_RSSI_SET_EVENT`: optional.
     * - `GATTC_MSG_WRITE_REQ` -> `QHAL_BLE_5_WRITE_EVENT`: required.
     * - `GATTC_MSG_READ_REQ` -> `QHAL_BLE_5_READ_EVENT`: implement as needed.
     * - `GATTC_MSG_CMP_EVT` -> `QHAL_BLE_5_TX_DONE`: recommended.
     *
     * @par GAP Event Mapping Example
     * @code{.c}
     * static void chip_ble_gap_event_cb(chip_gap_event_t *evt)
     * {
     *     if (g_ble_notice == NULL)
     *     {
     *         return;
     *     }
     *
     *     switch (evt->type)
     *     {
     *     case CHIP_GAP_EVT_ALL_SVC_ADDED:
     *         g_ble_notice(QHAL_BLE_5_STACK_OK, NULL);
     *         break;
     *
     *     case CHIP_GAP_EVT_SLAVE_CONNECT:
     *     {
     *         Qhal_ble_connInd_t param = {0};
     *         param.conn_idx = evt->param.slave_connect.conidx;
     *         param.peer_addr_type = evt->param.slave_connect.addr_type;
     *         memcpy(param.peer_addr, evt->param.slave_connect.peer_addr.addr, 6);
     *         g_ble_notice(QHAL_BLE_5_CONNECT_EVENT, &param);
     *         break;
     *     }
     *
     *     case CHIP_GAP_EVT_DISCONNECT:
     *     {
     *         Qhal_ble_disconInd_t param = {0};
     *         param.conn_idx = evt->param.disconnect.conidx;
     *         param.reason = evt->param.disconnect.reason;
     *         g_ble_notice(QHAL_BLE_DISCONNECTED_BY_OTHER_REASON, &param);
     *         break;
     *     }
     *
     *     case CHIP_GAP_EVT_ADV_REPORT:
     *     {
     *         Qhal_ble_recvAdv_t param = {0};
     *         param.data = evt->param.adv_rpt->data;
     *         param.data_len = evt->param.adv_rpt->length;
     *         g_ble_notice(QHAL_BLE_5_REPORT_ADV, &param);
     *         break;
     *     }
     *
     *     case CHIP_GAP_SEC_EVT_SLAVE_ENCRYPT:
     *     {
     *         Qhal_ble_slaveEncrypt_t param = {0};
     *         param.conn_idx = evt->param.slave_encrypt_conidx;
     *         g_ble_notice(QHAL_BLE_SLAVE_ENCRYPT_EVENT, &param);
     *         break;
     *     }
     *
     *     default:
     *         break;
     *     }
     * }
     * @endcode
     *
     * @par RSSI Mapping Example
     * @code{.c}
     * static void chip_ble_rssi_ind(qint8_t rssi, quint8_t conidx)
     * {
     *     Qhal_ble_recvAdv_t param = {0};
     *     param.actv_idx = conidx;
     *     param.rssi = (quint8_t)rssi;
     *
     *     if (g_ble_notice != NULL)
     *     {
     *         g_ble_notice(QHAL_BLE_SLAVE_RSSI_SET_EVENT, &param);
     *     }
     * }
     * @endcode
     */
    typedef void (*Qhal_ble_noticeCb_f)(Qhal_ble_notice_e notice, void *param);

    /**
     * @brief Initialize the BLE subsystem.
     * @return OPRT_OK on success, otherwise an error code.
     * @note LTE_AT(optional)
     * @note LTE_Open(optional)
     * @note WIFI_HEX(optional)
     * @note WIFI_Open(optional)
     * @note BLE_HEX(required)
     * @note BLE_Open(required)
     *
     * @par Requirements
     * - Initialize the BLE protocol stack.
     * - Register lower-layer GAP or GATT event callbacks.
     *
     * @par Notes
     * - This API usually only initializes the BLE stack and hooks event
     *   callbacks. It is not responsible for creating the service database.
     * - Service database creation is generally handled in
     *   `Qhal_ble_createDb()`.
     *
     * @par Platform Adaptation Example
     * @code{.c}
     * oprt_ret Qhal_ble_init(void)
     * {
     *     chip_gap_set_cb_func(chip_ble_gap_event_cb);
     *     return OPRT_OK;
     * }
     * @endcode
     */
    oprt_ret Qhal_ble_init(void);

    /**
     * @brief Deinitialize the BLE subsystem.
     * @return OPRT_OK on success, otherwise an error code.
     * @note If the platform has no explicit deinit flow, returning `OPRT_OK` is acceptable.
     * @note LTE_AT(optional) 
     * @note LTE_Open(optional) 
     * @note WIFI_HEX(optional) 
     * @note WIFI_Open(optional) 
     * @note BLE_HEX(optional) 
     * @note BLE_Open(optional)
     * 
     * @par Platform Adaptation Example
     * @code{.c}
     * oprt_ret Qhal_ble_deinit(void)
     * {
     *     chip_ble_deinit();
     *     return OPRT_OK;
     * }
     * @endcode
     */
    oprt_ret Qhal_ble_deinit(void);

    /**
     * @brief Register the BLE notice callback.
     * @param[in] func Callback function.
     * @return OPRT_OK on success, otherwise an error code.
     * @note LTE_AT(optional)
     * @note LTE_Open(optional)
     * @note WIFI_HEX(optional)
     * @note WIFI_Open(optional)
     * @note BLE_HEX(required)
     * @note BLE_Open(required)
     *
     * @par Requirements
     * - Store the SDK upper-layer callback.
     *
     * @par Notes
     * - This API itself does not trigger any event.
     * - All subsequent lower-layer events should be reported upward through the
     *   callback registered here.
     *
     * @par Platform Adaptation Example
     * @code{.c}
     * static Qhal_ble_noticeCb_f g_ble_notice = NULL;
     *
     * oprt_ret Qhal_ble_setNoticeCb(Qhal_ble_noticeCb_f func)
     * {
     *     if (func == NULL)
     *     {
     *         return OPRT_INVALID_PARM;
     *     }
     *
     *     g_ble_notice = func;
     *     return OPRT_OK;
     * }
     * @endcode
     */
    oprt_ret Qhal_ble_setNoticeCb(Qhal_ble_noticeCb_f func);

    /**
     * @brief Get an activity handle or index used by the platform adaptation.
     * @return Activity handle or index.
     * @note Some adaptations use this as an idle activity index, while others use a fixed or current handle.
     * @note LTE_AT(optional)
     * @note LTE_Open(optional)
     * @note WIFI_HEX(optional)
     * @note WIFI_Open(optional)
     * @note BLE_HEX(required)
     * @note BLE_Open(required)
     *
     * @par Requirements
     * - Return the current available activity index or connection index.
     * - If the platform only supports a single-connection model, a fixed index
     *   can usually be returned directly.
     * - If there is no idle activity slot, return an invalid value or the
     *   project-defined failure result.
     *
     * @par Notes
     * - The key point of this API is not simply "return some number", but to
     *   stay consistent with the connection model of the target platform.
     * - If the platform supports multiple connections, iterate over the
     *   connection or activity table and return an index that the SDK can keep
     *   using.
     * - If `actv_idx` and `conn_idx` are actually the same concept on the
     *   platform, document that clearly in the adaptation notes.
     *
     * @par Platform Adaptation Example
     * @code{.c}
     * quint8_t Qhal_ble_getIdleActvIdxHandle(void)
     * {
     *     if (!chip_ble_is_connected(0))
     *     {
     *         return 0;
     *     }
     *
     *     return 0xFF;
     * }
     * @endcode
     */
    quint8_t Qhal_ble_getIdleActvIdxHandle(void);

    /**
     * @brief Get activity state.
     * @param[in] actv_idx Activity index.
     * @return Activity state.
     * @note If the platform has no activity-state model, returning `QHAL_BLE_ACTV_IDLE` is acceptable.
     * @note LTE_AT(optional)
     * @note LTE_Open(optional)
     * @note WIFI_HEX(optional)
     * @note WIFI_Open(optional)
     * @note BLE_HEX(required)
     * @note BLE_Open(required)
     * 
     * @par Platform Adaptation Example
     * @code{.c}
     * Qhal_ble_actvState_e Qhal_ble_actvStateGet(quint8_t actv_idx)
     * {
     *     if (!chip_ble_is_connected(actv_idx))
     *     {
     *         return QHAL_BLE_ACTV_IDLE;
     *     }
     *
     *     return QHAL_BLE_ACTV_CONNECTED;
     * }
     * @endcode
     */
    Qhal_ble_actvState_e Qhal_ble_actvStateGet(quint8_t actv_idx);

    /**
     * @brief Get negotiated GATT MTU.
     * @param[in] conn_idx Connection index.
     * @return MTU size in bytes.
     * @note LTE_AT(optional)
     * @note LTE_Open(optional)
     * @note WIFI_HEX(optional)
     * @note WIFI_Open(optional)
     * @note BLE_HEX(required)
     * @note BLE_Open(required)
     *
     * @par Requirements
     * - Return the negotiated MTU of the specified connection.
     * - If the platform has not completed MTU exchange yet, return the default
     *   ATT MTU or the current usable platform value.
     * - The returned value must remain consistent with notification sending and
     *   packet-splitting logic.
     *
     * @par Notes
     * - Many platforms return ATT MTU directly, while others return the usable
     *   payload length. Confirm the exact meaning during adaptation.
     * - If the upper layer computes notification payload as `mtu - 3`, this API
     *   must return the standard ATT MTU rather than the payload length.
     * - If the platform caches MTU values on MTU-change events, the
     *   implementation may read from the local connection context instead of
     *   querying the lower layer every time.
     *
     * @par Platform Adaptation Example
     * @code{.c}
     * quint16_t Qhal_ble_gattMtuGet(quint8_t conn_idx)
     * {
     *     quint16_t mtu = 23;
     *
     *     if (!chip_ble_is_connected(conn_idx))
     *     {
     *         return mtu;
     *     }
     *
     *     if (chip_ble_get_mtu(conn_idx, &mtu) != CHIP_OK)
     *     {
     *         return 23;
     *     }
     *
     *     return mtu;
     * }
     * @endcode
     */
    quint16_t Qhal_ble_gattMtuGet(quint8_t conn_idx);

    /**
     * @brief Set BLE MAC address.
     * @param[in] mac 6-byte MAC address.
     * @return OPRT_OK on success, otherwise an error code.
     * @note This API is optional and may return `OPRT_NOT_SUPPORTED`.
     * @note LTE_AT(optional) 
     * @note LTE_Open(optional) 
     * @note WIFI_HEX(optional) 
     * @note WIFI_Open(optional) 
     * @note BLE_HEX(optional) 
     * @note BLE_Open(optional)
     * 
     * @par Platform Adaptation Example
     * @code{.c}
     * oprt_ret Qhal_ble_setMac(quint8_t mac[QHAL_BLE_MAC_LEN])
     * {
     *     if (mac == NULL)
     *     {
     *         return OPRT_INVALID_PARM;
     *     }
     *
     *     chip_ble_set_mac(mac);
     *
     *     return OPRT_OK;
     * }
     * @endcode
     */
    oprt_ret Qhal_ble_setMac(quint8_t mac[QHAL_BLE_MAC_LEN]);

    /**
     * @brief Get BLE MAC address.
     * @param[out] mac Output 6-byte MAC address.
     * @return OPRT_OK on success, otherwise an error code.
     * @note LTE_AT(optional)
     * @note LTE_Open(optional)
     * @note WIFI_HEX(optional)
     * @note WIFI_Open(optional)
     * @note BLE_HEX(required)
     * @note BLE_Open(required)
     *
     * @par Platform Adaptation Example
     * @code{.c}
     * oprt_ret Qhal_ble_getMac(quint8_t mac[QHAL_BLE_MAC_LEN])
     * {
     *     if (mac == NULL)
     *     {
     *         return OPRT_INVALID_PARM;
     *     }
     *
     *     chip_ble_get_mac(mac);
     *     return OPRT_OK;
     * }
     * @endcode
     */
    oprt_ret Qhal_ble_getMac(quint8_t mac[QHAL_BLE_MAC_LEN]);

    /**
     * @brief Set BLE device name.
     * @param[in] name Device name buffer.
     * @param[in] len Device name length in bytes.
     * @return OPRT_OK on success, otherwise an error code.
     * @note LTE_AT(optional)
     * @note LTE_Open(optional)
     * @note WIFI_HEX(optional)
     * @note WIFI_Open(optional)
     * @note BLE_HEX(required)
     * @note BLE_Open(required)
     *
     * @par Platform Adaptation Example
     * @code{.c}
     * oprt_ret Qhal_ble_setBleName(quint8_t *name, quint8_t len)
     * {
     *     chip_ble_set_device_name(name, len);
     *     return OPRT_OK;
     * }
     * @endcode
     */
    oprt_ret Qhal_ble_setBleName(quint8_t *name, quint8_t len);
#ifdef __cplusplus
}
#endif

#endif /* __QHAL_BLE_BASE_H__ */
