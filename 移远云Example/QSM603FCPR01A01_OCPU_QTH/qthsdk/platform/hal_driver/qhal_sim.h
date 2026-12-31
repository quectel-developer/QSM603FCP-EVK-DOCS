/**
 * @file qhal_sim.h
 * @version 0.0.1
 * @date 2023.03.08
 * @brief SIM HAL interface for LTE identity and subscriber data.
 * @details These APIs are used by the LTE device-info and AT reporting paths
 *          to obtain SIM readiness, IMSI, ICCID, and optional MSISDN data.
 * @note In LTE builds, IMSI and ICCID are the primary identity fields.
 * @copyright Copyright 2022-2023 Quectel Inc. All Rights Reserved.
 */

#ifndef __QHAL_SIM_H__
#define __QHAL_SIM_H__

#include "qhal_types.h"

#ifdef __cplusplus
extern "C"
{
#endif

#define QHAL_SIM_IMSI_LEN 15     /**< IMSI text length without the null terminator */
#define QHAL_SIM_ICCID_LEN 20    /**< ICCID text length without the null terminator */
#define QHAL_SIM_PHONENUM_LEN 11 /**< Local 11-digit phone-number text length without the null terminator */

    /**
     * @brief Check whether the SIM is ready for LTE services.
     * @return OPRT_OK if the SIM is usable, otherwise an error code (refer to qhal_errorCode.h)
     * @note This check is stronger than physical presence; the SIM/network must
     *       be ready for subscriber identity queries.
     * @note LTE_AT(optional)
     * @note LTE_Open(optional)
     * @note WIFI_HEX(optional)
     * @note WIFI_Open(optional)
     * @note BLE_HEX(optional)
     * @note BLE_Open(optional)
     *
     * @par Adaptation Requirements
     * - Return `OPRT_OK` only when the SIM can be used by upper-layer LTE
     *   services.
     * - If the platform does not expose a SIM-ready query, returning
     *   `OPRT_NOT_SUPPORTED` is acceptable.
     *
     * @par Notes
     * - Upper layers usually call this before reading identity fields.
     *
     * @par Platform Adaptation Example
     * @code{.c}
     * oprt_ret Qhal_sim_statusGet(void)
     * {
     *     return chip_sim_is_ready() ? OPRT_OK : OPRT_COM_ERROR;
     * }
     * @endcode
     *
     * @par Usage Example
     * @code{.c}
     * if (Qhal_sim_statusGet() != OPRT_OK)
     * {
     *     return;
     * }
     * @endcode
     */
    oprt_ret Qhal_sim_statusGet(void);

    /**
     * @brief Get the SIM IMSI used for device identity reporting.
     * @param[out] imsi Buffer to store the IMSI string (size: QHAL_SIM_IMSI_LEN + 1)
     * @return OPRT_OK on success, otherwise an error code (refer to qhal_errorCode.h)
     * @note The output buffer is null-terminated on success.
     * @note LTE_AT(required)
     * @note LTE_Open(required)
     * @note WIFI_HEX(optional)
     * @note WIFI_Open(optional)
     * @note BLE_HEX(optional)
     * @note BLE_Open(optional)
     *
     * @par Adaptation Requirements
     * - Return the IMSI as a text string, not raw BCD bytes.
     * - Keep the output stable and null-terminated for upper-layer device-info
     *   reporting.
     *
     * @par Notes
     * - This API is consumed by the LTE device-info reporting path.
     * - The upper layer typically reads ICCID, IMSI, and then phone number in
     *   a single device-info flow.
     *
     * @par Platform Adaptation Example
     * @code{.c}
     * oprt_ret Qhal_sim_imsiGet(char imsi[QHAL_SIM_IMSI_LEN + 1])
     * {
     *     if (imsi == NULL)
     *     {
     *         return OPRT_INVALID_PARM;
     *     }
     *
     *     return chip_sim_get_imsi(imsi, QHAL_SIM_IMSI_LEN + 1);
     * }
     * @endcode
     *
     * @par Usage Example
     * @code{.c}
     * char iccid[QHAL_SIM_ICCID_LEN + 1] = {0};
     * char imsi[QHAL_SIM_IMSI_LEN + 1] = {0};
     * char phonenum[QHAL_SIM_PHONENUM_LEN + 1] = {0};
     *
     * (void)Qhal_sim_iccidGet(iccid);
     * (void)Qhal_sim_imsiGet(imsi);
     * (void)Qhal_sim_phoneNumGet(phonenum);
     * @endcode
     */
    oprt_ret Qhal_sim_imsiGet(char imsi[QHAL_SIM_IMSI_LEN + 1]);

    /**
     * @brief Get the SIM ICCID used for device identity reporting.
     * @param[out] iccid Buffer to store the ICCID string (size: QHAL_SIM_ICCID_LEN + 1)
     * @return OPRT_OK on success, otherwise an error code (refer to qhal_errorCode.h)
     * @note The output buffer is null-terminated on success.
     * @note LTE_AT(required)
     * @note LTE_Open(required)
     * @note WIFI_HEX(optional)
     * @note WIFI_Open(optional)
     * @note BLE_HEX(optional)
     * @note BLE_Open(optional)
     *
     * @par Adaptation Requirements
     * - Return the ICCID as a text string.
     * - If the platform stores ICCID as raw bytes, convert it before returning.
     *
     * @par Notes
     * - This API is also consumed by LTE device-info and AT reporting paths.
     *
     * @par Platform Adaptation Example
     * @code{.c}
     * oprt_ret Qhal_sim_iccidGet(char iccid[QHAL_SIM_ICCID_LEN + 1])
     * {
     *     if (iccid == NULL)
     *     {
     *         return OPRT_INVALID_PARM;
     *     }
     *
     *     return chip_sim_get_iccid(iccid, QHAL_SIM_ICCID_LEN + 1);
     * }
     * @endcode
     *
     * @par Usage Example
     * @code{.c}
     * char iccid[QHAL_SIM_ICCID_LEN + 1] = {0};
     *
     * if (Qhal_sim_iccidGet(iccid) == OPRT_OK)
     * {
     *     // pass iccid to the device-info payload builder
     * }
     * @endcode
     */
    oprt_ret Qhal_sim_iccidGet(char iccid[QHAL_SIM_ICCID_LEN + 1]);

    /**
     * @brief Get the SIM phone number when the network or SIM exposes it.
     * @param[out] phonenum Buffer to store the phone-number string (size: QHAL_SIM_PHONENUM_LEN + 1)
     * @return OPRT_OK on success, otherwise an error code (refer to qhal_errorCode.h)
     * @note The returned value is typically the MSISDN when available.
     * @note This HAL uses the local 11-digit MSISDN form only; country-code
     *       formats such as `+86...` are outside this buffer contract.
     * @note The output buffer is null-terminated on success.
     * @note LTE_AT(optional)
     * @note LTE_Open(optional)
     * @note WIFI_HEX(optional)
     * @note WIFI_Open(optional)
     * @note BLE_HEX(optional)
     * @note BLE_Open(optional)
     *
     * @par Adaptation Requirements
     * - Return a text MSISDN when the platform can provide it.
     * - If the platform does not expose a phone number, return
     *   `OPRT_NOT_SUPPORTED`.
     *
     * @par Notes
     * - Upper layers usually zero-initialize this buffer and accept an empty
     *   result when the number is unavailable.
     *
     * @par Platform Adaptation Example
     * @code{.c}
     * oprt_ret Qhal_sim_phoneNumGet(char phonenum[QHAL_SIM_PHONENUM_LEN + 1])
     * {
     *     if (phonenum == NULL)
     *     {
     *         return OPRT_INVALID_PARM;
     *     }
     *
     *     if (!chip_sim_get_phone_number(phonenum, QHAL_SIM_PHONENUM_LEN + 1))
     *     {
     *         phonenum[0] = '\0';
     *         return OPRT_NOT_SUPPORTED;
     *     }
     *
     *     return OPRT_OK;
     * }
     * @endcode
     *
     * @par Usage Example
     * @code{.c}
     * char phonenum[QHAL_SIM_PHONENUM_LEN + 1] = {0};
     *
     * (void)Qhal_sim_phoneNumGet(phonenum);
     * // phoneNum may stay empty when the SIM/network does not expose MSISDN.
     * @endcode
     */
    oprt_ret Qhal_sim_phoneNumGet(char phonenum[QHAL_SIM_PHONENUM_LEN + 1]);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* __QHAL_SIM_H__ */
