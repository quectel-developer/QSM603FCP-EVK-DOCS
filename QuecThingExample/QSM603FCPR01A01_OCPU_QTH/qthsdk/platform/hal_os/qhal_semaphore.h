/**
 * @file qhal_semaphore.h
 * @version 0.0.1
 * @date 2023.03.02
 * @brief Counting semaphore HAL abstraction for task coordination.
 * @details These APIs are used by the cloud kernel, OTA wait flows, and AT
 *          publish synchronization to coordinate cross-task events.
 *
 * @par Recommended Fallback Behavior
 * If the current project does not rely on semaphore-based synchronization, all
 * APIs may explicitly return `OPRT_NOT_SUPPORTED`. In LTE/WIFI builds in this
 * repo, a real semaphore implementation is normally expected.
 * @note This header defines semaphore API contracts in platform-common.
 *       Platform adaptation must provide concrete synchronization behavior.
 * @copyright Copyright 2022-2023 Quectel Inc. All Rights Reserved.
 */

#ifndef __QHAL_SEMAPHORE_H__
#define __QHAL_SEMAPHORE_H__

#include "qhal_types.h"
#include "qhal_os_define.h"

#ifdef __cplusplus
extern "C"
{
#endif

#define QHAL_SEM_WAIT_FOREVER 0xFFFFFFFF /**< Wait forever timeout (ms) */

    /**
     * @brief Create and initialize a semaphore.
     * @param[out] handle Output semaphore handle pointer.
     * @param[in] sem_cnt Initial semaphore count.
     * @param[in] sem_max Maximum semaphore count. Some platforms may ignore this value.
     * @return OPRT_OK on success, otherwise error code (see qhal_errorCode.h).
     * @note LTE_AT(required)
     * @note LTE_Open(required)
     * @note WIFI_HEX(required)
     * @note WIFI_Open(required)
     * @note BLE_HEX(optional)
     * @note BLE_Open(optional)
     *
     * @par Requirements
     * - Create the semaphore and initialize it with `sem_cnt`.
     * - Honor `sem_max` when the target platform supports a maximum count.
     * - If semaphores are not used in the current project, return
     *   `OPRT_NOT_SUPPORTED` explicitly.
     *
     * @par Notes
     * - Some platforms only support binary semaphores or do not enforce
     *   `sem_max` strictly.
     * - `sem_max` can be treated as advisory when the native API does not
     *   expose an explicit ceiling.
     * - In this repo, semaphores are used by OTA response waits and background
     *   task synchronization.
     *
     * @par Platform Adaptation Example
     * @code{.c}
     * oprt_ret Qhal_semaphore_init(Qhal_sem_t *handle, quint32_t sem_cnt, quint32_t sem_max)
     * {
     *     chip_sem_handle_t nativeSem;
     *
     *     if (handle == NULL)
     *     {
     *         return OPRT_INVALID_PARM;
     *     }
     *
     *     if (chip_sem_create(&nativeSem, sem_cnt, sem_max, CHIP_QUEUE_FIFO) != CHIP_OK)
     *     {
     *         return OPRT_SEM_CREAT_FAILED;
     *     }
     *
     *     *handle = (Qhal_sem_t)nativeSem;
     *     return OPRT_OK;
     * }
     * @endcode
     *
     * @par Usage Example
     * @code{.c}
     * if (Qhal_semaphore_init(&ql_kernelSem, 0, 1) != OPRT_OK)
     * {
     *     return FALSE;
     * }
     * @endcode
     *
     */
    oprt_ret Qhal_semaphore_init(Qhal_sem_t *handle, quint32_t sem_cnt, quint32_t sem_max);

    /**
     * @brief Wait for and acquire a semaphore.
     * @param[in] handle Semaphore handle.
     * @param[in] timeout Timeout in milliseconds, `QHAL_SEM_WAIT_FOREVER` for infinite wait.
     * @return OPRT_OK on success, otherwise error code (see qhal_errorCode.h).
     * @note LTE_AT(required)
     * @note LTE_Open(required)
     * @note WIFI_HEX(required)
     * @note WIFI_Open(required)
     * @note BLE_HEX(optional)
     * @note BLE_Open(optional)
     *
     * @par Requirements
     * - Wait on the semaphore with the specified timeout policy.
     * - Support `QHAL_SEM_WAIT_FOREVER` as an infinite wait when the platform
     *   provides such behavior.
     * - Return `OPRT_NOT_SUPPORTED` explicitly when semaphore support is not
     *   implemented.
     *
     * @par Notes
     * - Timeout units are milliseconds unless the platform adaptation
     *   explicitly documents additional conversion behavior.
     * - This repo uses the semaphore for OTA waits and kernel task gating.
     *
     * @par Platform Adaptation Example
     * @code{.c}
     * oprt_ret Qhal_semaphore_wait(Qhal_sem_t handle, quint32_t timeout)
     * {
     *     quint32_t waitTicks;
     *
     *     if (handle == NULL)
     *     {
     *         return OPRT_INVALID_PARM;
     *     }
     *
     *     waitTicks = (timeout == QHAL_SEM_WAIT_FOREVER) ? CHIP_WAIT_FOREVER : chip_ms_to_ticks(timeout);
     *     if (chip_sem_wait((chip_sem_handle_t)handle, waitTicks) != CHIP_OK)
     *     {
     *         return OPRT_SEM_WAIT_FAILED;
     *     }
     *
     *     return OPRT_OK;
     * }
     * @endcode
     *
     * @par Usage Example
     * @code{.c}
     * if (idle > 0)
     * {
     *     Qhal_semaphore_wait(ql_kernelSem, idle);
     * }
     * @endcode
     *
     */
    oprt_ret Qhal_semaphore_wait(Qhal_sem_t handle, quint32_t timeout);

    /**
     * @brief Post a semaphore.
     * @param[in] handle Semaphore handle.
     * @return OPRT_OK on success, otherwise error code (see qhal_errorCode.h).
     * @note LTE_AT(required)
     * @note LTE_Open(required)
     * @note WIFI_HEX(required)
     * @note WIFI_Open(required)
     * @note BLE_HEX(optional)
     * @note BLE_Open(optional)
     *
     * @par Requirements
     * - Increment or release the semaphore according to the platform semaphore
     *   model.
     * - Return `OPRT_NOT_SUPPORTED` explicitly when semaphores are not part of
     *   the current project adaptation.
     *
     * @par Notes
     * - Overflow handling when the semaphore reaches its maximum count is
     *   platform-dependent.
     * - Upper layers in this repo use `Qhal_semaphore_post()` to wake workers
     *   after configuration, ACK, or OTA events arrive.
     *
     * @par Platform Adaptation Example
     * @code{.c}
     * oprt_ret Qhal_semaphore_post(Qhal_sem_t handle)
     * {
     *     if (handle == NULL)
     *     {
     *         return OPRT_INVALID_PARM;
     *     }
     *
     *     if (chip_sem_post((chip_sem_handle_t)handle) != CHIP_OK)
     *     {
     *         return OPRT_SEM_POST_FAILED;
     *     }
     *
     *     return OPRT_OK;
     * }
     * @endcode
     *
     * @par Usage Example
     * @code{.c}
     * Qhal_semaphore_post(ql_kernelSem);
     * @endcode
     *
     */
    oprt_ret Qhal_semaphore_post(Qhal_sem_t handle);

    /**
     * @brief Destroy and release a semaphore.
     * @param[in] handle Semaphore handle.
     * @return OPRT_OK on success, otherwise error code (see qhal_errorCode.h).
     * @note After release, the handle is invalid.
     * @note LTE_AT(required)
     * @note LTE_Open(required)
     * @note WIFI_HEX(required)
     * @note WIFI_Open(required)
     * @note BLE_HEX(optional)
     * @note BLE_Open(optional)
     *
     * @par Requirements
     * - Destroy the semaphore and release the related resources when supported.
     * - Return `OPRT_NOT_SUPPORTED` explicitly if the adaptation omits semaphore
     *   support.
     *
     * @par Notes
     * - After successful release, the semaphore handle should be treated as
     *   invalid.
     * - Clear the caller-side handle after release when possible.
     *
     * @par Platform Adaptation Example
     * @code{.c}
     * oprt_ret Qhal_semaphore_release(Qhal_sem_t handle)
     * {
     *     if (handle == NULL)
     *     {
     *         return OPRT_INVALID_PARM;
     *     }
     *
     *     if (chip_sem_delete((chip_sem_handle_t)handle) != CHIP_OK)
     *     {
     *         return OPRT_SEM_RELEASE_FAILED;
     *     }
     *
     *     return OPRT_OK;
     * }
     * @endcode
     *
     * @par Usage Example
     * @code{.c}
     * if (ql_kernelSem != NULL)
     * {
     *     (void)Qhal_semaphore_release(ql_kernelSem);
     *     ql_kernelSem = NULL;
     * }
     * @endcode
     *
     */
    oprt_ret Qhal_semaphore_release(Qhal_sem_t handle);

#ifdef __cplusplus
}
#endif

#endif /* __QHAL_SEMAPHORE_H__ */
