/**
 * @file qhal_wifi_station.h
 * @version 0.0.1
 * @date 2023.03.08
 * @brief Wi-Fi station HAL driver interface.
 * @note All APIs in this document are optional for adaptation.
 * @copyright Copyright 2022-2023 Quectel Inc. All Rights Reserved.
 */

#ifndef __QHAL_WIFI_STATION_H__
#define __QHAL_WIFI_STATION_H__

#include "qhal_types.h"
#include "qhal_wifi_base.h"

#ifdef __cplusplus
extern "C"
{
#endif

    /**
     * @brief Cached fast-connect data blob.
     */
    typedef struct
    {
        quint32_t len;    /**< Length of data */
        quint8_t data[0]; /**< Fast connect data (variable length) */
    } Qhal_wifi_fastConnectedApInfo_t;

    /**
     * @brief Wi-Fi country code selector.
     */
    typedef enum
    {
        QHAL_WIFI_COUNTRY_CODE_CN, /**< China */
        QHAL_WIFI_COUNTRY_CODE_US, /**< United States */
        QHAL_WIFI_COUNTRY_CODE_JP, /**< Japan */
        QHAL_WIFI_COUNTRY_CODE_EU  /**< European Union */
    } Qhal_wifi_countryCode_e;

    /**
     * @brief Wi-Fi station connection status.
     */
    typedef enum
    {
        QHAL_WIFI_STATION_STAT_IDLE = 0,     /**< Idle state */
        QHAL_WIFI_STATION_STAT_CONNECTING,   /**< Connecting to AP */
        QHAL_WIFI_STATION_STAT_PASSWD_WRONG, /**< Password incorrect */
        QHAL_WIFI_STATION_STAT_NO_AP_FOUND,  /**< No AP found */
        QHAL_WIFI_STATION_STAT_CONN_FAIL,    /**< Connection failed */
        QHAL_WIFI_STATION_STAT_CONN_SUCCESS, /**< Connection successful */
        QHAL_WIFI_STATION_STAT_GOT_IP        /**< IP address obtained */
    } Qhal_wifi_stationStat_e;

    /**
     * @brief Set the Wi-Fi country code / regulatory domain.
     * @param[in] code Country code selector.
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
    * static void app_qhal_wifi_setcountrycode_example(void)
    * {
    *     Qhal_wifi_countryCode_e code = QHAL_WIFI_COUNTRY_CODE_US;
    *     oprt_ret ret = Qhal_wifi_setCountryCode(code);
    *     Qhal_log_output("Qhal_wifi_setCountryCode ret=%d\n", ret);
    * }
    * @endcode
     */
    oprt_ret Qhal_wifi_setCountryCode(Qhal_wifi_countryCode_e code);

    /**
     * @brief Enable or disable station low-power mode.
     * @param[in] enable TRUE to enable, FALSE to disable.
     * @param[in] dtim DTIM-related low-power parameter used by the platform adaptation.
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
    * static void app_qhal_wifi_setlowpowermode_example(void)
    * {
    *     qbool enable = 1;
    *     quint8_t dtim = 3;
    *     oprt_ret ret = Qhal_wifi_setLowpowerMode(enable, dtim);
    *     Qhal_log_output("Qhal_wifi_setLowpowerMode ret=%d\n", ret);
    * }
    * @endcode
     */
    oprt_ret Qhal_wifi_setLowpowerMode(qbool enable, quint8_t dtim);

    /**
     * @brief Connect the station to an AP.
     * @param[in] ssid Target SSID.
     * @param[in] passwd AP password, or NULL/empty for open networks.
     * @param[in] bssid Target BSSID, or NULL to connect by SSID only.
     * @param[in] pdpcid Network context ID used by the platform adaptation.
     * @return OPRT_OK on success, otherwise an error code.
     * @note OPRT_OK usually means the connection request was accepted; final state is typically reported through Wi-Fi events.
     * @note LTE_AT(optional)
     * @note LTE_Open(optional)
     * @note WIFI_HEX(optional)
     * @note WIFI_Open(optional)
     * @note BLE_HEX(optional)
     * @note BLE_Open(optional)
    *
    * @par Platform Adaptation Example
    * @code{.c}
    * static void app_qhal_wifi_stationconnect_example(void)
    * {
    *     char ssid_buf[QHAL_WIFI_SSID_LEN + 1] = "demo_ssid";
    *     char * ssid = ssid_buf;
    *     char passwd_buf[QHAL_WIFI_PASSWD_LEN + 1] = "12345678";
    *     char * passwd = passwd_buf;
    *     quint8_t bssid_buf[6] = {0};
    *     char * bssid = (char *)bssid_buf;
    *     quint8_t pdpcid = 1;
    *     oprt_ret ret = Qhal_wifi_stationConnect(ssid, passwd, bssid, pdpcid);
    *     Qhal_log_output("Qhal_wifi_stationConnect ret=%d\n", ret);
    * }
    * @endcode
     */
    oprt_ret Qhal_wifi_stationConnect(char *ssid, char *passwd, char *bssid, quint8_t pdpcid);

    /**
     * @brief Disconnect the station from the current AP.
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
    * static void app_qhal_wifi_stationdisconnect_example(void)
    * {
    *     oprt_ret ret = Qhal_wifi_stationDisconnect();
    *     Qhal_log_output("Qhal_wifi_stationDisconnect ret=%d\n", ret);
    * }
    * @endcode
     */
    oprt_ret Qhal_wifi_stationDisconnect(void);

    /**
     * @brief Export fast-connect data for the current AP.
     * @param[out] info Output fast-connect blob.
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
    * static void app_qhal_wifi_getfastconnectapinfo_example(void)
    * {
    *     Qhal_wifi_fastConnectedApInfo_t * info_obj = 0;
    *     oprt_ret ret = Qhal_wifi_getFastConnectApInfo(&info_obj);
    *     Qhal_log_output("Qhal_wifi_getFastConnectApInfo ret=%d\n", ret);
    * }
    * @endcode
     */
    oprt_ret Qhal_wifi_getFastConnectApInfo(Qhal_wifi_fastConnectedApInfo_t **info);

    /**
     * @brief Reconnect using cached fast-connect data.
     * @param[in] info Fast-connect blob.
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
    * static void app_qhal_wifi_stationfastconnect_example(void)
    * {
    *     Qhal_wifi_fastConnectedApInfo_t * info = 0;
    *     (void)Qhal_wifi_getFastConnectApInfo(&info);
    *     oprt_ret ret = Qhal_wifi_stationFastConnect(info);
    *     Qhal_log_output("Qhal_wifi_stationFastConnect ret=%d\n", ret);
    * }
    * @endcode
     */
    oprt_ret Qhal_wifi_stationFastConnect(Qhal_wifi_fastConnectedApInfo_t *info);

    /**
     * @brief Get the SSID of the current station connection.
     * @param[out] ssid Output SSID buffer.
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
    * static void app_qhal_wifi_stationgetssid_example(void)
    * {
    *     char ssid[QHAL_WIFI_SSID_LEN + 1] = "demo_ssid";
    *     oprt_ret ret = Qhal_wifi_stationGetSsid(ssid);
    *     Qhal_log_output("Qhal_wifi_stationGetSsid ret=%d\n", ret);
    * }
    * @endcode
     */
    oprt_ret Qhal_wifi_stationGetSsid(char ssid[QHAL_WIFI_SSID_LEN + 1]);

    /**
     * @brief Get the BSSID of the current station connection.
     * @param[out] mac Output 6-byte BSSID buffer.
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
    * static void app_qhal_wifi_stationgetbssid_example(void)
    * {
    *     quint8_t mac_obj[QHAL_WIFI_MAC_LEN] = {0};
    *     oprt_ret ret = Qhal_wifi_stationGetBssid(mac_obj);
    *     Qhal_log_output("Qhal_wifi_stationGetBssid ret=%d\n", ret);
    * }
    * @endcode
     */
    oprt_ret Qhal_wifi_stationGetBssid(quint8_t *mac);

    /**
     * @brief Get the current RSSI.
     * @param[out] rssi Output RSSI value in dBm.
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
    * static void app_qhal_wifi_stationgetrssi_example(void)
    * {
    *     qint8_t rssi = 0;
    *     oprt_ret ret = Qhal_wifi_stationGetRssi(&rssi);
    *     Qhal_log_output("Qhal_wifi_stationGetRssi ret=%d rssi=%d\n", ret, rssi);
    * }
    * @endcode
     */
    oprt_ret Qhal_wifi_stationGetRssi(qint8_t *rssi);

    /**
     * @brief Get station connection status.
     * @param[out] stat Output station status.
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
    * static void app_qhal_wifi_stationgetstatus_example(void)
    * {
    *     Qhal_wifi_stationStat_e stat_obj = QHAL_WIFI_STATION_STAT_IDLE;
    *     oprt_ret ret = Qhal_wifi_stationGetStatus(&stat_obj);
    *     Qhal_log_output("Qhal_wifi_stationGetStatus ret=%d stat=%d\n", ret, stat_obj);
    * }
    * @endcode
     */
    oprt_ret Qhal_wifi_stationGetStatus(Qhal_wifi_stationStat_e *stat);

    /**
     * @brief Scan AP information.
     * @param[in] ssid Specific SSID to filter, or NULL to scan all visible APs.
     * @param[out] ap_ary Output AP array pointer.
     * @param[out] num Output AP count.
     * @return OPRT_OK on success, otherwise an error code.
     * @note Allocation and release policy for `ap_ary` is defined by the platform adaptation.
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
    * static void app_qhal_wifi_scanap_example(void)
    * {
    *     char ssid_buf[QHAL_WIFI_SSID_LEN + 1] = "demo_ssid";
    *     char * ssid = ssid_buf;
    *     Qhal_wifi_apInfo_t * ap_ary_obj = 0;
    *     quint32_t num_obj = 0;
    *     oprt_ret ret = Qhal_wifi_scanAp(ssid, &ap_ary_obj, &num_obj);
    *     Qhal_log_output("Qhal_wifi_scanAp ret=%d\n", ret);
    * }
    * @endcode
     */
    oprt_ret Qhal_wifi_scanAp(char *ssid, Qhal_wifi_apInfo_t **ap_ary, quint32_t *num);

    /**
     * @brief Check whether station-mode AP scan is supported.
     * @return TRUE if supported, FALSE otherwise.
     * @note LTE_AT(optional)
     * @note LTE_Open(optional)
     * @note WIFI_HEX(optional)
     * @note WIFI_Open(optional)
     * @note BLE_HEX(optional)
     * @note BLE_Open(optional)
    *
    * @par Platform Adaptation Example
    * @code{.c}
    * static void app_qhal_wifi_getstascansupported_example(void)
    * {
    *     qbool ret = Qhal_wifi_getStaScanSupported();
    *     Qhal_log_output("Qhal_wifi_getStaScanSupported ret=%d\n", ret);
    * }
    * @endcode
     */
    qbool Qhal_wifi_getStaScanSupported(void);

#ifdef __cplusplus
}
#endif

#endif /* __QHAL_WIFI_STATION_H__ */
