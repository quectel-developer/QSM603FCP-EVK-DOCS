/**
 * @file qhal_timer.h
 * @version 0.0.1
 * @date 2023.03.08
 * @brief Timer HAL driver interface.
 * @details This header abstracts platform timer instances used for timeout and
 * periodic callback scenarios.
 *
 * @par Recommended Fallback Behavior
 * If the current project does not rely on timer capabilities, all APIs may
 * explicitly return `OPRT_NOT_SUPPORTED`.
 * @note All APIs in this file are optional for platform adaptation.
 * @copyright Copyright 2022-2023 Quectel Inc. All Rights Reserved.
 */

#ifndef __QHAL_TIMER_H__
#define __QHAL_TIMER_H__

#include "qhal_types.h"
#include "qhal_driver_define.h"

#ifdef __cplusplus
extern "C"
{
#endif

    /**
     * @brief Timer operation mode.
     */
    typedef enum
    {
        QHAL_TIMER_MODE_ONCE = 0, /**< One-shot timer mode */
        QHAL_TIMER_MODE_PERIOD    /**< Periodic timer mode */
    } Qhal_timerMode_e;

    /**
     * @brief Timer ISR callback type.
     * @param[in] args User argument registered in `Qhal_timerCfg_t`.
     */
    typedef void (*Qhal_timerIsrCb_f)(void *args);

    /**
     * @brief Timer configuration.
     */
    typedef struct
    {
        Qhal_timerMode_e mode; /**< Timer operation mode (periodic or one-shot) */
        Qhal_timerIsrCb_f cb;  /**< Timer callback function to be invoked on expiration */
        void *args;            /**< Arguments to pass to the callback function */
    } Qhal_timerCfg_t;

    /**
     * @brief Initialize a timer instance.
     * @param[in] timer_id Timer ID.
     * @param[in] cfg Timer configuration.
     * @return OPRT_OK on success, otherwise an error code.
     * @note LTE_AT(optional)
     * @note LTE_Open(optional)
     * @note WIFI_HEX(optional)
     * @note WIFI_Open(optional)
     * @note BLE_HEX(optional)
     * @note BLE_Open(optional)
     *
     * @par Requirements
     * - Initialize the specified timer instance and apply the callback
     *   configuration in `cfg`.
     * - If the project does not use timer functionality, return
     *   `OPRT_NOT_SUPPORTED`.
     *
     * @par Notes
     * - The exact mapping between `Qhal_timerMode_e` and platform-native timer
     *   modes is platform-dependent.
     *
     * @par Platform Adaptation Example
     * @code{.c}
     * static chip_timer_id_t chip_timer_id_map[] = {CHIP_TIMER_0, CHIP_TIMER_1};
     * static Qhal_timerCfg_t g_timer_cfg[QHAL_TIMER_NUM_MAX] = {0};
     *
     * oprt_ret Qhal_timer_init(Qhal_timerNum_e timer_id, Qhal_timerCfg_t *cfg)
     * {
     *     if (timer_id >= QHAL_TIMER_NUM_MAX || cfg == NULL)
     *     {
     *         return OPRT_INVALID_PARM;
     *     }
     *
     *     memcpy(&g_timer_cfg[timer_id], cfg, sizeof(Qhal_timerCfg_t));
     *     return OPRT_OK;
     * }
     * @endcode
     */
    oprt_ret Qhal_timer_init(Qhal_timerNum_e timer_id, Qhal_timerCfg_t *cfg);

    /**
     * @brief Start a timer.
     * @param[in] timer_id Timer ID.
     * @param[in] us Timeout interval in microseconds.
     * @return OPRT_OK on success, otherwise an error code.
     * @note LTE_AT(optional)
     * @note LTE_Open(optional)
     * @note WIFI_HEX(optional)
     * @note WIFI_Open(optional)
     * @note BLE_HEX(optional)
     * @note BLE_Open(optional)
     *
     * @par Requirements
     * - Start the specified timer using microseconds as the timeout unit.
     * - Return `OPRT_NOT_SUPPORTED` explicitly when timer start behavior is not
     *   implemented.
     *
     * @par Notes
     * - The timeout unit must stay consistent with the `us` argument and with
     *   the timer configuration expected by the upper layer.
     *
     * @par Platform Adaptation Example
     * @code{.c}
     * oprt_ret Qhal_timer_start(Qhal_timerNum_e timer_id, quint32_t us)
     * {
     *     if (timer_id >= QHAL_TIMER_NUM_MAX)
     *     {
     *         return OPRT_INVALID_PARM;
     *     }
     *
     *     chip_timer_config(chip_timer_id_map[timer_id], us, g_timer_cfg[timer_id].mode);
     *     chip_timer_irq_enable(chip_timer_id_map[timer_id],
     *                           (timer_id == QHAL_TIMER_NUM_0) ? 1 : 2);
     *     chip_timer_start(chip_timer_id_map[timer_id],
     *                      g_timer_cfg[timer_id].cb,
     *                      g_timer_cfg[timer_id].args);
     *     return OPRT_OK;
     * }
     * @endcode
     */
    oprt_ret Qhal_timer_start(Qhal_timerNum_e timer_id, quint32_t us);

    /**
     * @brief Stop a timer.
     * @param[in] timer_id Timer ID.
     * @return OPRT_OK on success, otherwise an error code.
     * @note LTE_AT(optional)
     * @note LTE_Open(optional)
     * @note WIFI_HEX(optional)
     * @note WIFI_Open(optional)
     * @note BLE_HEX(optional)
     * @note BLE_Open(optional)
     *
     * @par Requirements
     * - Stop the specified timer when the platform supports stop control.
     * - Return `OPRT_NOT_SUPPORTED` explicitly when timers are not used in the
     *   current project.
     *
     * @par Notes
     * - This API should stop either one-shot or periodic timers without
     *   destroying the timer configuration.
     *
     * @par Platform Adaptation Example
     * @code{.c}
     * oprt_ret Qhal_timer_stop(Qhal_timerNum_e timer_id)
     * {
     *     if (timer_id >= QHAL_TIMER_NUM_MAX)
     *     {
     *         return OPRT_INVALID_PARM;
     *     }
     *
     *     chip_timer_stop(chip_timer_id_map[timer_id]);
     *     return OPRT_OK;
     * }
     * @endcode
     */
    oprt_ret Qhal_timer_stop(Qhal_timerNum_e timer_id);

    /**
     * @brief Deinitialize a timer instance.
     * @param[in] timer_id Timer ID.
     * @return OPRT_OK on success, otherwise an error code.
     * @note Some platforms may keep timer resources static and return `OPRT_NOT_SUPPORTED`.
     * @note LTE_AT(optional)
     * @note LTE_Open(optional)
     * @note WIFI_HEX(optional)
     * @note WIFI_Open(optional)
     * @note BLE_HEX(optional)
     * @note BLE_Open(optional)
     *
     * @par Requirements
     * - Deinitialize the specified timer and release related resources when
     *   supported.
     * - Return `OPRT_NOT_SUPPORTED` explicitly when timer resources are static
     *   or timer support is omitted.
     *
     * @par Notes
     * - Some platforms keep timer instances statically allocated and therefore
     *   do not require real deinitialization.
     *
     * @par Platform Adaptation Example
     * @code{.c}
     * oprt_ret Qhal_timer_deinit(Qhal_timerNum_e timer_id)
     * {
     *     if (timer_id >= QHAL_TIMER_NUM_MAX)
     *     {
     *         return OPRT_INVALID_PARM;
     *     }
     *
     *     chip_timer_stop(chip_timer_id_map[timer_id]);
     *     chip_timer_irq_disable(chip_timer_id_map[timer_id]);
     *     memset(&g_timer_cfg[timer_id], 0, sizeof(Qhal_timerCfg_t));
     *     return chip_timer_deinit(chip_timer_id_map[timer_id]) == CHIP_OK ? OPRT_OK : OPRT_NOT_SUPPORTED;
     * }
     * @endcode
     */
    oprt_ret Qhal_timer_deinit(Qhal_timerNum_e timer_id);

    /**
     * @brief Get the current timer interval.
     * @param[in] timer_id Timer ID.
     * @param[out] us Pointer to receive the current interval in microseconds.
     * @return OPRT_OK on success, otherwise an error code.
     * @note This API is optional and may return `OPRT_NOT_SUPPORTED`.
     * @note LTE_AT(optional)
     * @note LTE_Open(optional)
     * @note WIFI_HEX(optional)
     * @note WIFI_Open(optional)
     * @note BLE_HEX(optional)
     * @note BLE_Open(optional)
     *
     * @par Requirements
     * - Report the current configured or running timer interval in microseconds
     *   when supported.
     * - Return `OPRT_NOT_SUPPORTED` explicitly when interval query support is
     *   unavailable.
     *
     * @par Notes
     * - Depending on the platform, this API may return the configured timeout,
     *   the remaining time, or another timer-related interval. That behavior
     *   should be documented by the adaptation.
     *
     * @par Platform Adaptation Example
     * @code{.c}
     * oprt_ret Qhal_timer_get(Qhal_timerNum_e timer_id, quint32_t *us)
     * {
     *     if (timer_id >= QHAL_TIMER_NUM_MAX || us == NULL)
     *     {
     *         return OPRT_INVALID_PARM;
     *     }
     *
     *     return chip_timer_get_timeout(chip_timer_id_map[timer_id], us) == CHIP_OK ? OPRT_OK : OPRT_NOT_SUPPORTED;
     * }
     * @endcode
     */
    oprt_ret Qhal_timer_get(Qhal_timerNum_e timer_id, quint32_t *us);

    /**
     * @brief Set a timer interval without starting the timer.
     * @param[in] timer_id Timer ID.
     * @param[in] us Timeout interval in microseconds.
     * @return OPRT_OK on success, otherwise an error code.
     * @note This API is optional and may return `OPRT_NOT_SUPPORTED`.
     * @note LTE_AT(optional)
     * @note LTE_Open(optional)
     * @note WIFI_HEX(optional)
     * @note WIFI_Open(optional)
     * @note BLE_HEX(optional)
     * @note BLE_Open(optional)
     *
     * @par Requirements
     * - Update the timeout interval without starting the timer when the target
     *   platform supports such behavior.
     * - Return `OPRT_NOT_SUPPORTED` explicitly when this capability is not
     *   needed or not supported.
     *
     * @par Notes
     * - Some platforms apply the new interval immediately, while others apply it
     *   on the next `Qhal_timer_start()`.
     *
     * @par Platform Adaptation Example
     * @code{.c}
     * oprt_ret Qhal_timer_setTimeout(Qhal_timerNum_e timer_id, quint32_t us)
     * {
     *     if (timer_id >= QHAL_TIMER_NUM_MAX)
     *     {
     *         return OPRT_INVALID_PARM;
     *     }
     *
     *     return chip_timer_set_timeout(chip_timer_id_map[timer_id], us) == CHIP_OK ? OPRT_OK : OPRT_NOT_SUPPORTED;
     * }
     * @endcode
     */
    oprt_ret Qhal_timer_setTimeout(Qhal_timerNum_e timer_id, quint32_t us);

#ifdef __cplusplus
} // extern "C"
#endif /* __cplusplus */

#endif /* __QHAL_TIMER_H__ */
