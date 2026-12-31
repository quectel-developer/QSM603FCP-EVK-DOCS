/**
 * @file qhal_watchdog.h
 * @version 0.0.1
 * @date 2023.03.08
 * @brief Watchdog HAL driver interface.
 * @details If the project requires a watchdog, this header defines the common
 * initialization and refresh behavior expected by the SDK.
 *
 * @par Recommended Fallback Behavior
 * If the current platform or project stage does not use a watchdog, these APIs
 * may uniformly return `OPRT_NOT_SUPPORTED`.
 *
 * @par Reference Example
 * @code{.c}
 * oprt_ret Qhal_watchdog_init(Qhal_wdogCfg_t *cfg)
 * {
 *     if (cfg == NULL)
 *     {
 *         return OPRT_INVALID_PARM;
 *     }
 *
 *     chip_wdt_init(cfg->interval_ms);
 *     chip_wdt_start();
 *     return OPRT_OK;
 * }
 *
 * oprt_ret Qhal_watchdog_refresh(void)
 * {
 *     chip_wdt_feed();
 *     return OPRT_OK;
 * }
 * @endcode
 *
 * @note All APIs in this file are optional for platform adaptation.
 * @copyright Copyright 2022-2023 Quectel Inc. All Rights Reserved.
 */

#ifndef __QHAL_WATCHDOG_H__
#define __QHAL_WATCHDOG_H__

#include "qhal_types.h"

#ifdef __cplusplus
extern "C"
{
#endif

    /**
     * @brief Watchdog configuration.
     */
    typedef struct
    {
        quint32_t interval_ms; /**< Watchdog timeout in milliseconds */
    } Qhal_wdogCfg_t;

    /**
     * @brief Initialize and start the watchdog.
     * @param[in] cfg Watchdog configuration.
     * @return OPRT_OK on success, otherwise an error code.
     * @note After initialization, the watchdog must be refreshed before timeout expires.
     * @note LTE_AT(optional)
     * @note LTE_Open(optional)
     * @note WIFI_HEX(required)
     * @note WIFI_Open(required)
     * @note BLE_HEX(required)
     * @note BLE_Open(required)
     *
     * @par Requirements
     * - Validate the input configuration.
     * - Configure the watchdog timeout according to `cfg->interval_ms`.
     * - Start the watchdog if the platform combines configuration and start in
     *   the same API flow.
     *
     * @par Notes
     * - On platforms that do not use a watchdog in the current project, this
     *   API may return `OPRT_NOT_SUPPORTED`.
     * - Some platforms separate "init" and "start". In that case, this API
     *   should still complete whatever steps are necessary to make the watchdog
     *   active after a successful return.
     *
     * @par Platform Adaptation Example
     * @code{.c}
     * oprt_ret Qhal_watchdog_init(Qhal_wdogCfg_t *cfg)
     * {
     *     if (cfg == NULL)
     *     {
     *         return OPRT_INVALID_PARM;
     *     }
     *
     *     chip_wdt_init(cfg->interval_ms);
     *     chip_wdt_start();
     *     return OPRT_OK;
     * }
     * @endcode
     *
     * @par Usage Example
     * @code{.c}
     * oprt_ret app_watchdog_start(void)
     * {
     *     Qhal_wdogCfg_t cfg = {0};
     *
     *     cfg.interval_ms = 60000;
     *     return Qhal_watchdog_init(&cfg);
     * }
     * @endcode
     */
    oprt_ret Qhal_watchdog_init(Qhal_wdogCfg_t *cfg);

    /**
     * @brief Stop or deinitialize the watchdog.
     * @return OPRT_OK on success, otherwise an error code.
     * @note Some platforms do not support disabling the watchdog after startup and may return `OPRT_NOT_SUPPORTED`.
     * @note LTE_AT(optional)
     * @note LTE_Open(optional)
     * @note WIFI_HEX(optional)
     * @note WIFI_Open(optional)
     * @note BLE_HEX(optional)
     * @note BLE_Open(optional)
     *
     * @par Requirements
     * - Stop or release watchdog resources when the platform supports it.
     * - If the platform cannot disable the watchdog once started, return
     *   `OPRT_NOT_SUPPORTED` explicitly instead of leaving behavior undefined.
     *
     * @par Notes
     * - On many MCUs the watchdog cannot be turned off after it starts. This is
     *   acceptable as long as the return strategy is explicit.
     *
     * @par Platform Adaptation Example
     * @code{.c}
     * oprt_ret Qhal_watchdog_deinit(void)
     * {
     *     return OPRT_NOT_SUPPORTED;
     * }
     * @endcode
     *
     * @par Usage Example
     * @code{.c}
     * oprt_ret app_watchdog_stop(void)
     * {
     *     return Qhal_watchdog_deinit();
     * }
     * @endcode
     */
    oprt_ret Qhal_watchdog_deinit(void);

    /**
     * @brief Refresh (feed) the watchdog.
     * @return OPRT_OK on success, otherwise an error code.
     * @note LTE_AT(optional)
     * @note LTE_Open(optional)
     * @note WIFI_HEX(required)
     * @note WIFI_Open(required)
     * @note BLE_HEX(required)
     * @note BLE_Open(required)
     *
     * @par Requirements
     * - Feed the watchdog before the configured timeout expires.
     * - Keep the implementation lightweight enough to be called periodically
     *   from a health-check task or main loop.
     *
     * @par Notes
     * - If watchdog support is not enabled on the platform, this API may return
     *   `OPRT_NOT_SUPPORTED`.
     *
     * @par Platform Adaptation Example
     * @code{.c}
     * oprt_ret Qhal_watchdog_refresh(void)
     * {
     *     chip_wdt_feed();
     *     return OPRT_OK;
     * }
     * @endcode
     *
     * @par Usage Example
     * @code{.c}
     * static void app_watchdog_timer_cb(void *arg)
     * {
     *     (void)arg;
     *     Qhal_watchdog_refresh();
     * }
     * @endcode
     */
    oprt_ret Qhal_watchdog_refresh(void);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* __QHAL_WATCHDOG_H__ */
