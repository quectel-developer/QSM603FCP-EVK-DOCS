/**
 * @file qth_wifiMgr.h
 * @brief WiFi Protocol Manager Header File
 * @version 0.0.1
 * @date 2025.11.11
 *
 * This file defines the interface for WiFi protocol management, including connection
 * notification types, error codes, and initialization functions.
 */
#ifndef __QTH_WIFIMGR_H__
#define __QTH_WIFIMGR_H__

#include "qhal_types.h"

#ifdef __cplusplus
extern "C"
{
#endif

    /**
     * @brief Device connection notification types
     *
     * Enumeration of notification types indicating different stages of device connection process
     */
    enum
    {
        QTH_DEV_CONN_NOTIFY_AP_SCANN = 0x10,    /**< Scanning for WiFi access points */
        QTH_DEV_CONN_NOTIFY_ROUTE = 0x20,       /**< Connecting to WiFi router */
        QTH_DEV_CONN_NOTIFY_CLOUD_AUTH = 0x30,  /**< Authenticating with cloud platform */
        QTH_DEV_CONN_NOTIFY_CLOUD_LOGIN = 0x40, /**< Logging into cloud platform */
        QTH_DEV_CONN_NOTIFY_CLOUD_REST = 0x50,  /**< Resetting cloud platform connection */
        QTH_DEV_CONN_NOTIFY_CLOUD_BIND = 0x60,  /**< Binding to cloud platform */
        QTH_DEV_CONN_NOTIFY_SUCCESS = 0xFFFE,   /**< Connection process successful */
        QTH_DEV_CONN_NOTIFY_FAIL = 0xFFFF,      /**< Connection process failed */
    };

    /**
     * @brief Device connection error codes
     *
     * Enumeration of error codes indicating specific failure reasons during device connection process
     */
    enum
    {
        QTH_DEV_CONN_ERR_SCAN_NO_AP = 0x0001,    /**< Unable to scan for specified router */
        QTH_DEV_CONN_ERR_AP_UNKNOWN = 0x0101,    /**< WiFi connection failed (unknown reason) */
        QTH_DEV_CONN_ERR_BEACON_LOST = 0x0102,   /**< WiFi connection BEACON lost */
        QTH_DEV_CONN_ERR_PASSWORD = 0x0103,      /**< WiFi connection password incorrect */
        QTH_DEV_CONN_ERR_NO_AP = 0x0104,         /**< WiFi connection AP not found */
        QTH_DEV_CONN_ERR_AP_AUTH = 0x0105,       /**< WiFi connection authentication failed */
        QTH_DEV_CONN_ERR_DHCP_FAIL = 0x0106,     /**< WiFi connection DHCP failed */
        QTH_DEV_CONN_ERR_ASSOC_FULL = 0x0107,    /**< WiFi connection ASSOC full */
        QTH_DEV_CONN_ERR_ASSOC_FAIL = 0x0108,    /**< WiFi connection ASSOC failed */
        QTH_DEV_CONN_ERR_INTERNET_FAIL = 0x0109, /**< WiFi connection internet connectivity failed */
        QTH_DEV_CONN_ERR_TIMEOUT = 0x010A,       /**< WiFi connection timeout */
        QTH_DEV_CONN_ERR_CLOUD_GEN = 0x0201,     /**< General cloud connection error */
        QTH_DEV_CONN_ERR_CLOUD_PARAM = 0x0202,   /**< Invalid parameters for cloud connection */
        QTH_DEV_CONN_ERR_CLOUD_MEM = 0x0203,     /**< Memory allocation failure for cloud connection */
        QTH_DEV_CONN_ERR_CLOUD_CFG = 0x0204,     /**< Failed to get configuration for cloud connection */
        QTH_DEV_CONN_ERR_CLOUD_AUTH = 0x0205,    /**< Device not authenticated for cloud connection */
        QTH_DEV_CONN_ERR_CLOUD_FAIL = 0x0206,    /**< Device connection to cloud failed */
        QTH_DEV_CONN_ERR_CLOUD_RESET = 0x0207,   /**< Device reset for cloud connection failed */
        QTH_DEV_CONN_ERR_CLOUD_REMOVE = 0x0208,  /**< Device removal from cloud connection failed */
        QTH_DEV_CONN_ERR_CLOUD_DS = 0x0209,      /**< Device reset exception (device received a new device key) */
        QTH_DEV_CONN_ERR_BIND_INVALID = 0x0301,  /**< Binding platform returned binding_code invalid */
        QTH_DEV_CONN_ERR_BIND_MEM = 0x0302,      /**< Memory allocation failure causing binding_code report failure */
        QTH_DEV_CONN_ERR_BIND_TIMEOUT = 0x0303,  /**< Binding_code report timeout and still not bound */
        // QTH_DEV_CONN_ERR_MQTT = 0x4xxx,       //cloud platform connection error, 4xxx corresponds to QUOS_MQTT errorCode
    };

    /**
     * @brief Initialize WiFi protocol
     *
     * Initializes the WiFi protocol module, setting up necessary resources and configurations
     * for WiFi communication and cloud connectivity.
     *
     * @return Operation result
     * @retval OPRT_OK Success
     * @retval Other error codes if initialization fails
     */
    oprt_ret Qth_wifiMgrInit(void);

    /**
     * @brief Check if network reset is allowed
     *
     * This function checks whether the device is allowed to reset its network configuration
     * based on the provided reset credential and its length.
     *
     * @param reset_credential Pointer to the reset credential data
     * @param reset_credentialLen Length of the reset credential data
     * @return TRUE if network reset is allowed, FALSE otherwise
     */
    qbool Qth_wifiMgrIsAllowReset(quint8_t *reset_credential, quint32_t reset_credentialLen);

#ifdef __cplusplus
}
#endif

#endif /* __QTH_WIFIMGR_H__ */
