/**
 * @file qth_dmpMgr.h
 * @version 0.0.1
 * @date 2023.03.21
 * @brief The implements of device management functions
 * @copyright Copyright 2022-2023 Quectel Inc. All Rights Reserved.
 */

#ifndef __QTH_DMPMGR_H__
#define __QTH_DMPMGR_H__

#include "qhal_types.h"

#ifdef __cplusplus
extern "C"
{
#endif

    /** @defgroup QTH_DEVMGR_API Device Management API Functions
     *  @{ */

    /**
     * @brief Device property IDs
     *
     * This enumeration defines various device property IDs used for device management
     * and communication with the DMP server.
     */
    enum
    {
        QTH_DPID_DEV_DNS = 1,                   /*!< DNS information */
        QTH_DPID_DEV_DOMAIN = 2,                /*!< DNS domain name */
        QTH_DPID_DEV_IP = 3,                    /*!< IP address of the DNS */
        QTH_DPID_DEV_PORT = 4,                  /*!< Port number of the DNS */
        QTH_DPID_DEV_SECRET = 5,                /*!< Secret key of the device */
        QTH_DPID_DEV_SESSIONKEY = 6,            /*!< Session key of the device */
        QTH_DPID_DEV_PK = 7,                    /*!< Product key */
        QTH_DPID_DEV_PS = 8,                    /*!< Product secret */
        QTH_DPID_DEV_REAUTH = 9,                /*!< Authentication identifier */
        QTH_DPID_DEV_NEW_SECRET = 10,           /*!< New secret key of the device */
        QTH_DPID_DEV_BIND_CODE = 11,            /*!< Device binding information bindcode report */
        QTH_DPID_ENCRYPT_DS = 12,               /*!< Device secret encrypted with AES */
        QTH_DPID_ENCRYPT_PS = 13,               /*!< Product secret encrypted with AES */
        QTH_DPID_ENCRYPT_DS_NEW = 14,           /*!< New device secret encrypted with AES */
        QTH_DPID_DEV_BIND_SECRET = 15,          /*!< Device binding information bindsecret report */
        QTH_DPID_DEV_RESET = 20,                /*!< Device reset command */
        QTH_DPID_DEV_RESET_RESULT = 21,         /*!< The reset result of the device with one machine and one password, 0 indicates success */
        QTH_DPID_DEV_LOG_REPORT_TIME = 22,      /*!< Log pass-report window (log_time) for 0x00B4: 0=stop, >0=report seconds */
        QTH_DPID_DEV_BIND_RESULT = 24,          /*!< Device binding information report result */
        QTH_DPID_DEV_TIME_ZONE_OFFSET = 24,     /*!< Time zone offset for 0x00B4, e.g. +08:00 */
        QTH_DPID_DEV_RESET_NETWORK = 35,        /*!< Device is removed and re-enters network configuration mode */
        QTH_DPID_DEV_RESET_CREDENTIAL = 36,     /*!< Device credential reset command */
        QTH_DPID_DEV_TIME_ZONE_ID = 36,         /*!< Time zone id for 0x00B4, e.g. Asia/Shanghai */
        QTH_DPID_DEV_BUSI_DATA_ID = 38,         /*!< Device business data command */
        QTH_DPID_DEV_CFG_RESET_NETWORK = 39,    /*!< Device reset-network command for 0x00B4 */
        QTH_DPID_DEV_CFG_RESET_CREDENTIAL = 40, /*!< Device reset-credential field for 0x00B4/0x00B7 */
    };

    /**
     * @brief Initialize the device management module
     *
     * This function initializes the device management module, preparing it for operation.
     * It must be called before any device management operations.
     *
     * @return Operation result
     * @retval OPRT_OK Initialization successful
     * @retval Other values Initialization failed, returns corresponding error code
     */
    oprt_ret Qth_dmpMgrInit(void);

    /**
     * @brief Decrypt and extract device key
     *
     * This function decrypts encrypted data to extract the device key.
     *
     * @param[in] ps Product secret
     * @param[in] encryData Encrypted data
     * @param[in] len Length of encrypted data
     * @return Decrypted device key
     * @note The memory of the return value is allocated by malloc, remember to free the memory after use
     */
    char *Qth_dmpMgrDecodeDsInfo(const char *ps, const quint8_t *encryData, quint32_t len);

    /** @} */

#ifdef __cplusplus
}
#endif

#endif /* __QTH_DMPMGR_H__ */