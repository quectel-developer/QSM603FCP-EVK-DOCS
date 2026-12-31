/**
 * @file qhal_ble_server.h
 * @version 0.0.1
 * @date 2023.03.08
 * @brief BLE server HAL driver interface.
 * @details This section mainly covers:
 * - Creating the GATT service database.
 * - Mapping attribute permissions.
 * - Starting and stopping advertising.
 * - Sending notifications and indications.
 * - Disconnect control and security-related operations.
 *
 * @par Recommended APIs to Fully Implement
 * - `Qhal_ble_createDb()`: required. Create the service database.
 * - `Qhal_ble_setAccess()`: required. Map attribute permissions.
 * - `Qhal_ble_advStart()`: required. Start advertising.
 * - `Qhal_ble_advStop()`: required. Stop advertising.
 * - `Qhal_ble_updateParam()`: required. Update connection parameters.
 * - `Qhal_ble_gattsSendNtfValue()`: required. Send notifications.
 * - `Qhal_ble_gattsSendIndValue()`: required. Send indications.
 * - `Qhal_ble_gattsDisconnect()`: required. Trigger an active disconnect.
 * - `Qhal_ble_setBond()`: required. Configure pairing or bonding policy.
 * - `Qhal_ble_delAllBond()`: required. Clear stored bond information.
 * - `Qhal_ble_gapSecurityReq()`: required. Trigger a security request.
 *
 * @par Recommended Completeness in the First Adaptation Pass
 * It is recommended to complete the following capabilities in the first pass,
 * instead of waiting until advertising, connection, and basic data transfer are
 * already working:
 * - `Qhal_ble_gattsSendIndValue()`: used when reliable confirmation is needed.
 * - `Qhal_ble_updateParam()`: required for connection parameter optimization.
 * - `Qhal_ble_setBond()`: required for pairing policy control.
 * - `Qhal_ble_delAllBond()`: required to clear stored bond information.
 * - `Qhal_ble_gapSecurityReq()`: required for secure connection procedures.
 *
 * @note All APIs in this file are optional for platform adaptation.
 * @copyright Copyright 2022-2023 Quectel Inc. All Rights Reserved.
 */

#ifndef __QHAL_BLE_SERVER_H__
#define __QHAL_BLE_SERVER_H__

#include "qhal_types.h"
#include "qhal_ble_base.h"

