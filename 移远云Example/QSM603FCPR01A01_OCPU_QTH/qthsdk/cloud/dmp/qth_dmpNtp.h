/**
 * @file qth_dmpNtp.h
 * @version 0.0.1
 * @date 2023.03.23
 * @brief NTP (Network Time Protocol) module interface definitions
 * @copyright Copyright 2022-2023 Quectel Inc. All Rights Reserved.
 */

#ifndef __QTH_DMPNTP_H__
#define __QTH_DMPNTP_H__

#include "qth_sendMgr.h" /**< Data sending management functions and structures */
#include "quos_time.h"   /**< QuOS time management functions */
#include "qhal_types.h"  /**< HAL type definitions */

/**
 * @defgroup QTH_NTP_API NTP (Network Time Protocol) API
 * @{ */

/**
 * @brief Maximum size of timezone string buffer
 */
#define QTH_NTP_TIMEZONE_SIZE 6

#ifdef __cplusplus
extern "C"
{
#endif

    /**
     * @brief NTP time information structure
     */
    typedef struct
    {
        Quos_tm_t tm;                             /**< Local time structure */
        char timezone[QTH_NTP_TIMEZONE_SIZE + 1]; /**< Timezone string, such as "+08:00" */
        quint64_t timestamp;                      /**< Unix timestamp (no timezone, no daylight saving) */
    } Qth_ntpInfo_t;

    /**
     * @brief NTP result callback function type
     * @param[in] pkgId Package ID of the NTP request
     * @param[in] ntpInfo Pointer to NTP time information structure
     */
    typedef void (*Qth_ntpCb_f)(quint16_t pkgId, Qth_ntpInfo_t *ntpInfo);

    /**
     * @brief Initialize NTP module
     * @return OPRT_OK on success, error code otherwise
     * @note This function must be called before using any other NTP functions
     */
    oprt_ret Qth_dmpNtpInit(void);

    /**
     * @brief Set NTP result callback function
     * @param[in] callback Function pointer to receive NTP data
     * @return OPRT_OK on success, error code otherwise
     * @note The callback will be invoked when NTP response is received
     */
    oprt_ret Qth_ntpSetResultCb(Qth_ntpCb_f callback);

    /**
     * @brief Send NTP request to server
     * @param[out] pkgId Package ID of the sent request
     * @param[in] sendCb Callback function for send status notification
     * @return OPRT_OK on success, error code otherwise
     * @note Use the returned pkgId to match with callback results
     */
    oprt_ret Qth_ntpSendNtpReq(quint16_t *pkgId, Qth_sendCb_f sendCb);

    /**
     * @brief Send NTP request with extended functionality
     * @param[out] pkgId Package ID of the sent request
     * @param[in] timezoneId Time zone identifier string (adjusts NTP response accordingly)
     * @param[in] sendCb Callback function for send status notification
     * @return OPRT_OK on success, error code otherwise
     * @note Enhanced version that supports custom time zone specification
     */
    oprt_ret Qth_ntpSendNtpReq_Ex(quint16_t *pkgId, const char *timezoneId, Qth_sendCb_f sendCb);

#ifdef __cplusplus
}
#endif

/** @} */ // end of QTH_NTP_API group

#endif /* __QTH_DMPNTP_H__ */