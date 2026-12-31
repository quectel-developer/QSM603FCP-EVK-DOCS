/**
 * @file qth_dmpLoc.h
 * @version 0.0.1
 * @date 2023.03.22
 * @brief Location module interface definitions for device positioning functionality.
 * @copyright Copyright 2022-2023 Quectel Inc. All Rights Reserved.
 */

#ifndef __QTH_DMPLOC_H__
#define __QTH_DMPLOC_H__

#include "qhal_types.h"  /**< Basic type definitions */
#include "qth_sendMgr.h" /**< Data sending management functions and structures */

#ifdef __cplusplus
extern "C"
{
#endif

/**
 * @defgroup QTH_LOCATION_API Location API
 * @brief Functions for managing device location and positioning operations.
 * @{
 */

/**
 * @brief Maximum number of WiFi access points that can be used for location positioning.
 */
#define QTH_LOC_MAX_WIFI_COUNT (6)

/**
 * @brief Maximum number of LBS cells that can be reported at one time.
 */
#define QTH_LOC_MAX_LBS_COUNT (6)

/**
 * @brief Cell type of LBS location information, value is defined by platform protocol(0x0125):
 *        1:GSM 2:WCDMA 3:LTE 4:NB.
 */
typedef enum
{
    QTH_LOC_CELL_TYPE_GSM = 1,   /**< GSM network */
    QTH_LOC_CELL_TYPE_WCDMA = 2, /**< WCDMA(UMTS) network */
    QTH_LOC_CELL_TYPE_LTE = 3,   /**< LTE network */
    QTH_LOC_CELL_TYPE_NB = 4,    /**< NB-IoT network */
} Qth_locCellType_e;

/**
 * @brief LBS location information.
 */
typedef struct
{
    Qth_locCellType_e cellType; /**< Cell type, see Qth_locCellType_e */
    qint32_t mcc;               /**< Mobile Country Code */
    qint32_t mnc;               /**< Mobile Network Code */
    qint32_t cellId;            /**< Cell ID */
    qint32_t lac;               /**< Location Area Code */
    qint32_t rssi;              /**< Received Signal Strength Indicator (dBm) */
} Qth_locLbs_t;

/**
 * @brief WiFi location information.
 */
typedef struct
{
    char mac[17 + 1];  /**< MAC address, e.g., "68:77:24:45:7D:14" */
    char ssid[32 + 1]; /**< SSID of the AP */
    qint32_t rssi;     /**< Received Signal Strength Indicator (dBm) */
} Qth_locWifi_t;

/**
 * @brief TTLV id definition of GNSS location data, used by Qth_locGnssReport().
 * @note Format defined by platform protocol(0x0125):
 *       UTC date is decimal yyyyMMdd(e.g. 20240101); UTC time is decimal hhmmss(e.g. 215959);
 *       longitude/latitude use degree-minute format(e.g. 10403.5680 means 104°03.568', >=0: E/N, <0: W/S);
 *       ground speed unit is knot; ground heading unit is degree(0.0~359.9).
 */
typedef enum
{
    QTH_TTLVID_LOC_TYPE = 1,         /**< Location type identifier */
    QTH_TTLVID_UTC_DATE = 2,         /**< UTC date, decimal yyyyMMdd */
    QTH_TTLVID_UTC_TIME = 3,         /**< UTC time, decimal hhmmss */
    QTH_TTLVID_LONGITUDE = 4,        /**< Longitude, degree-minute format, >=0: E, <0: W */
    QTH_TTLVID_LATITUDE = 5,         /**< Latitude, degree-minute format, >=0: N, <0: S */
    QTH_TTLVID_ALTITUDE = 6,         /**< Altitude in meters */
    QTH_TTLVID_ELEVATION = 7,        /**< Height of geoid above WGS-84 ellipsoid in meters */
    QTH_TTLVID_SAT_NUM = 8,          /**< Number of satellites */
    QTH_TTLVID_PDOP = 9,            /**< PDOP (position dilution of precision) */
    QTH_TTLVID_HDOP = 10,            /**< HDOP (horizontal dilution of precision) */
    QTH_TTLVID_VDOP = 11,            /**< VDOP (vertical dilution of precision) */
    QTH_TTLVID_MAG_DECLINATION = 12, /**< Magnetic declination, >=0: E, <0: W */
    QTH_TTLVID_GROUND_SPEED = 13,    /**< Ground speed in knots */
    QTH_TTLVID_GROUND_HEADING = 14, /**< Ground heading in degrees */
    QTH_TTLVID_MODE_INDICATOR = 15,  /**< Mode indicator */
} Qth_locGnssTtlvId_e;


    /**
     * @brief Initialize location module.
     * @return OPRT_OK on success. Others on error, please refer to qth_errorCode.h.
     * @note This function should be called before using other location functions.
     */
    oprt_ret Qth_dmpLocInit(void);

    /**
     * @brief Get supported location types.
     * @return String containing supported location types.
     */
    char *Qth_locGetSupportType(void);

    /**
     * @brief Get supported location types in TTLV format.
     * @return TTLV data table with nodes representing supported positioning types.
     * @note Call Quos_ttlvFree() to release the resource after getting the information.
     */
    void *Qth_locGetSupportType_ex(void);

    /**
     * @brief Get internal location data.
     * @return NMEA-0183 format location data, e.g., $WIFI,687724457D14,515545435F574946495F544553542C,-100*2A
     *         with a maximum of 6 WiFi location information entries.
     * @note Call Quos_ttlvFree() to release the resource after getting the information.
     */
    void *Qth_locGetInsideLocation(void);

    /**
     * @brief Get internal location data based on specified positioning type.
     * @param [in] titleTtlv: TTLV data table head of positioning type to be reported.
     * @return NMEA-0183 format location data, e.g., $WIFI,687724457D14,515545435F574946495F544553542C,-100*2A
     *         with a maximum of 6 WiFi location information entries.
     * @note Call Quos_ttlvFree() to release the resource after getting the information.
     */
    void *Qth_locGetInsideLocation_ex(const void *titleTtlv);

    /**
     * @brief Send internal location data to the platform.
     * @param [out] pkgId: Pointer to store the package ID assigned to this transmission.
     * @param [in] sendCb: Callback function to be invoked when the transmission is completed.
     * @return OPRT_OK on success. Others on error, please refer to qth_errorCode.h.
     * @note Currently only supports WiFi location data transmission.
     */
    oprt_ret Qth_locSendInsideLocation(quint16_t *pkgId, Qth_sendCb_f sendCb);

    /**
     * @brief Send internal location data based on specified positioning type to the platform.
     * @param [in] titleTtlv: TTLV data table head of positioning type to be reported.
     * @param [out] pkgId: Pointer to store the package ID assigned to this transmission.
     * @param [in] sendCb: Callback function to be invoked when the transmission is completed.
     * @return OPRT_OK on success. Others on error, please refer to qth_errorCode.h.
     * @note Currently only supports WiFi location data transmission.
     */
    oprt_ret Qth_locSendInsideLocation_ex(const void *titleTtlv, quint16_t *pkgId, Qth_sendCb_f sendCb);

    /**
     * @brief Send external location data to the platform.
     * @param [in] location: NMEA-0183 format location data, e.g., "$GNGGA,022106.000,3034.6466,N,10403.5680,E,1,7,1.04,470.2,M,-31.9,M,,*6B".
     * @param [out] pkgId: Pointer to store the package ID assigned to this transmission.
     * @param [in] sendCb: Callback function to be invoked when the transmission is completed.
     * @return OPRT_OK on success. Others on error, please refer to qth_errorCode.h.
     */
    oprt_ret Qth_locSendOutsideLocation(char *location, quint16_t *pkgId, Qth_sendCb_f sendCb);

    /**
     * @brief Send external location data in TTLV format to the platform.
     * @param [in] nmeaTtlv: TTLV data table head of NMEA sentence data to be reported.
     * @param [out] pkgId: Pointer to store the package ID assigned to this transmission.
     * @param [in] sendCb: Callback function to be invoked when the transmission is completed.
     * @return OPRT_OK on success. Others on error, please refer to qth_errorCode.h.
     * @note Currently only supports WiFi location data transmission.
     */
    oprt_ret Qth_locSendOutsideLocation_ex(const void *nmeaTtlv, quint16_t *pkgId, Qth_sendCb_f sendCb);

    /**
     * @brief Report LBS location data in TTLV format to the platform.
     * @param [in] loc: LBS location information array, see Qth_locLbs_t.
     *                  If loc is NULL and count is 0, the module internal cell information will be reported.
     * @param [in] count: Number of location information entries, up to QTH_LOC_MAX_LBS_COUNT.
     * @param [out] pkgId: Pointer to store the package ID assigned to this transmission.
     * @param [in] sendCb: Callback function to be invoked when the transmission is completed.
     * @return OPRT_OK on success. Others on error, please refer to qth_errorCode.h.
     */
    oprt_ret Qth_locLbsReport(Qth_locLbs_t *loc, qint16_t count, quint16_t *pkgId, Qth_sendCb_f sendCb);

    /**
     * @brief Report WiFi location data in TTLV format to the platform.
     * @param [in] loc: WiFi location information array, see Qth_locWifi_t.
     *                  If loc is NULL and count is 0, the module internal scanned AP information will be reported.
     * @param [in] count: Number of location information entries, up to QTH_LOC_MAX_WIFI_COUNT.
     * @param [out] pkgId: Pointer to store the package ID assigned to this transmission.
     * @param [in] sendCb: Callback function to be invoked when the transmission is completed.
     * @return OPRT_OK on success. Others on error, please refer to qth_errorCode.h.
     */
    oprt_ret Qth_locWifiReport(Qth_locWifi_t *loc, qint16_t count, quint16_t *pkgId, Qth_sendCb_f sendCb);

    /**
     * @brief Report GNSS location data in TTLV format to the platform.
     * @param [in] gnssTtlv: TTLV data table head of GNSS data to be reported, node id range is
     *                       QTH_TTLVID_UTC_DATE ~ QTH_TTLVID_MODE_INDICATOR and node type is INT or FLOAT.
     *                       Pass NULL to use inside GNSS data(get NMEA via GNSS HAL and parse automatically).
     * @param [out] pkgId: Pointer to store the package ID assigned to this transmission.
     * @param [in] sendCb: Callback function to be invoked when the transmission is completed.
     * @return OPRT_OK on success. OPRT_QTH_LOC_GET_INSIDE_FAILED if no valid inside GNSS data. Others on error,
     *         please refer to qth_errorCode.h.
     * @note The location type id QTH_TTLVID_LOC_TYPE will be added automatically, do not add it in gnssTtlv.
     * @note When gnssTtlv is NULL, RMC sentence provides date/time/position/speed/heading and
     *       GGA sentence provides satellite number/HDOP/altitude, requires the platform GNSS HAL
     *       Qhal_gnss_get_rawData() implemented(qhal_gnss.h, optional interface),
     *       otherwise returns OPRT_NOT_SUPPORTED.
     */
    oprt_ret Qth_locGnssReport(void *gnssTtlv, quint16_t *pkgId, Qth_sendCb_f sendCb);

    /**
     * @}
     */

#ifdef __cplusplus
}
#endif

#endif /* __QTH_DMPLOC_H__ */