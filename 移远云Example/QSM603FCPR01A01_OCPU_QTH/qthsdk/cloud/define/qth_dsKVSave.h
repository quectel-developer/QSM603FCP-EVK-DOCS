/**
 * @file qth_dsKVSave.h
 * @version 0.0.1
 * @date 2024.01.01
 * @brief Configuration storage key-value pair ID definitions and persistence API
 * @copyright Copyright (c) 2024 Quectel Wireless Solutions Co., Ltd. All rights reserved.
 */
#ifndef __QTH_CONFIG_SAVE_H__
#define __QTH_CONFIG_SAVE_H__

#include "quos_dsKV.h"

#ifdef __cplusplus
extern "C"
{
#endif

/** @brief Default log level for configuration save module */
#ifndef LQTH_CFGSV
#define LQTH_CFGSV  LL_DBG
#endif

/**
 * @brief Key-value store ID enumeration for device configuration persistence
 */
enum {
    QIOT_DSKV_ID_CONNMODE       = 0x00, /*!< Connection mode setting */
    QIOT_DSKV_ID_SERVERURL      = 0x02, /*!< Server URL string */
    QIOT_DSKV_ID_PK             = 0x04, /*!< Product key */
    QIOT_DSKV_ID_PS             = 0x05, /*!< Product secret */
    QIOT_DSKV_ID_CONTEXT        = 0x06, /*!< Device connection context */
    QIOT_DSKV_ID_SERVERIP       = 0x07, /*!< Server IP address */
    QIOT_DSKV_ID_HEXBUANDPRODINDEX = 0x0D, /*!< HEX bind and product index */
    QIOT_DSKV_ID_DK             = 0x0F, /*!< Device key */
    QIOT_DSKV_ID_DS             = 0x10, /*!< Device secret */
    QIOT_DSKV_ID_LIFETIME       = 0x11, /*!< Device connection lifetime */
    QIOT_DSKV_ID_MCU_VER_LIST   = 0x12, /*!< MCU version list */
    QIOT_DSKV_ID_PSK_SECRET     = 0x13, /*!< PSK secret key */
    QIOT_DSKV_ID_SESSION_FLAG   = 0x14, /*!< Session state flag */
    QIOT_DSKV_ID_DEVBIND_SECRET = 0x15, /*!< Device binding secret */
    QIOT_DSKV_ID_DEVBIND_ISUP   = 0x16, /*!< Device binding upload status flag */
    QIOT_DSKV_ID_RESETFLAG      = 0x17, /*!< Device reset flag */
    QIOT_DSKV_ID_WIFI_SSID      = 0x18, /*!< WiFi SSID */
    QIOT_DSKV_ID_WIFI_PWD       = 0x19, /*!< WiFi password */
    QIOT_DSKV_ID_TXID           = 0x1A, /*!< CoAP transaction ID */
    QIOT_DSKV_ID_AUTHTYPE       = 0x1D, /*!< Device authentication type */
    QIOT_DSKV_ID_PSK_ID         = 0x1F, /*!< PSK identity */
    QIOT_DSKV_ID_PRO_USER_TYPE  = 0x21, /*!< Product user type */
    QIOT_DSKV_ID_WIFI_ENABLE    = 0x22, /*!< WiFi enable flag */
    QIOT_DSKV_ID_WIFI_TIMEOUT   = 0x23, /*!< WiFi connection timeout (seconds) */
    QIOT_DSKV_ID_DEVBIND_CODE   = 0x24, /*!< Device binding verification code */
    QIOT_DSKV_ID_COMPONENT_NUM  = 0x30, /*!< OTA component count */
    QIOT_DSKV_ID_TARGETVERSION  = 0x31, /*!< OTA target firmware version */
    QIOT_DSKV_ID_COMPONENT_TYPE = 0x32, /*!< OTA component type */
    QIOT_DSKV_ID_CURRENT_STATUS = 0x33, /*!< OTA current upgrade status */
    QIOT_DSKV_ID_DEVBIND_CODES  = 0x34, /*!< Device binding codes list */
    QIOT_DSKV_ID_TIMEZONE       = 0x35, /*!< Device timezone setting */
    QIOT_DSKV_ID_BLEINLOWPOWER  = 0x36, /*!< BLE low-power mode enable flag */
    QIOT_DSKV_ID_BLELPPARAM     = 0x37, /*!< BLE low-power parameters */
    QIOT_DSKV_ID_BLECUSTADVDATA = 0x38, /*!< BLE custom advertising data */
    QIOT_DSKV_ID_TIMINGLIST     = 0x39, /*!< Timing task list */
    QIOT_DSKV_ID_CNTDWNLIST     = 0x3A, /*!< Countdown task list */
    QIOT_DSKV_ID_TIMINGINITFLAG = 0x3B, /*!< Timing list initialization flag */
    QIOT_DSKV_ID_HIDINFO        = 0x3C, /*!< HID (Human Interface Device) information */
    QIOT_DSKV_ID_EXTERA_MESS    = 0x40, /*!< Extra message storage */
    QIOT_DSKV_ID_NETCAP         = 0x41, /*!< Network capability */
    QIOT_DSKV_ID_DEVBIND_SETSECRET = 0x42, /*!< Device binding set secret */
    QIOT_DSKV_ID_BUSINESS_DATA  = 0x44, /*!< Device business data id*/
    QIOT_DSKV_ID_RECVISBUF      = 0x50, /*!< Receive buffer flag */
    QIOT_DSKV_ID_DATAFORMAT     = 0x51, /*!< Data format setting */
    QIOT_DSKV_ID_NETMGR_ETH_PDPCID     = 0xD9, /*!< Ethernet PDP context ID */
    QIOT_DSKV_ID_NETMGR_LTE_PDPCID     = 0xDA, /*!< LTE PDP context ID */
    QIOT_DSKV_ID_NETMGR_WIFI_PDPCID    = 0xDB, /*!< WiFi PDP context ID */
    QIOT_DSKV_ID_RLOG_INVT      = 0xE0, /*!< Remote log interval */
    QIOT_DSKV_ID_RLOG_LEVEL     = 0xE1, /*!< Remote log level */
    QIOT_DSKV_ID_RLOG_INTERVAL  = 0xE2, /*!< Remote log upload interval */
    QIOT_DSKV_ID_RLOG_RESTARTNUM = 0xE3, /*!< Remote log restart count */
    QIOT_DSKV_ID_RLOG_REPCTX    = 0xE4, /*!< Remote log report context */
    QIOT_DSKV_ID_RLOG_FILE      = 0xE5, /*!< Remote log file name */
    QIOT_DSKV_ID_LOGPASSREPORT_TIME = 0xE6, /*!< Log pass-report window remaining seconds */
    QIOT_DSKV_ID_BS_AI_WS       = 0xE7, /*!< Bootstrap AI-WS address string (65B); G-01: E6 occupied by LOGPASSREPORT, shifted to E7~EA */
    QIOT_DSKV_ID_BS_MANUAL_FLAG = 0xE8, /*!< Bootstrap manual-source bitmap (2B) */
    QIOT_DSKV_ID_BS_MCC_STATE   = 0xE9, /*!< Bootstrap apiMcc/lastMcc dual field (4B) */
    QIOT_DSKV_ID_BS_HOST        = 0xEA, /*!< Bootstrap server host:port string (81B) */
    QIOT_DSKV_ID_WIFI_MCC       = 0xF9, /*!< WiFi MCC (Mobile Country Code) */
    QIOT_DSKV_ID_NONE           = 0xFF, /*!< Invalid / placeholder ID */
};

/** @brief Primary SDK configuration file name */
#ifndef CONFIG_BUILD_SDK_FILENAMEA
#define CONFIG_BUILD_SDK_FILENAMEA "qiot_config.ini"
#endif
/** @brief Backup SDK configuration file name */
#ifndef CONFIG_BUILD_SDK_FILENAMEB
#define CONFIG_BUILD_SDK_FILENAMEB "qiot_config_BAK.ini"
#endif
/** @brief Configuration file data integrity mask value */
#define QTH_CONFIGSAVE_MASK      0x56473830

/**
 * @brief Write callback for configuration file persistence
 * @param[in] filename  Target configuration file path
 * @param[in] offset    Byte offset in the file to write from
 * @param[in] writeBuf  Buffer containing data to write
 * @param[in] writeLen  Number of bytes to write
 * @return Number of bytes actually written
 */
quint32_t Quos_configWriteCb(const char *filename, quint32_t offset, const quint8_t *writeBuf, quint32_t writeLen);

/**
 * @brief Read callback for configuration file persistence
 * @param[in]  filename Target configuration file path
 * @param[in]  offset   Byte offset in the file to read from
 * @param[out] readBuf  Buffer to store read data
 * @param[in]  readLen  Number of bytes to read
 * @return Number of bytes actually read
 */
quint32_t Quos_configReadCb(const char *filename, quint32_t offset, quint8_t *readBuf, quint32_t readLen);

#ifdef __cplusplus
}
#endif

#endif
