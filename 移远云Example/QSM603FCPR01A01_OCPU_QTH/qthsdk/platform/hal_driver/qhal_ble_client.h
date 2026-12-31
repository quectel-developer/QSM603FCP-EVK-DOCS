/**
 * @file qhal_ble_client.h
 * @version 0.0.1
 * @date 2023.03.08
 * @brief BLE client HAL driver interface
 * @note All APIs in this document are optional for adaptation.
 * @copyright Copyright 2022-2023 Quectel Inc. All Rights Reserved.
 */

#ifndef __QHAL_BLE_CLIENT_H__
#define __QHAL_BLE_CLIENT_H__

#include "qhal_types.h"
#include "qhal_ble_base.h"

#ifdef __cplusplus
extern "C"
{
#endif

    /**
     * @brief BLE scan parameters structure
     */
    typedef struct
    {
        quint8_t filter_en;   /**< Filter enable flag (1: enabled, 0: disabled) */
        quint8_t channel_map; /**< Channel map (bitmask: bit0=channel 37, bit1=channel 38, bit2=channel 39) */
        quint16_t interval;   /**< Scan interval in 0.625ms units (valid range: 0x0004 to 0x4000) */
        quint16_t window;     /**< Scan window in 0.625ms units (valid range: 0x0004 to 0x4000, must be <= interval) */
    } Qhal_ble_scanParam_t;

    /**
     * @brief Start BLE scanning
     * @param[in] actv_idx Active index for the scanning operation
     * @param[in] scan_param Pointer to scan parameters structure
     * @return OPRT_OK on success, otherwise an error code (refer to qhal_errorCode.h)
     * @note This function initiates BLE scanning with the specified parameters
     * @note LTE_AT(optional)
     * @note LTE_Open(optional)
     * @note WIFI_HEX(optional)
     * @note WIFI_Open(optional)
     * @note BLE_HEX(optional)
     * @note BLE_Open(optional)
    *
    * @par Platform Adaptation Example
    * @code{.c}
    * static void app_qhal_ble_scanstart_example(void)
    * {
    *     quint8_t actv_idx = 0;
    *     Qhal_ble_scanParam_t scan_param_obj = {0};
    *     scan_param_obj.filter_en = 0;
    *     scan_param_obj.channel_map = 0x07;
    *     scan_param_obj.interval = 0x20;
    *     scan_param_obj.window = 0x10;
    *     oprt_ret ret = Qhal_ble_scanStart(actv_idx, &scan_param_obj);
    *     Qhal_log_output("Qhal_ble_scanStart ret=%d\n", ret);
    * }
    * @endcode
     */
    oprt_ret Qhal_ble_scanStart(quint8_t actv_idx, Qhal_ble_scanParam_t *scan_param);

    /**
     * @brief Stop BLE scanning
     * @param[in] actv_idx Active index of the scanning operation to stop
     * @return OPRT_OK on success, otherwise an error code (refer to qhal_errorCode.h)
     * @note This function stops an ongoing BLE scanning operation
     * @note LTE_AT(optional)
     * @note LTE_Open(optional)
     * @note WIFI_HEX(optional)
     * @note WIFI_Open(optional)
     * @note BLE_HEX(optional)
     * @note BLE_Open(optional)
    *
    * @par Platform Adaptation Example
    * @code{.c}
    * static void app_qhal_ble_scanstop_example(void)
    * {
    *     quint8_t actv_idx = 0;
    *     oprt_ret ret = Qhal_ble_scanStop(actv_idx);
    *     Qhal_log_output("Qhal_ble_scanStop ret=%d\n", ret);
    * }
    * @endcode
     */
    oprt_ret Qhal_ble_scanStop(quint8_t actv_idx);

    /**
     * @brief Create BLE connection
     * @param[in] actv_idx Active index for the connection
     * @param[in] con_interval Connection interval in 1.25ms units
     * @param[in] con_latency Connection latency (number of connection events)
     * @param[in] sup_to Supervision timeout in 10ms units
     * @return OPRT_OK on success, otherwise an error code (refer to qhal_errorCode.h)
     * @note This function configures connection parameters before establishing a connection
     * @note LTE_AT(optional)
     * @note LTE_Open(optional)
     * @note WIFI_HEX(optional)
     * @note WIFI_Open(optional)
     * @note BLE_HEX(optional)
     * @note BLE_Open(optional)
    *
    * @par Platform Adaptation Example
    * @code{.c}
    * static void app_qhal_ble_createconn_example(void)
    * {
    *     quint8_t actv_idx = 0;
    *     quint16_t con_interval = 24;
    *     quint16_t con_latency = 0;
    *     quint16_t sup_to = 500;
    *     oprt_ret ret = Qhal_ble_createConn(actv_idx, con_interval, con_latency, sup_to);
    *     Qhal_log_output("Qhal_ble_createConn ret=%d\n", ret);
    * }
    * @endcode
     */
    oprt_ret Qhal_ble_createConn(quint8_t actv_idx, quint16_t con_interval, quint16_t con_latency, quint16_t sup_to);

    /**
     * @brief Set device address for connection
     * @param[in] actv_idx Active index for the connection
     * @param[in] bdaddr Pointer to BLE device address (6 bytes)
     * @param[in] addr_type Address type (0: public, 1: random)
     * @return OPRT_OK on success, otherwise an error code (refer to qhal_errorCode.h)
     * @note This function sets the target device address before initiating a connection
     * @note LTE_AT(optional)
     * @note LTE_Open(optional)
     * @note WIFI_HEX(optional)
     * @note WIFI_Open(optional)
     * @note BLE_HEX(optional)
     * @note BLE_Open(optional)
    *
    * @par Platform Adaptation Example
    * @code{.c}
    * static void app_qhal_ble_setconnectdevaddr_example(void)
    * {
    *     quint8_t actv_idx = 0;
    *     quint8_t bdaddr_obj[6] = {0x12, 0x34, 0x56, 0x78, 0x9A, 0xBC};
    *     quint8_t * bdaddr = bdaddr_obj;
    *     quint8_t addr_type = 0;
    *     oprt_ret ret = Qhal_ble_setConnectDevAddr(actv_idx, bdaddr, addr_type);
    *     Qhal_log_output("Qhal_ble_setConnectDevAddr ret=%d\n", ret);
    * }
    * @endcode
     */
    oprt_ret Qhal_ble_setConnectDevAddr(quint8_t actv_idx, quint8_t *bdaddr, quint8_t addr_type);

    /**
     * @brief Start BLE connection procedure
     * @param[in] actv_idx Active index for the connection to start
     * @return OPRT_OK on success, otherwise an error code (refer to qhal_errorCode.h)
     * @note This function initiates the connection process to a previously configured device
     * @note LTE_AT(optional)
     * @note LTE_Open(optional)
     * @note WIFI_HEX(optional)
     * @note WIFI_Open(optional)
     * @note BLE_HEX(optional)
     * @note BLE_Open(optional)
    *
    * @par Platform Adaptation Example
    * @code{.c}
    * static void app_qhal_ble_startconn_example(void)
    * {
    *     quint8_t actv_idx = 0;
    *     oprt_ret ret = Qhal_ble_startConn(actv_idx);
    *     Qhal_log_output("Qhal_ble_startConn ret=%d\n", ret);
    * }
    * @endcode
     */
    oprt_ret Qhal_ble_startConn(quint8_t actv_idx);

    /**
     * @brief Stop BLE connection procedure
     * @param[in] actv_idx Active index for the connection to stop
     * @return OPRT_OK on success, otherwise an error code (refer to qhal_errorCode.h)
     * @note This function cancels an ongoing connection attempt
     * @note LTE_AT(optional)
     * @note LTE_Open(optional)
     * @note WIFI_HEX(optional)
     * @note WIFI_Open(optional)
     * @note BLE_HEX(required)
     * @note BLE_Open(required)
    *
    * @par Platform Adaptation Example
    * @code{.c}
    * static void app_qhal_ble_stopconn_example(void)
    * {
    *     quint8_t actv_idx = 0;
    *     oprt_ret ret = Qhal_ble_stopConn(actv_idx);
    *     Qhal_log_output("Qhal_ble_stopConn ret=%d\n", ret);
    * }
    * @endcode
     */
    oprt_ret Qhal_ble_stopConn(quint8_t actv_idx);

    /**
     * @brief Set GATT MTU size
     * @param[in] conn_idx Connection index
     * @param[in] mtu_size MTU size in bytes (valid range: 23-517)
     * @return OPRT_OK on success, otherwise an error code (refer to qhal_errorCode.h)
     * @note This function sets the Maximum Transmission Unit size for GATT transactions
     * @note LTE_AT(optional)
     * @note LTE_Open(optional)
     * @note WIFI_HEX(optional)
     * @note WIFI_Open(optional)
     * @note BLE_HEX(optional)
     * @note BLE_Open(optional)
    *
    * @par Platform Adaptation Example
    * @code{.c}
    * static void app_qhal_ble_gattmtuset_example(void)
    * {
    *     quint8_t conn_idx = 0;
    *     quint16_t mtu_size = 247;
    *     oprt_ret ret = Qhal_ble_gattMtuSet(conn_idx, mtu_size);
    *     Qhal_log_output("Qhal_ble_gattMtuSet ret=%d\n", ret);
    * }
    * @endcode
     */
    oprt_ret Qhal_ble_gattMtuSet(quint8_t conn_idx, quint16_t mtu_size);

    /**
     * @brief Disconnect GATT client connection
     * @param[in] conn_idx Connection index to disconnect
     * @param[in] reason Disconnection reason code
     * @return OPRT_OK on success, otherwise an error code (refer to qhal_errorCode.h)
     * @note This function terminates an established BLE connection with the specified reason
     * @note LTE_AT(optional)
     * @note LTE_Open(optional)
     * @note WIFI_HEX(optional)
     * @note WIFI_Open(optional)
     * @note BLE_HEX(required)
     * @note BLE_Open(required)
    *
    * @par Platform Adaptation Example
    * @code{.c}
    * static void app_qhal_ble_gattcdisconnect_example(void)
    * {
    *     quint8_t conn_idx = 0;
    *     quint8_t reason = 0x13;
    *     oprt_ret ret = Qhal_ble_gattcDisconnect(conn_idx, reason);
    *     Qhal_log_output("Qhal_ble_gattcDisconnect ret=%d\n", ret);
    * }
    * @endcode
     */
    oprt_ret Qhal_ble_gattcDisconnect(quint8_t conn_idx, quint8_t reason);

    /**
     * @brief Read service data from GATT server by attribute handle
     * @param[in] conn_idx Connection index
     * @param[in] handle Attribute handle to read from
     * @return OPRT_OK on success, otherwise an error code (refer to qhal_errorCode.h)
     * @note This function requests to read data from a specific attribute on the GATT server
     * @note LTE_AT(optional)
     * @note LTE_Open(optional)
     * @note WIFI_HEX(optional)
     * @note WIFI_Open(optional)
     * @note BLE_HEX(optional)
     * @note BLE_Open(optional)
    *
    * @par Platform Adaptation Example
    * @code{.c}
    * static void app_qhal_ble_gattcreadservicedatareq_example(void)
    * {
    *     quint8_t conn_idx = 0;
    *     quint16_t handle = 0x0025;
    *     oprt_ret ret = Qhal_ble_gattcReadServiceDataReq(conn_idx, handle);
    *     Qhal_log_output("Qhal_ble_gattcReadServiceDataReq ret=%d\n", ret);
    * }
    * @endcode
     */
    oprt_ret Qhal_ble_gattcReadServiceDataReq(quint8_t conn_idx, quint16_t handle);

    /**
     * @brief Write service data to GATT server
     * @param[in] conn_idx Connection index
     * @param[in] handle Attribute handle to write to
     * @param[in] data_len Length of data to write in bytes
     * @param[in] data Pointer to data to write
     * @return OPRT_OK on success, otherwise an error code (refer to qhal_errorCode.h)
     * @note This function writes data to a specific attribute on the GATT server
     * @note LTE_AT(optional)
     * @note LTE_Open(optional)
     * @note WIFI_HEX(optional)
     * @note WIFI_Open(optional)
     * @note BLE_HEX(optional)
     * @note BLE_Open(optional)
    *
    * @par Platform Adaptation Example
    * @code{.c}
    * static void app_qhal_ble_gattcwriteservicedatareq_example(void)
    * {
    *     quint8_t conn_idx = 0;
    *     quint16_t handle = 0x0025;
    *     quint16_t data_len = sizeof(data_buf);
    *     quint8_t data_buf[16] = {0};
    *     oprt_ret ret = Qhal_ble_gattcWriteServiceDataReq(conn_idx, handle, data_len, data_buf);
    *     Qhal_log_output("Qhal_ble_gattcWriteServiceDataReq ret=%d\n", ret);
    * }
    * @endcode
     */
    oprt_ret Qhal_ble_gattcWriteServiceDataReq(quint8_t conn_idx, quint16_t handle, quint16_t data_len, quint8_t *data);

#ifdef __cplusplus
}
#endif

#endif /* __QHAL_BLE_CLIENT_H__ */
