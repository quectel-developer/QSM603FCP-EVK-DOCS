/**
 * @file qth_bleAdpt.h
 * @brief BLE Adapter Header File
 * 
 * This file contains declarations and definitions related to the BLE (Bluetooth Low Energy)
 * Adapter component of the QTH SDK, which provides interfaces for BLE communication,
 * data transmission, and device management.
 * 
 * @version 0.0.1
 * @date 2025.11.11
 */
#ifndef __QTH_BLEADPT_H__
#define __QTH_BLEADPT_H__

#include "qhal_types.h"
#include "qhal_ble_server.h"

#ifdef __cplusplus
extern "C"
{
#endif

    /**
     * @brief BLE notification send complete callback function type
     * 
     * This callback is invoked when a BLE transmission is completed.
     * 
     * @param conn_idx Connection index
     * @param len Length of data in bytes
     * @param buf Pointer to data buffer
     * @param att_idx Attribute index
     * @return oprt_ret Operation result code
     *         - OPRT_OK: Callback handling successful
     *         - Other error codes: Callback handling failed
     */
    typedef oprt_ret (*Qth_bleAdptSendCb_f)(quint8_t conn_idx, quint32_t len, const quint8_t *buf, quint16_t att_idx);

    /**
     * @brief BLE disconnection callback function type
     * 
     * This callback is invoked when a BLE connection is disconnected.
     * 
     * @param conn_idx Connection index
     * @return oprt_ret Operation result code
     *         - OPRT_OK: Callback handling successful
     *         - Other error codes: Callback handling failed
     */
    typedef oprt_ret (*Qth_bleAdptDisCb_f)(quint8_t conn_idx);

        /**
     * @brief Callback function type for getting BLE RSSI
     *
     * This callback function is used to retrieve the received signal strength
     * indicator (RSSI) of the current BLE connection.
     *
     * @param[in,out] rssi Pointer to store RSSI value
     * @return OPRT_OK on success, otherwise an error code
     */
    typedef oprt_ret (*Qth_bleAdptGetRssiCb_f)(qint8_t *rssi);

    /**
     * @brief BLE attribute index enumeration
     * 
     * This enumeration defines the indices of BLE attributes in the GATT database.
     */
    typedef enum
    {
        QTH_BLE_IDX_SVC = 0,          /**< Service index */
        QTH_BLE_IDX_CTRL_CHAR,        /**< Control characteristic index */
        QTH_BLE_IDX_CTRL_VALUE,       /**< Control value index */
        QTH_BLE_IDX_CTRL_NTF_CFG,     /**< Control notification configuration index */
        QTH_BLE_IDX_MAX,              /**< Maximum index value */
    } Qth_bleAdpt_attIdx_e;

    /**
     * @brief BLE attribute permission enumeration
     * 
     * This enumeration defines the permission flags for BLE attributes.
     */
    typedef enum
    {
        QTH_BLE_PERM_READ = (1 << 0),           /**< Read permission */
        QTH_BLE_PERM_WRITE = (1 << 1),          /**< Write permission */
        QTH_BLE_PERM_IND = (1 << 2),            /**< Indicate permission */
        QTH_BLE_PERM_NTF = (1 << 3),            /**< Notify permission */
        QTH_BLE_PERM_WRITE_CMD = (1 << 4),      /**< Write command access */
        QTH_BLE_PERM_WRITE_REQ = (1 << 5),      /**< Write request access */
        QTH_BLE_PERM_SAVE_USERSPACE = (1 << 6), /**< Save in user space */
    } Qth_bleAdpt_perm_e;

    /**
     * @brief BLE attribute structure
     * 
     * This structure defines the properties of a BLE attribute in the GATT database.
     */
    typedef struct
    {
        quint8_t uuid[16];       /**< 128-bit UUID of the attribute */
        quint8_t uuidLen;        /**< Length of the UUID (16 or 128 bits) */
        Qth_bleAdpt_perm_e perm; /**< Attribute permissions bitmask */
        quint16_t maxSize;       /**< Maximum size of the attribute value in bytes */
    } Qth_bleAdpt_attr_t;

    /**
     * @brief BLE GATT database configuration structure
     * 
     * This structure defines the configuration of the BLE GATT database,
     * including service and attribute information.
     */
    typedef struct
    {
        quint8_t uuid[16];       /**< Service UUID (128-bit) */
        quint8_t uuidLen;        /**< Length of the UUID (16 or 128 bits) */
        Qth_bleAdpt_attr_t *att; /**< Pointer to attribute descriptors array */
        quint8_t count;          /**< Number of attributes in the database */
    } Qth_bleAdpt_dbCfg_t;

    /**
     * @brief BLE advertising parameters structure
     * 
     * This structure defines the BLE advertising parameters including advertising data
     * and scan response data.
     */
    typedef struct
    {
        quint8_t advData[31];  /**< Advertising data buffer */
        quint8_t advDataLen;   /**< Length of advertising data (0-31 bytes) */
        quint8_t respData[31]; /**< Scan response data buffer */
        quint8_t respDataLen;  /**< Length of scan response data (0-31 bytes) */
    } Qth_bleAdpt_adv_t;

    /**
     * @brief Get BLE GATT database configuration
     * 
     * This function retrieves the current BLE GATT database configuration.
     * 
     * @param dbCfg Output parameter for database configuration
     * @return oprt_ret Operation result code
     *         - OPRT_OK: Configuration retrieved successfully
     *         - Other error codes: Retrieval failed
     */
    oprt_ret Qth_bleAdptGetDbCfg(Qth_bleAdpt_dbCfg_t *dbCfg);

    /**
     * @brief Get BLE advertising parameters
     * 
     * This function retrieves the BLE advertising parameters based on the device status,
     * configuration mode, and binding status.
     * 
     * @param advParam Output parameter for advertising parameters
     * @return oprt_ret Operation result code
     *         - OPRT_OK: Advertising parameters retrieved successfully
     *         - Other error codes: Retrieval failed
     */
    oprt_ret Qth_bleAdptGetAdv(Qth_bleAdpt_adv_t *advParam);

    /**
     * @brief Set BLE connection status
     * 
     * This function sets the status of a BLE connection.
     * 
     * @param conn_idx Connection index
     * @param status Status code
     *         - OPRT_OK: connect success
     *         - Other error codes: connect failed
     * @return oprt_ret Operation result code
     *         - OPRT_OK: Status set successfully
     *         - Other error codes: Set failed
     */
    oprt_ret Qth_bleAdptSetStatus(quint8_t conn_idx, oprt_ret status);

    /**
     * @brief Receive BLE data
     * 
     * This function is used to receive data from a BLE connection.
     * 
     * @param conn_idx Connection index
     * @param attIdx Attribute index
     * @param data Pointer to data buffer for storing received data
     * @param len Length of received data in bytes
     * @return oprt_ret Operation result code
     *         - OPRT_OK: Data received successfully
     *         - Other error codes: Reception failed
     */
    oprt_ret Qth_bleAdptRecvData(quint8_t conn_idx, quint16_t attIdx, quint8_t *data, quint16_t len);

    /**
     * @brief Set BLE adapter binding mode
     *
     * This function enables or disables the binding mode of the BLE adapter.
     *
     * @param[in] enable QTRUE to enable binding mode, QFALSE to disable
     * @return OPRT_OK on success, otherwise an error code
     */
    oprt_ret Qth_bleAdptSetBindingMode(qbool enable);

     /**
     * @brief Register BLE callback functions
     * 
     * This function registers the callback functions for BLE notification, indication,
     * and disconnection events.
     * 
     * @param ntfCb Callback function for notification send completion
     * @param indCb Callback function for indication send completion
     * @param disCb Callback function for disconnection event
     * @param getRssiCb Callback function for getting BLE RSSI
     * @return oprt_ret Operation result code
     *         - OPRT_OK: Callback functions registered successfully
     *         - Other error codes: Registration failed
     */
    oprt_ret Qth_bleAdptSetCB(Qth_bleAdptSendCb_f sendCb, Qth_bleAdptDisCb_f disCb, Qth_bleAdptGetRssiCb_f getRssiCb);

    /**
     * @brief Get the device status byte used in BLE advertising data
     * 
     * This function retrieves the device status byte. The returned byte uses
     * bit2 for provisioning or binding availability, bit4 for BLE binding
     * availability, and bit5 for BLE WiFi provisioning availability.
     * 
     * @return Device status byte
     *         - bit2: Set when WiFi provisioning or BLE binding is unavailable
     *         - bit4: Set when BLE binding is available
     *         - bit5: Set when BLE WiFi provisioning is unavailable
     */
    quint8_t Qth_bleAdptGetStatus(void);

    /**
     * @brief Get combined device flags for BLE advertising / LAN discovery
     *
     * Low byte  = device capability flags (WAN/LAN/BLE)
     * High byte = DK-related extended flags (padding, endpoint type, case)
     * DK is read internally via Qth_configGetDeviceInfo.
     *
     * Low byte:
     *   bit0: WAN remote communication capability
     *   bit1: WiFi LAN near-field communication capability
     *   bit2: BLE near-field communication capability
     * High byte:
     *   bit0: DK was padded with one '0' before hex encoding
     *   bits1~3: Cloud endpoint type (1=tcp, 2=tcp_psk, 3=tls, 4=cer, 5=udp, 6=udp_psk)
     *   bit4: DK hex decoding uses uppercase letters for A~F
     *
     * @return Combined flags ((flags[1] << 8) | flags[0])
     */
    quint16_t Qth_bleAdptGetFlags(void);

#ifdef __cplusplus
}
#endif

#endif /* __QTH_BLEADPT_H__ */
