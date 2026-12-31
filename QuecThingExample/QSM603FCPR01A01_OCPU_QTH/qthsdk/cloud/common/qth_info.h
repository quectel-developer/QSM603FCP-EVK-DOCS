/**
 * @file qth_dmpInfo.h
 * @version 0.0.1
 * @date 2023.03.21
 * @brief The implements of device information management
 * @copyright Copyright 2022-2023 Quectel Inc. All Rights Reserved.
 */

#ifndef __QTH_INFO_H__
#define __QTH_INFO_H__

#include "qhal_types.h"

#ifdef __cplusplus
extern "C"
{
#endif

    enum
    {
        QTH_DPID_STATUS_BATTERY = 1,   /* Battery power (percentage) */
        QTH_DPID_STATUS_VOLTAGE = 2,   /* Voltage (V) */
        QTH_DPID_STATUS_SIGNAL = 3,    /* RSSI */
        QTH_DPID_STATUS_FLASHFREE = 4, /* Available space (byte) */
#if (1 == CONFIG_CLOUD_ENABLE_LTE)
        QTH_DPID_STATUS_RSRP = 5, /* RSRP */
        QTH_DPID_STATUS_RSRQ = 6, /* LTE RSRQ */
        QTH_DPID_STATUS_SNR = 7,  /* SNR */
#endif                            /* CONFIG_CLOUD_ENABLE_LTE */
#if (1 == CONFIG_CLOUD_ENABLE_WIFI_SWITCH)
        QTH_DPID_STATUS_ROUTER_SSID = 8,             /* router ssid */
        QTH_DPID_STATUS_SUPPOR_ONLINE_WIFI_SCAN = 9, /* support online wifi scan (bool) */
        QTH_DPID_STATUS_IS_SWITCHING_WIFI = 10,      /* is switching wifi (bool)*/
#endif
        QTH_DPID_STATUS_MAX,
    };

    enum
    {
        QTH_DPID_INFO_MODEL_TYPE = 1, /* Module model */
        QTH_DPID_INFO_MODEL_VER = 2,  /* Module firmware version */
        QTH_DPID_INFO_MCU_VER = 3,    /* MCU version */
#if (1 == CONFIG_CLOUD_ENABLE_LTE)
        QTH_DPID_INFO_CELLID = 4,        /* Cell ID */
        QTH_DPID_INFO_ICCID = 5,         /* ICCID */
        QTH_DPID_INFO_MCC = 6,           /* MCC */
        QTH_DPID_INFO_MNC = 7,           /* MNC */
        QTH_DPID_INFO_LAC = 8,           /* LAC */
        QTH_DPID_INFO_PHONE_NUM = 9,     /* Phone number */
        QTH_DPID_INFO_SIM_NUM = 10,      /* IMSI */
#endif                                   /* CONFIG_CLOUD_ENABLE_LTE */
        QTH_DPID_INFO_SDK_VER = 11,      /* QuecThing SDK version number*/
        QTH_DPID_INFO_LOC_SUPLIST = 12,  /* List of the supported positioning type */
        QTH_DPIO_INFO_DP_VER = 13,       /* Data protocol version */
        QTH_DPIO_INFO_CP_VER = 14,       /* Communication protocol version number */
        QTH_DPID_INFO_LOG_DURATION = 16, /* log reporting duration */
        QTH_DPID_INFO_LOG_LEVEL = 17,    /* log reporting level */
        QTH_DPIO_INFO_MODULE_ID = 18,    /* Module ID */
        QTH_DPIO_INFO_CAP_BITMASK = 19,  /* lan connection capability */
        QTH_DPIO_INFO_SN = 20,           /* Serial number */
        QTH_DPIO_INFO_COMP_VER = 21,     /* Component versions */
        QTH_DPIO_INFO_CAP_SET = 22,      /* Capability set */
        QTH_DPID_INFO_MAX,
    };

    /**
     * @brief Get device information
     *
     * This function retrieves specified device information data from the device.
     *
     * @param[in] ids Array of device information IDs to retrieve
     * @param[in] size Number of device information IDs in the array
     * @return TTLV head pointer containing the requested device information
     * @note When size is 0, all available ID data will be returned
     */
    void *Qth_wanGetDevInfo(quint16_t ids[], quint32_t size);

    /**
     * @brief Get device status
     *
     * This function retrieves specified device status data from the device.
     *
     * @param[in] ids Array of device status IDs to retrieve
     * @param[in] size Number of device status IDs in the array
     * @return TTLV head pointer containing the requested device status
     * @note When size is 0, all available ID data will be returned
     */
    void *Qth_wanGetDevStatus(quint16_t ids[], quint32_t size);

    /**
     * @brief Get device capability bitmask
     *
     * This function retrieves the device's capability bitmask.
     *
     * @return Device capability bitmask as a 16-bit unsigned integer
     */
    quint16_t Qth_infoGetCapBitMask(void);

    /**
     * @brief Get device capability set
     *
     * This function retrieves the device's capability set.
     *
     * @return Device capability set as a 32-bit unsigned integer
     */
    quint32_t Qth_infoGetCapSet(void);

    /** @} */

#ifdef __cplusplus
}
#endif

#endif /* __QTH_INFO_H__ */