#ifdef __cplusplus
extern "C"
{
#endif

#define QHAL_BLE_MAX_ADV_DATA_LEN (0x1F) /**< Maximum BLE advertising payload length */

    /**
     * @brief BLE attribute descriptor structure.
     */
    typedef struct
    {
        quint8_t uuid[16];  /**< 128-bit UUID of the attribute */
        quint16_t perm;     /**< Attribute permission bitmask */
        quint16_t ext_perm; /**< Extended permission bitmask */
        quint16_t max_size; /**< Maximum attribute value size in bytes */
    } Qhal_ble_attmDesc_t;

    /**
     * @brief BLE database configuration structure.
     */
    typedef struct
    {
        quint16_t prf_task_id;       /**< Profile task ID */
        quint8_t uuid[16];           /**< Service UUID */
        quint8_t att_db_nb;          /**< Number of attributes in the database */
        quint16_t start_hdl;         /**< Service start handle */
        Qhal_ble_attmDesc_t *att_db; /**< Attribute table */
        quint16_t svc_perm;          /**< Service permission bitmask */
    } Qhal_ble_dbCfg_t;

    /**
     * @brief BLE advertising parameters structure.
     */
    typedef struct
    {
        quint8_t advData[QHAL_BLE_MAX_ADV_DATA_LEN];  /**< Advertising data buffer */
        quint8_t advDataLen;                          /**< Advertising data length */
        quint8_t respData[QHAL_BLE_MAX_ADV_DATA_LEN]; /**< Scan response data buffer */
        quint8_t respDataLen;                         /**< Scan response length */
        quint8_t channel_map;                         /**< Advertising channel map */
        quint16_t interval_min;                       /**< Minimum advertising interval, 0.625 ms unit */
        quint16_t interval_max;                       /**< Maximum advertising interval, 0.625 ms unit */
        quint16_t duration;                           /**< Advertising duration in seconds, 0 means continuous */
    } Qhal_ble_advParam_t;

    /**
     * @brief BLE write request event data structure.
     */
    typedef struct
    {
        quint8_t conn_idx; /**< Connection index */
        quint16_t prf_id;  /**< Profile ID */
        quint16_t att_idx; /**< Attribute index */
        quint8_t *value;   /**< Written value buffer */
        quint16_t len;     /**< Data length in bytes */
    } Qhal_ble_writeReq_t;

    /**
     * @brief BLE advertising report data structure.
     */
    typedef struct
    {
        quint8_t actv_idx;      /**< Activity index */
        quint8_t evt_type;      /**< Advertising event type */
        quint8_t adv_addr_type; /**< Advertiser address type */
        quint8_t adv_addr[6];   /**< Advertiser address */
        quint8_t data_len;      /**< Advertising data length */
        quint8_t *data;         /**< Advertising data pointer */
        quint8_t rssi;          /**< RSSI in dBm */
    } Qhal_ble_recvAdv_t;

    /**
     * @brief MTU change event data structure.
     */
    typedef struct
    {
        quint8_t conn_idx;  /**< Connection index */
        quint16_t mtu_size; /**< New MTU size */
    } Qhal_ble_mtuChange_t;

    /**
     * @brief Attribute info request event structure.
     */
    typedef struct
    {
        quint8_t conn_idx; /**< Connection index */
        quint16_t prf_id;  /**< Profile ID */
        quint16_t att_idx; /**< Attribute index */
        quint16_t length;  /**< Attribute value length */
        quint8_t status;   /**< Request status */
    } Qhal_ble_attInfoReq_t;

    /**
     * @brief Connection indication event structure.
     */
    typedef struct
    {
        quint8_t conn_idx;       /**< Connection index */
        quint8_t peer_addr_type; /**< Peer address type */
        quint8_t peer_addr[6];   /**< Peer address */
    } Qhal_ble_connInd_t;

    /**
     * @brief Disconnection indication event structure.
     */
    typedef struct
    {
        quint8_t conn_idx; /**< Connection index */
        quint8_t reason;   /**< Disconnection reason */
    } Qhal_ble_disconInd_t;

    /**
     * @brief Transmission complete event structure.
     */
    typedef struct
    {
        quint8_t status;    /**< Transmission status */
        quint8_t operation; /**< Operation type */
        quint8_t prf_id;    /**< Profile ID */
        quint16_t att_idx;  /**< Attribute index */
        quint16_t conn_idx; /**< Connection index */
    } Qhal_ble_txdone_t;

    /**
     * @brief Connection parameter structure.
     */
    typedef struct
    {
        quint16_t conn_idx;     /**< Connection index */
        quint16_t interval_min; /**< Minimum connection interval, 1.25 ms unit */
        quint16_t interval_max; /**< Maximum connection interval, 1.25 ms unit */
        quint16_t latency;      /**< Connection latency */
        quint16_t sup_to;       /**< Supervision timeout */
    } Qhal_ble_conParam_t;

    /**
     * @brief Slave encryption indication event structure.
     */
    typedef struct
    {
        quint8_t conn_idx;     /**< Connection index */
        quint8_t peer_irk[16]; /**< Peer IRK */
    } Qhal_ble_slaveEncrypt_t;

    /**
     * @brief Create BLE GATT database.
     * @param[in] ble_db_cfg Pointer to database configuration structure.
     * @return OPRT_OK on success, otherwise an error code.
     * @note LTE_AT(optional)
     * @note LTE_Open(optional)
     * @note WIFI_HEX(optional)
     * @note WIFI_Open(optional)
     * @note BLE_HEX(required)
     * @note BLE_Open(required)
     *
     * @par Requirements
     * - Create services and characteristics based on `Qhal_ble_dbCfg_t`.
     * - Preserve the service ID and the mapping of attribute indices or
     *   handles.
     *
     * @par Notes
     * - Some BLE stacks require GATT callbacks to be registered while creating
     *   the service.
     * - The key point is not which function performs the registration, but that
     *   the resulting GATT events must ultimately be bridged into the qhal
     *   layer.
     * - If the platform supports service-level GATT callbacks, register the
     *   bridge function here as well.
     * - If the platform registers read, write, and transmit-complete callbacks
     *   separately, they must still be bridged into `QHAL_BLE_5_READ_EVENT`,
     *   `QHAL_BLE_5_WRITE_EVENT`, and `QHAL_BLE_5_TX_DONE`.
     * - If the platform only reports lower-level attribute-handle events, the
     *   adaptation layer must maintain its own mapping from handle to
     *   `att_idx`.
     *
     *
     * @par GATT Event Bridging Example
     * @code{.c}
     * static uint16_t chip_ble_gatt_event_cb(chip_gatt_msg_t *p_msg)
     * {
     *     if (g_ble_notice == NULL)
     *     {
     *         return 0;
     *     }
     *
     *     switch (p_msg->msg_evt)
     *     {
     *     case GATTC_MSG_READ_REQ:
     *         g_ble_notice(QHAL_BLE_5_READ_EVENT, NULL);
     *         break;
     *
     *     case GATTC_MSG_WRITE_REQ:
     *     {
     *         Qhal_ble_writeReq_t param = {0};
     *         param.conn_idx = p_msg->conn_idx;
     *         param.prf_id = 0;
     *         param.att_idx = p_msg->att_idx;
     *         param.len = p_msg->param.msg.msg_len;
     *         param.value = p_msg->param.msg.p_msg_data;
     *         g_ble_notice(QHAL_BLE_5_WRITE_EVENT, &param);
     *         break;
     *     }
     *
     *     case GATTC_MSG_CMP_EVT:
     *     {
     *         Qhal_ble_txdone_t param = {0};
     *         param.conn_idx = p_msg->conn_idx;
     *         param.att_idx = p_msg->att_idx;
     *         param.operation = p_msg->param.op.operation;
     *         param.status = p_msg->param.op.status;
     *         g_ble_notice(QHAL_BLE_5_TX_DONE, &param);
     *         break;
     *     }
     *
     *     default:
     *         break;
     *     }
     *
     *     return 0;
     * }
     * @endcode
     *
     * @par Platform Adaptation Example
     * @code{.c}
     * oprt_ret Qhal_ble_createDb(Qhal_ble_dbCfg_t *ble_db_cfg)
     * {
     *     if (ble_db_cfg == NULL || ble_db_cfg->att_db_nb == 0)
     *     {
     *         return OPRT_INVALID_PARM;
     *     }
     *
     *     chip_ble_service_begin(ble_db_cfg->uuid, ble_db_cfg->svc_perm);
     *
     *     for (quint8_t i = 0; i < ble_db_cfg->att_db_nb; i++)
     *     {
     *         chip_ble_add_characteristic(ble_db_cfg->att_db[i].uuid,
     *                                     ble_db_cfg->att_db[i].perm,
     *                                     ble_db_cfg->att_db[i].max_size);
     *     }
     *
     *     chip_gatt_service_t service;
     *
     *     service.p_att_tb = att_table;
     *     service.att_nb = ble_db_cfg->att_db_nb;
     *     service.gatt_msg_handler = (void *)chip_ble_gatt_event_cb;
     *
     *     g_sp_svc_id = chip_gatt_add_service(&service);
     *     chip_ble_service_end();
     *     return OPRT_OK;
     * }
     * @endcode
     */
    oprt_ret Qhal_ble_createDb(Qhal_ble_dbCfg_t *ble_db_cfg);

    /**
     * @brief Set attribute database access permissions.
     * @param[in] access Access type to set.
     * @param[in] enable Enable or disable the access.
     * @return Calculated permission value.
     * @note LTE_AT(optional)
     * @note LTE_Open(optional)
     * @note WIFI_HEX(optional)
     * @note WIFI_Open(optional)
     * @note BLE_HEX(required)
     * @note BLE_Open(required)
     *
     * @par Requirements
     * - Map the SDK access flags to the permission bits of the lower-layer BLE
     *   stack.
     * - Every access type defined in `Qhal_ble_access_e` should be explicitly
     *   evaluated. Do not implement only the most common cases.
     *
     * @par Recommended Access Types to Cover
     * - `QHAL_BLE_ACCESS_READ`: read permission.
     * - `QHAL_BLE_ACCESS_WRITE_CMD`: write-command permission.
     * - `QHAL_BLE_ACCESS_WRITE_REQ`: write-request permission.
     * - `QHAL_BLE_ACCESS_NTF`: notification permission.
     * - `QHAL_BLE_ACCESS_IND`: indication permission.
     * - `QHAL_BLE_ACCESS_RI`: authenticated or signed write related
     *   permission.
     * - `QHAL_BLE_ACCESS_CHAR_UUID_16` / `QHAL_BLE_ACCESS_CHAR_UUID_128`:
     *   characteristic UUID type marker.
     * - `QHAL_BLE_ACCESS_SVC_UUID_16` / `QHAL_BLE_ACCESS_SVC_UUID_128`:
     *   service UUID type marker.
     *
     * @par Notes
     * - If the target platform uses different fields for permission bits and
     *   UUID type markers, handle them separately instead of merging them
     *   mechanically.
     * - Even if a given access type is not used by the current project, it is
     *   still recommended to keep the case explicitly handled so the behavior
     *   remains clear and controllable.
     *
     * @par Platform Adaptation Example
     * @code{.c}
     * quint16_t Qhal_ble_setAccess(Qhal_ble_access_e access, qbool enable)
     * {
     *     if (!enable)
     *     {
     *         return 0;
     *     }
     *
     *     switch (access)
     *     {
     *     case QHAL_BLE_ACCESS_READ:
     *         return CHIP_GATT_PROP_READ;
     *     case QHAL_BLE_ACCESS_WRITE_REQ:
     *         return CHIP_GATT_PROP_WRITE;
     *     case QHAL_BLE_ACCESS_WRITE_CMD:
     *         return CHIP_GATT_PROP_WRITE_NO_RSP;
     *     case QHAL_BLE_ACCESS_NTF:
     *         return CHIP_GATT_PROP_NOTIFY;
     *     case QHAL_BLE_ACCESS_IND:
     *         return CHIP_GATT_PROP_INDICATE;
     *     case QHAL_BLE_ACCESS_RI:
     *         return CHIP_GATT_PROP_AUTH_WRITE;
     *     case QHAL_BLE_ACCESS_CHAR_UUID_16:
     *     case QHAL_BLE_ACCESS_SVC_UUID_16:
     *         return CHIP_UUID_TYPE_16;
     *     case QHAL_BLE_ACCESS_CHAR_UUID_128:
     *     case QHAL_BLE_ACCESS_SVC_UUID_128:
     *         return CHIP_UUID_TYPE_128;
     *     default:
     *         return 0;
     *     }
     * }
     * @endcode
     */
    quint16_t Qhal_ble_setAccess(Qhal_ble_access_e access, qbool enable);

    /**
     * @brief Start BLE advertising.
     * @param[in] actv_idx Advertising activity index.
     * @param[in] adv_param Pointer to advertising parameters structure.
     * @return OPRT_OK on success, otherwise an error code.
     * @note LTE_AT(optional)
     * @note LTE_Open(optional)
     * @note WIFI_HEX(optional)
     * @note WIFI_Open(optional)
     * @note BLE_HEX(required)
     * @note BLE_Open(required)
     *
     * @par Requirements
     * - Configure advertising parameters.
     * - Configure the advertising payload and scan response payload.
     * - Start advertising.
     *
     * @par Platform Adaptation Example
     * @code{.c}
     * oprt_ret Qhal_ble_advStart(quint8_t actv_idx, Qhal_ble_advParam_t *adv_param)
     * {
     *     UNUSED(actv_idx);
     *
     *     chip_ble_set_adv_interval(adv_param->interval_min, adv_param->interval_max);
     *     chip_ble_set_adv_channel_map(adv_param->channel_map);
     *     chip_ble_set_adv_data(adv_param->advData, adv_param->advDataLen);
     *     chip_ble_set_scan_rsp_data(adv_param->respData, adv_param->respDataLen);
     *     chip_ble_start_advertising();
     *
     *     return OPRT_OK;
     * }
     * @endcode
     */
    oprt_ret Qhal_ble_advStart(quint8_t actv_idx, Qhal_ble_advParam_t *adv_param);

    /**
     * @brief Start BLE advertising with raw data, without resetting advertising parameters.
     * @param[in] actv_idx Advertising activity index.
     * @param[in] p_adv_data Pointer to the raw advertising payload.
     * @param[in] adv_data_len Length of `p_adv_data` in bytes.
     * @param[in] p_rsp_data Pointer to the raw scan response payload.
     * @param[in] rsp_data_len Length of `p_rsp_data` in bytes.
     * @return OPRT_OK on success, otherwise an error code.
     * @note LTE_AT(optional)
     * @note LTE_Open(optional)
     * @note WIFI_HEX(optional)
     * @note WIFI_Open(optional)
     * @note BLE_HEX(required)
     * @note BLE_Open(required)
     *
     * @par Difference from Qhal_ble_advStart
     * - Takes raw data + length pairs instead of `Qhal_ble_advParam_t *`.
     * - Skips advertising parameter reconfiguration (interval, channel map, mode).
     * - Skips `gap_start_advertising()` if it indicates advertising is already active.
     *
     * @par Requirements
     * - Configure the advertising payload via `gap_set_advertising_data()`.
     * - Configure the scan response payload via `gap_set_advertising_rsp_data()`.
     * - Detect whether advertising is already active via the return value of
     *   `gap_start_advertising()`; skip the call if active (e.g. returns `OPRT_BUSY`).
     * - Other error codes from `gap_start_advertising()` should be propagated.
     * - Start advertising.
     *
     * @par Platform Adaptation Example
     * @code{.c}
     * oprt_ret Qhal_ble_advStartWithoutParam(quint8_t actv_idx,
     *                                        quint8_t *p_adv_data, quint16_t adv_data_len,
     *                                        quint8_t *p_rsp_data, quint16_t rsp_data_len)
     * {
     *     UNUSED(actv_idx);
     *
     *     gap_set_advertising_data(p_adv_data, adv_data_len);
     *     gap_set_advertising_rsp_data(p_rsp_data, rsp_data_len);
     *
     *     oprt_ret ret = gap_start_advertising(0);
     *
     *     return OPRT_OK;
     * }
     * @endcode
     */
    oprt_ret Qhal_ble_advStartWithoutParam(quint8_t actv_idx, quint8_t *p_adv_data, quint16_t adv_data_len, quint8_t *p_rsp_data, quint16_t rsp_data_len);

    /**
     * @brief Stop BLE advertising.
     * @param[in] actv_idx Advertising activity index.
     * @return OPRT_OK on success, otherwise an error code.
     * @note LTE_AT(optional)
     * @note LTE_Open(optional)
     * @note WIFI_HEX(optional)
     * @note WIFI_Open(optional)
     * @note BLE_HEX(required)
     * @note BLE_Open(required)
     *
     * @par Requirements
     * - Stop advertising on the specified activity index.
     * - If the platform requires a state check before stopping advertising,
     *   perform that check first.
     *
     * @par Platform Adaptation Example
     * @code{.c}
     * oprt_ret Qhal_ble_advStop(quint8_t actv_idx)
     * {
     *     if (!chip_ble_adv_is_running(actv_idx))
     *     {
     *         return OPRT_OK;
     *     }
     *
     *     chip_ble_stop_advertising(actv_idx);
     *     return OPRT_OK;
     * }
     * @endcode
     */
    oprt_ret Qhal_ble_advStop(quint8_t actv_idx);

    /**
     * @brief Update connection parameters.
     * @param[in] conn_idx Connection index.
     * @param[in] intv_min Minimum connection interval in 1.25 ms units.
     * @param[in] intv_max Maximum connection interval in 1.25 ms units.
     * @param[in] latency Connection latency.
     * @param[in] sup_to Supervision timeout.
     * @return OPRT_OK on success, otherwise an error code.
     * @note LTE_AT(optional)
     * @note LTE_Open(optional)
     * @note WIFI_HEX(optional)
     * @note WIFI_Open(optional)
     * @note BLE_HEX(required)
     * @note BLE_Open(required)
     *
     * @par Requirements
     * - Update connection parameters by connection index.
     * - The parameter range must satisfy the constraints of the target
     *   platform and BLE stack.
     *
     * @par Platform Adaptation Example
     * @code{.c}
     * oprt_ret Qhal_ble_updateParam(quint8_t conn_idx,
     *                               quint16_t intv_min,
     *                               quint16_t intv_max,
     *                               quint16_t latency,
     *                               quint16_t sup_to)
     * {
     *     chip_ble_conn_param_t cfg = {0};
     *
     *     if (!chip_ble_is_connected(conn_idx))
     *     {
     *         return OPRT_BLE_BUSY;
     *     }
     *
     *     cfg.interval_min = intv_min;
     *     cfg.interval_max = intv_max;
     *     cfg.latency = latency;
     *     cfg.sup_timeout = sup_to;
     *
     *     return chip_ble_update_conn_param(conn_idx, &cfg) == CHIP_OK ? OPRT_OK : OPRT_COM_ERROR;
     * }
     * @endcode
     */
    oprt_ret Qhal_ble_updateParam(quint8_t conn_idx, quint16_t intv_min, quint16_t intv_max, quint16_t latency, quint16_t sup_to);

    /**
     * @brief Send notification to client.
     * @param[in] conn_idx Connection index.
     * @param[in] len Length of data to send.
     * @param[in] buf Pointer to data buffer.
     * @param[in] att_idx Attribute index.
     * @return OPRT_OK on success, otherwise an error code.
     * @note LTE_AT(optional)
     * @note LTE_Open(optional)
     * @note WIFI_HEX(optional)
     * @note WIFI_Open(optional)
     * @note BLE_HEX(required)
     * @note BLE_Open(required)
     *
     * @par Requirements
     * - Locate the target characteristic by `conn_idx` and `att_idx`.
     * - Send the notification through the platform BLE stack.
     *
     * @par Platform Adaptation Example
     * @code{.c}
     * oprt_ret Qhal_ble_gattsSendNtfValue(quint8_t conn_idx,
     *                                     quint32_t len,
     *                                     const quint8_t *buf,
     *                                     quint16_t att_idx)
     * {
     *     if (buf == NULL || len == 0)
     *     {
     *         return OPRT_INVALID_PARM;
     *     }
     *
     *     if (!chip_ble_is_connected(conn_idx))
     *     {
     *         return OPRT_BLE_BUSY;
     *     }
     *
     *     chip_ble_notify(conn_idx, att_idx, buf, len);
     *     return OPRT_OK;
     * }
     * @endcode
     */
    oprt_ret Qhal_ble_gattsSendNtfValue(quint8_t conn_idx, quint32_t len, const quint8_t *buf, quint16_t att_idx);

    /**
     * @brief Send indication to client.
     * @param[in] conn_idx Connection index.
     * @param[in] len Length of data to send.
     * @param[in] buf Pointer to data buffer.
     * @param[in] att_idx Attribute index.
     * @return OPRT_OK on success, otherwise an error code.
     * @note LTE_AT(optional)
     * @note LTE_Open(optional)
     * @note WIFI_HEX(optional)
     * @note WIFI_Open(optional)
     * @note BLE_HEX(required)
     * @note BLE_Open(required)
     *
     * @par Requirements
     * - Locate the target characteristic by `conn_idx` and `att_idx`.
     * - Send the indication through the platform BLE stack.
     * - After the indication is completed, the completion event should still
     *   be bridged as `QHAL_BLE_5_TX_DONE`.
     *
     * @par Platform Adaptation Example
     * @code{.c}
     * oprt_ret Qhal_ble_gattsSendIndValue(quint8_t conn_idx,
     *                                     quint32_t len,
     *                                     const quint8_t *buf,
     *                                     quint16_t att_idx)
     * {
     *     if (buf == NULL || len == 0)
     *     {
     *         return OPRT_INVALID_PARM;
     *     }
     *
     *     if (!chip_ble_is_connected(conn_idx))
     *     {
     *         return OPRT_BLE_BUSY;
     *     }
     *
     *     return chip_ble_indicate(conn_idx, att_idx, buf, len) == CHIP_OK ? OPRT_OK : OPRT_COM_ERROR;
     * }
     * @endcode
     */
    oprt_ret Qhal_ble_gattsSendIndValue(quint8_t conn_idx, quint32_t len, const quint8_t *buf, quint16_t att_idx);

    /**
     * @brief Disconnect client connection.
     * @param[in] conn_idx Connection index to disconnect.
     * @return OPRT_OK on success, otherwise an error code.
     * @note The subsequent disconnect notice should still be bridged from the platform GAP callback.
     * @note LTE_AT(optional)
     * @note LTE_Open(optional)
     * @note WIFI_HEX(required)
     * @note WIFI_Open(required)
     * @note BLE_HEX(required)
     * @note BLE_Open(required)
     *
     * @par Platform Adaptation Example
     * @code{.c}
     * oprt_ret Qhal_ble_gattsDisconnect(quint8_t conn_idx)
     * {
     *     chip_ble_disconnect(conn_idx);
     *     return OPRT_OK;
     * }
     * @endcode
     */
    oprt_ret Qhal_ble_gattsDisconnect(quint8_t conn_idx);

    /**
     * @brief Configure BLE bond or pairing policy.
     * @param[in] isNeedPair Pairing mode switch.
     * @return OPRT_OK on success, otherwise an error code.
     * @note LTE_AT(optional)
     * @note LTE_Open(optional)
     * @note WIFI_HEX(optional)
     * @note WIFI_Open(optional)
     * @note BLE_HEX(required)
     * @note BLE_Open(required)
     *
     * @par Requirements
     * - Configure the pairing or bonding policy of the current platform.
     * - Keep the behavior consistent with the target platform security
     *   parameters and key distribution strategy.
     *
     * @par Platform Adaptation Example
     * @code{.c}
     * oprt_ret Qhal_ble_setBond(qbool isNeedPair)
     * {
     *     chip_ble_bond_cfg_t cfg = {0};
     *
     *     cfg.enable_bond = isNeedPair;
     *     cfg.mitm = TRUE;
     *     cfg.sc = TRUE;
     *
     *     return chip_ble_set_bond_cfg(&cfg) == CHIP_OK ? OPRT_OK : OPRT_COM_ERROR;
     * }
     * @endcode
     */
    oprt_ret Qhal_ble_setBond(qbool isNeedPair);

    /**
     * @brief Delete all bond information.
     * @return OPRT_OK on success, otherwise an error code.
     * @note LTE_AT(optional)
     * @note LTE_Open(optional)
     * @note WIFI_HEX(optional)
     * @note WIFI_Open(optional)
     * @note BLE_HEX(required)
     * @note BLE_Open(required)
     *
     * @par Requirements
     * - Clear all pairing or bond information stored by the platform.
     * - If the platform also needs to clear the whitelist, IRK, or local cache,
     *   handle that in the same flow.
     *
     * @par Platform Adaptation Example
     * @code{.c}
     * oprt_ret Qhal_ble_delAllBond(void)
     * {
     *     chip_ble_clear_bond_db();
     *     chip_ble_clear_whitelist();
     *     return OPRT_OK;
     * }
     * @endcode
     */
    oprt_ret Qhal_ble_delAllBond(void);

    /**
     * @brief Trigger BLE GAP security request.
     * @param[in] handle Connection handle.
     * @return OPRT_OK on success, otherwise an error code.
     * @note LTE_AT(optional)
     * @note LTE_Open(optional)
     * @note WIFI_HEX(optional)
     * @note WIFI_Open(optional)
     * @note BLE_HEX(optional)
     * @note BLE_Open(optional)
     *
     * @par Requirements
     * - Actively send a security request or encryption request to the peer.
     * - Keep the behavior consistent with the actual pairing policy of the
     *   project.
     *
     * @par Platform Adaptation Example
     * @code{.c}
     * oprt_ret Qhal_ble_gapSecurityReq(quint8_t handle)
     * {
     *     if (!chip_ble_is_connected(handle))
     *     {
     *         return OPRT_BLE_BUSY;
     *     }
     *
     *     return chip_ble_security_request(handle) == CHIP_OK ? OPRT_OK : OPRT_COM_ERROR;
     * }
     * @endcode
     */
    oprt_ret Qhal_ble_gapSecurityReq(quint8_t handle);
#ifdef __cplusplus
}
#endif

#endif /* __QHAL_BLE_SERVER_H__ */
