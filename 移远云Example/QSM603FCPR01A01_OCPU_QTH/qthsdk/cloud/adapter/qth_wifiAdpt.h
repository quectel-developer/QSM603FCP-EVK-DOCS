/**
 * @file qth_wifiAdpt.h
 * @brief WiFi Adapter Interface Definitions
 *
 * This header file defines the interfaces for WiFi adapter, providing functions
 * to configure WiFi settings, retrieve connection information, and scan for
 * available access points.
 *
 * @version 0.0.1
 * @date 2025.11.11
 *
 * @copyright Copyright (c) 2023 [Company Name]. All rights reserved.
 */
#ifndef __QTH_WIFIADPT_H__
#define __QTH_WIFIADPT_H__

#include "qhal_types.h"
#include "qhal_wifi_station.h"

#ifdef __cplusplus
extern "C"
{
#endif

    /**
     * @brief Callback function type for WiFi AP configuration
     *
     * This callback function is used to configure WiFi access point settings.
     *
     * @param[in] ssid WiFi network SSID
     * @param[in] pwd WiFi network password
     * @param[in] bssid WiFi network BSSID
     * @param[in] mcc Mobile Country Code
     * @return OPRT_OK on success, otherwise an error code
     */
    typedef oprt_ret (*Qth_wifiAdptCfgApCb_f)(char *ssid, char *pwd, char *bssid, quint16_t mcc);

    /**
     * @brief Callback function type for getting WiFi SSID
     *
     * This callback function is used to retrieve the SSID of the currently
     * connected WiFi network.
     *
     * @param[in,out] ssid Buffer to store SSID string (size: QHAL_WIFI_SSID_LEN + 1)
     * @return OPRT_OK on success, otherwise an error code
     */
    typedef oprt_ret (*Qth_wifiAdptGetSsidCb_f)(char ssid[QHAL_WIFI_SSID_LEN + 1]);

    /**
     * @brief Callback function type for getting WiFi RSSI
     *
     * This callback function is used to retrieve the received signal strength
     * indicator (RSSI) of the current WiFi connection.
     *
     * @param[in,out] rssi Pointer to store RSSI value
     * @return OPRT_OK on success, otherwise an error code
     */
    typedef oprt_ret (*Qth_wifiAdptGetRssiCb_f)(qint8_t *rssi);

    /**
     * @brief Callback function type to check AP scanning support
     *
     * This callback function is used to determine if the device supports
     * scanning for access points (APs) in Station (STA) mode.
     *
     * @return QTRUE if AP scanning is supported, QFALSE otherwise
     */
    typedef qbool (*Qth_wifiAdptStaScanSupportedCb_f)(void);

    /**
     * @brief Callback function type for WiFi AP scanning
     *
     * This callback function is used to scan for available WiFi access points.
     *
     * @param[in] ssid Optional SSID filter (NULL for all APs)
     * @param[in,out] ap_ary Pointer to array of AP information structures
     * @param[in,out] num Pointer to store number of APs found
     * @return OPRT_OK on success, otherwise an error code
     */
    typedef oprt_ret (*Qth_wifiAdptScanApCb_f)(char *ssid, Qhal_wifi_apInfo_t **ap_ary, quint32_t *num);

    /**
     * @brief Set WiFi adapter configuration mode
     *
     * This function enables or disables the configuration mode of the WiFi adapter.
     *
     * @param[in] enable QTRUE to enable configuration mode, QFALSE to disable
     * @return OPRT_OK on success, otherwise an error code
     */
    oprt_ret Qth_wifiAdptSetCfgMode(qbool enable);

    /**
     * @brief Set wifi network status
     * 
     * This function sets the status of a BLE connection.
     * 
     * @param status Status code
     *         - OPRT_OK: connect success
     *         - Other error codes: connect failed
     * @return oprt_ret Operation result code
     *         - OPRT_OK: Status set successfully
     *         - Other error codes: Set failed
     */
    oprt_ret Qth_wifiAdptSetStatus(oprt_ret status);

    /**
     * @brief Register WiFi adapter callback functions
     *
     * This function registers the callback functions used by the WiFi adapter
     * to perform various operations.
     *
     * @param[in] cfgApCb Callback function for AP configuration
     * @param[in] getSsidCb Callback function for getting SSID
     * @param[in] getRssiCb Callback function for getting RSSI
     * @param[in] scanSuppCb Callback function for checking scan support
     * @param[in] apScanCb Callback function for AP scanning
     * @return OPRT_OK on success, otherwise an error code
     */
    oprt_ret Qth_wifiAdptSetCB(Qth_wifiAdptCfgApCb_f cfgApCb, Qth_wifiAdptGetSsidCb_f getSsidCb, Qth_wifiAdptGetRssiCb_f getRssiCb, Qth_wifiAdptStaScanSupportedCb_f scanSuppCb, Qth_wifiAdptScanApCb_f apScanCb);


#ifdef __cplusplus
}
#endif

#endif /* __QTH_WIFIADPT_H__ */
