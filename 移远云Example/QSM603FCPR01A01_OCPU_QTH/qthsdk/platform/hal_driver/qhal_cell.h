/**
 * @file qhal_cell.h
 * @version 0.0.1
 * @date 2023.03.08
 * @brief LTE cellular HAL interface for PDP, cell info, and device identity.
 * @details These APIs support LTE data-connection bring-up, connection-state
 *          polling, serving-cell reporting, local-IP queries, and IMEI-based
 *          device identity flows used by the upper layers in this repo.
 * @note In LTE builds, these APIs are part of the normal network and
 *       device-info path; other platform types may treat them as optional.
 * @copyright Copyright 2022-2023 Quectel Inc. All Rights Reserved.
 */

#ifndef __QHAL_CELL_H__
#define __QHAL_CELL_H__

#include "qhal_types.h"

#ifdef __cplusplus
extern "C"
{
#endif

#define QHAL_CELL_IMEI_LEN (16)          /**< IMEI buffer content length used by this HAL; callers allocate `QHAL_CELL_IMEI_LEN + 1` bytes */
#define QHAL_CELL_MAX_NEIGHBOR_NUM (3)   /**< Maximum number of neighbor cells copied by this HAL */
#define QHAL_CELL_IPV4_LEN (15)          /**< IPv4 string length without the null terminator */
#define QHAL_CELL_APN_LEN (128)          /**< APN text maximum length without the null terminator */
#define QHAL_CELL_APN_USERNAME_LEN (128) /**< APN username maximum length without the null terminator */
#define QHAL_CELL_APN_PASSWORD_LEN (128) /**< APN password maximum length without the null terminator */

    /**
     * @brief Radio Access Technology types
     */
    typedef enum
    {
        QHAL_CELL_UNKNOWN = 0x00, /**< Unknown/undefined technology */
        QHAL_CELL_LTE = 0x01,     /**< LTE (Long Term Evolution) technology */
        QHAL_CELL_GSM = 0x02,     /**< GSM (Global System for Mobile Communications) technology */
        QHAL_CELL_WCDMA = 0x03,   /**< WCDMA (Wideband Code Division Multiple Access) technology */
        QHAL_CELL_NBIOT = 0x04,   /**< NB-IoT (Narrow Band Internet of Things) technology */
    } Qhal_cellRat_e;

    /**
     * @brief Serving-cell information structure.
     */
    typedef struct
    {
        Qhal_cellRat_e rat; /**< Radio access technology type */
        quint32_t cellid;   /**< Cell ID (unique identifier for the cell) */
        quint16_t mcc;      /**< Mobile Country Code (3 digits) */
        quint16_t mnc;      /**< Mobile Network Code (2 or 3 digits) */
        quint16_t lac;      /**< Location Area Code */
        qint32_t rsrp;      /**< Reference Signal Received Power (in dBm, LTE/NB-IoT only) */
        qint32_t rsrq;      /**< Reference Signal Received Quality (in dB, LTE/NB-IoT only) */
        qint32_t snr;       /**< Signal-to-Noise Ratio (in dB, LTE/NB-IoT only) */
        qint32_t rssi;      /**< Received Signal Strength Indicator (in dBm, GSM/WCDMA only) */
    } Qhal_cellServing_t;

    /**
     * @brief Neighbor-cell information structure.
     */
    typedef struct
    {
        Qhal_cellRat_e rat; /**< Radio access technology type */
        quint32_t cellid;   /**< Cell ID (unique identifier for the cell) */
        quint16_t mcc;      /**< Mobile Country Code (3 digits) */
        quint16_t mnc;      /**< Mobile Network Code (2 or 3 digits) */
        quint16_t lac;      /**< Location area code; LTE adaptations may store TAC in this field */
        qint32_t rssi;      /**< Received Signal Strength Indicator (in dBm) */
    } Qhal_cellNeighbor_t;

    /**
     * @brief PDP context ID range structure
     */
    typedef struct
    {
        quint8_t min; /**< Minimum PDP context ID supported by the system */
        quint8_t max; /**< Maximum PDP context ID supported by the system */
    } Qhal_cellPdpcid_t;

    /**
     * @brief Network connection callback function prototype.
     * @param[in] pdpcid PDP context ID that triggered the callback.
     * @param[in] code Connection result code (`OPRT_OK` on success, error code on failure).
     */
    typedef void (*Qhal_cell_connectCb_f)(quint8_t pdpcid, oprt_ret code);

    /**
     * @brief Request activation of a cellular data connection.
     * @param[in] pdpcid PDP context ID.
     * @param[in] apn APN name.
     * @param[in] username APN username, can be NULL.
     * @param[in] password APN password, can be NULL.
     * @param[in] cb Connection callback.
     * @return OPRT_OK on success, otherwise an error code.
     * @note `OPRT_OK` usually means the connect request was accepted or the
     *       PDP context is already active.
     * @note LTE_AT(required)
     * @note LTE_Open(required)
     * @note WIFI_HEX(optional)
     * @note WIFI_Open(optional)
     * @note BLE_HEX(optional)
     * @note BLE_Open(optional)
     *
     * @par Requirements
     * - Use the provided APN credentials to start the requested PDP context.
     * - Invoke the callback when the platform uses asynchronous completion.
     * - Keep the request idempotent when the context is already connected.
     *
     * @par Notes
     * - The LTE network state machine in this repo reads APN data first, then
     *   checks the status, and finally calls this API if the PDP is down.
     *
     * @par Platform Adaptation Example
     * @code{.c}
     * oprt_ret Qhal_cell_connect(quint8_t pdpcid, char *apn, char *username, char *password, Qhal_cell_connectCb_f cb)
     * {
     *     return chip_cell_connect(pdpcid, apn, username, password, cb);
     * }
     * @endcode
     *
     * @par Usage Example
     * @code{.c}
     * char apn[QHAL_CELL_APN_LEN + 1] = {0};
     * char username[QHAL_CELL_APN_USERNAME_LEN + 1] = {0};
     * char password[QHAL_CELL_APN_PASSWORD_LEN + 1] = {0};
     *
     * (void)Qhal_cell_apnGet(context_id, apn, username, password);
     * if (Qhal_cell_statusGet(context_id) != OPRT_OK)
     * {
     *     (void)Qhal_cell_connect(context_id, apn, username, password, on_cell_connect);
     * }
     * @endcode
     */
    oprt_ret Qhal_cell_connect(quint8_t pdpcid, char *apn, char *username, char *password, Qhal_cell_connectCb_f cb);

    /**
     * @brief Disconnect a cellular data connection.
     * @param[in] pdpcid PDP context ID.
     * @return OPRT_OK on success, otherwise an error code.
     * @note LTE_AT(required)
     * @note LTE_Open(required)
     * @note WIFI_HEX(optional)
     * @note WIFI_Open(optional)
     * @note BLE_HEX(optional)
     * @note BLE_Open(optional)
     *
     * @par Requirements
     * - Tear down the requested PDP context when it is active.
     * - Return `OPRT_OK` when the disconnect request is accepted, even if the
     *   platform completes the teardown asynchronously.
     *
     * @par Notes
     * - The LTE network task in this repo uses this API when switching
     *   contexts or closing the connection state machine.
     *
     * @par Platform Adaptation Example
     * @code{.c}
     * oprt_ret Qhal_cell_disconnect(quint8_t pdpcid)
     * {
     *     return chip_cell_disconnect(pdpcid);
     * }
     * @endcode
     *
     * @par Usage Example
     * @code{.c}
     * if (Qhal_cell_statusGet(context_id) == OPRT_OK)
     * {
     *     (void)Qhal_cell_disconnect(context_id);
     * }
     * @endcode
     */
    oprt_ret Qhal_cell_disconnect(quint8_t pdpcid);

    /**
     * @brief Get cellular connection status.
     * @param[in] pdpcid PDP context ID.
     * @return `OPRT_OK` if connected, otherwise an error code.
     * @note LTE_AT(required)
     * @note LTE_Open(required)
     * @note WIFI_HEX(optional)
     * @note WIFI_Open(optional)
     * @note BLE_HEX(optional)
     * @note BLE_Open(optional)
     *
     * @par Requirements
     * - Report `OPRT_OK` only when the PDP context is active and usable for
     *   network traffic.
     *
     * @par Notes
     * - The LTE network task polls this API to decide whether a connection is
     *   already up, still connecting, or needs to be retried.
     *
     * @par Platform Adaptation Example
     * @code{.c}
     * oprt_ret Qhal_cell_statusGet(quint8_t pdpcid)
     * {
     *     return chip_pdp_is_active(pdpcid) ? OPRT_OK : OPRT_CELL_DISCONNECT_FAILED;
     * }
     * @endcode
     *
     * @par Usage Example
     * @code{.c}
     * if (Qhal_cell_statusGet(context_id) == OPRT_OK)
     * {
     *     return;
     * }
     * @endcode
     */
    oprt_ret Qhal_cell_statusGet(quint8_t pdpcid);

    /**
     * @brief Get current APN information.
     * @param[in] pdpcid PDP context ID.
     * @param[out] apn APN buffer.
     * @param[out] username APN username buffer.
     * @param[out] password APN password buffer.
     * @return OPRT_OK on success, otherwise an error code.
     * @note LTE_AT(required)
     * @note LTE_Open(required)
     * @note WIFI_HEX(optional)
     * @note WIFI_Open(optional)
     * @note BLE_HEX(optional)
     * @note BLE_Open(optional)
     *
     * @par Requirements
     * - Return the APN, user name, and password currently associated with the
     *   specified PDP context.
     * - Keep all returned strings null-terminated.
     *
     * @par Notes
     * - The LTE connection task reads these values before reconnecting.
     * - Empty username and password values are acceptable when the carrier does
     *   not require them.
     *
     * @par Platform Adaptation Example
     * @code{.c}
     * oprt_ret Qhal_cell_apnGet(quint8_t pdpcid, char apn[QHAL_CELL_APN_LEN + 1], char username[QHAL_CELL_APN_USERNAME_LEN + 1], char password[QHAL_CELL_APN_PASSWORD_LEN + 1])
     * {
     *     return chip_cell_get_apn(pdpcid, apn, username, password);
     * }
     * @endcode
     *
     * @par Usage Example
     * @code{.c}
     * char apn[QHAL_CELL_APN_LEN + 1] = {0};
     * char username[QHAL_CELL_APN_USERNAME_LEN + 1] = {0};
     * char password[QHAL_CELL_APN_PASSWORD_LEN + 1] = {0};
     *
     * (void)Qhal_cell_apnGet(context_id, apn, username, password);
     * @endcode
     */
    oprt_ret Qhal_cell_apnGet(quint8_t pdpcid, char apn[QHAL_CELL_APN_LEN + 1], char username[QHAL_CELL_APN_USERNAME_LEN + 1], char password[QHAL_CELL_APN_PASSWORD_LEN + 1]);

    /**
     * @brief Get serving-cell and neighbor-cell information.
     * @param[out] sinfo Serving-cell information.
     * @param[out] ninfo Neighbor-cell array.
     * @param[in] ncount Number of neighbor cells to query.
        * @return `OPRT_OK` on success, otherwise an `OPRT_XXX` error code.
        * @note The valid neighbor-cell count must follow the platform-specific
        *       output convention agreed by caller and callee. Do not treat the
        *       return value as the count when the function type is `oprt_ret`.
     * @note LTE_AT(required)
     * @note LTE_Open(required)
     * @note WIFI_HEX(optional)
     * @note WIFI_Open(optional)
     * @note BLE_HEX(optional)
     * @note BLE_Open(optional)
     *
     * @par Requirements
     * - Populate `sinfo` with the current serving cell.
     * - Populate up to `ncount` neighbor cells when `ninfo` is provided.
     * - `ninfo` may be `NULL` when the caller only needs serving-cell data.
     *
     * @par Notes
     * - This API feeds both the device-status reporting flow and the LBS
     *   location flow in the repo.
     * - RSRP, RSRQ, and SNR are the key LTE metrics consumed by upper layers.
     *
     * @par Platform Adaptation Example
     * @code{.c}
     * oprt_ret Qhal_cell_get_nwinfo(Qhal_cellServing_t *sinfo, Qhal_cellNeighbor_t (*ninfo)[QHAL_CELL_MAX_NEIGHBOR_NUM], quint32_t ncount)
     * {
     *     return chip_cell_get_info(sinfo, ninfo, ncount);
     * }
     * @endcode
     *
     * @par Usage Example
     * @code{.c}
     * Qhal_cellServing_t sinfo = {0};
     * Qhal_cellNeighbor_t ninfo[QHAL_CELL_MAX_NEIGHBOR_NUM] = {0};
     *
    * oprt_ret ret = Qhal_cell_get_nwinfo(&sinfo, &ninfo, QHAL_CELL_MAX_NEIGHBOR_NUM);
    * if (ret == OPRT_OK)
     * {
    *     // Use sinfo/ninfo according to the platform contract.
     * }
     * @endcode
     */
    oprt_ret Qhal_cell_get_nwinfo(Qhal_cellServing_t *sinfo, Qhal_cellNeighbor_t (*ninfo)[QHAL_CELL_MAX_NEIGHBOR_NUM], quint32_t ncount);

    /**
     * @brief Get the supported PDP context ID range.
     * @return PDP range structure.
     * @note LTE_AT(required)
     * @note LTE_Open(required)
     * @note WIFI_HEX(optional)
     * @note WIFI_Open(optional)
     * @note BLE_HEX(optional)
     * @note BLE_Open(optional)
     *
     * @par Requirements
     * - Return the minimum and maximum PDP context IDs supported by the
     *   platform.
     * - Keep the range consistent with the PDP contexts accepted by
     *   `Qhal_cell_connect()` and `Qhal_cell_statusGet()`.
     *
     * @par Notes
     * - The LTE configuration layer uses this range to clamp the user-selected
     *   context ID during startup and reset handling.
     *
     * @par Platform Adaptation Example
     * @code{.c}
     * Qhal_cellPdpcid_t Qhal_cell_pdpRangeGet(void)
     * {
     *     Qhal_cellPdpcid_t range = {chip_get_min_pdpcid(), chip_get_max_pdpcid()};
     *     return range;
     * }
     * @endcode
     *
     * @par Usage Example
     * @code{.c}
     * Qhal_cellPdpcid_t range = Qhal_cell_pdpRangeGet();
     * if (cfg.contextID < range.min || cfg.contextID > range.max)
     * {
     *     cfg.contextID = range.min;
     * }
     * @endcode
     */
    Qhal_cellPdpcid_t Qhal_cell_pdpRangeGet(void);

    /**
     * @brief Get the device IMEI.
     * @param[out] imei IMEI output buffer.
     * @return OPRT_OK on success, otherwise an error code.
     * @note LTE_AT(required)
     * @note LTE_Open(required)
     * @note WIFI_HEX(optional)
     * @note WIFI_Open(optional)
     * @note BLE_HEX(optional)
     * @note BLE_Open(optional)
     *
     * @par Requirements
     * - Return the module IMEI as a text string.
     * - Keep the output null-terminated and suitable for device identity
     *   reporting.
     *
     * @par Notes
     * - This API feeds `Qhal_system_uuidGet()` and the device-info payload in
     *   the LTE/cloud layers.
     *
     * @par Platform Adaptation Example
     * @code{.c}
     * oprt_ret Qhal_cell_imeiGet(char imei[QHAL_CELL_IMEI_LEN + 1])
     * {
     *     return chip_get_imei(imei, QHAL_CELL_IMEI_LEN + 1);
     * }
     * @endcode
     *
     * @par Usage Example
     * @code{.c}
     * char imei[QHAL_CELL_IMEI_LEN + 1] = {0};
     *
     * if (Qhal_cell_imeiGet(imei) == OPRT_OK)
     * {
     *     // use imei as the module identity field
     * }
     * @endcode
     */
    oprt_ret Qhal_cell_imeiGet(char imei[QHAL_CELL_IMEI_LEN + 1]);

    /**
     * @brief Get the local IPv4 address for the specified PDP context.
     * @param[in] pdpcid PDP context ID.
     * @param[out] ip IPv4 output buffer.
     * @return OPRT_OK on success, otherwise an error code.
     * @note LTE_AT(required)
     * @note LTE_Open(required)
     * @note WIFI_HEX(optional)
     * @note WIFI_Open(optional)
     * @note BLE_HEX(optional)
     * @note BLE_Open(optional)
     *
     * @par Requirements
     * - Return the current local IPv4 address of the active PDP context.
     * - Keep the output string null-terminated.
     *
     * @par Notes
     * - Upper layers use this only after the data session is active.
     *
     * @par Platform Adaptation Example
     * @code{.c}
     * oprt_ret Qhal_cell_localIpGet(quint8_t pdpcid, char ip[QHAL_CELL_IPV4_LEN + 1])
     * {
     *     return chip_cell_get_local_ip(pdpcid, ip, QHAL_CELL_IPV4_LEN + 1);
     * }
     * @endcode
     *
     * @par Usage Example
     * @code{.c}
     * char ip[QHAL_CELL_IPV4_LEN + 1] = {0};
     *
     * if (Qhal_cell_statusGet(context_id) == OPRT_OK)
     * {
     *     (void)Qhal_cell_localIpGet(context_id, ip);
     * }
     * @endcode
     */
    oprt_ret Qhal_cell_localIpGet(quint8_t pdpcid, char ip[QHAL_CELL_IPV4_LEN + 1]);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* __QHAL_CELL_H__ */
