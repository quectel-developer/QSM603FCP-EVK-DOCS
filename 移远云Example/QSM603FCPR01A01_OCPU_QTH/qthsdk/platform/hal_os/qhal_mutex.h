/**
 * @file qhal_mutex.h
 * @version 0.0.1
 * @date 2023.03.02
 * @brief Mutex HAL abstraction for shared-state protection.
 * @details These APIs are used by the cloud link manager, ACK manager,
 *          subscription manager, and other task-shared code paths that need
 *          mutual exclusion.
 *
 * @par Recommended Fallback Behavior
 * If the target platform cannot provide mutex support, return
 * `OPRT_NOT_SUPPORTED` explicitly. In LTE/WIFI builds in this repo, a real
 * mutex implementation is expected because multiple tasks share the same
 * state.
 * @note This header defines mutex API contracts in platform-common.
 *       Platform adaptation must provide concrete lock behavior.
 * @copyright Copyright 2022-2023 Quectel Inc. All Rights Reserved.
 */

#ifndef __QHAL_MUTEX_H__
#define __QHAL_MUTEX_H__

#include "qhal_types.h"
#include "qhal_os_define.h"

#ifdef __cplusplus
extern "C"
{
#endif

    /**
     * @brief Create and initialize a mutex.
     * @param[out] pMutexHandle Output mutex handle pointer.
     * @return OPRT_OK on success, otherwise error code (see qhal_errorCode.h).
     * @note LTE_AT(required)
     * @note LTE_Open(required)
     * @note WIFI_HEX(required)
     * @note WIFI_Open(required)
     * @note BLE_HEX(optional)
     * @note BLE_Open(optional)
     *
     * @par Requirements
     * - Create and initialize a valid opaque mutex handle.
     * - Store the created handle in `pMutexHandle`.
     * - Return `OPRT_NOT_SUPPORTED` explicitly if the platform does not expose
     *   mutex support.
     *
     * @par Notes
     * - Upper-layer code in this repo uses mutexes around shared lists, link
     *   state, and callback bookkeeping.
     * - The handle is opaque to upper layers and should remain valid until
     *   `Qhal_mutex_release()` is called.
     *
     * @par Platform Adaptation Example
     * @code{.c}
     * oprt_ret Qhal_mutex_init(Qhal_mutex_t *pMutexHandle)
     * {
     *     chip_mutex_handle_t nativeHandle;
     *
     *     if (pMutexHandle == NULL)
     *     {
     *         return OPRT_INVALID_PARM;
     *     }
     *
     *     if (chip_mutex_create(&nativeHandle) != CHIP_OK)
     *     {
     *         return OPRT_MUTEX_CREAT_FAILED;
     *     }
     *
     *     *pMutexHandle = (Qhal_mutex_t)nativeHandle;
     *     return OPRT_OK;
     * }
     * @endcode
     *
     * @par Usage Example
     * @code{.c}
     * static Qhal_mutex_t ackMgrMutex = NULL;
     *
     * if (ackMgrMutex == NULL && Qhal_mutex_init(&ackMgrMutex) != OPRT_OK)
     * {
     *     return FALSE;
     * }
     * @endcode
     */
    oprt_ret Qhal_mutex_init(Qhal_mutex_t *pMutexHandle);

    /**
     * @brief Lock a mutex.
     * @param[in] pMutexHandle Mutex handle.
     * @return OPRT_OK on success, otherwise error code (see qhal_errorCode.h).
     * @note Lock behavior (recursive or non-recursive) depends on platform adaptation.
     * @note This API has no timeout parameter. Most adaptations block until the mutex is acquired or an internal error occurs.
     * @note LTE_AT(required)
     * @note LTE_Open(required)
     * @note WIFI_HEX(required)
     * @note WIFI_Open(required)
     * @note BLE_HEX(optional)
     * @note BLE_Open(optional)
     *
     * @par Requirements
     * - Block until the specified mutex is acquired, or return an error when
     *   the platform reports a failure.
     * - Return `OPRT_NOT_SUPPORTED` explicitly if mutex support is omitted.
     *
     * @par Notes
     * - This repo uses mutexes to serialize access to shared cloud and network
     *   state.
     * - Recursive or non-recursive behavior remains platform-specific.
     *
     * @par Platform Adaptation Example
     * @code{.c}
     * oprt_ret Qhal_mutex_lock(Qhal_mutex_t handle)
     * {
     *     if (chip_mutex_lock((chip_mutex_handle_t)handle, CHIP_WAIT_FOREVER) != CHIP_OK)
     *     {
     *         return OPRT_MUTEX_LOCK_FAILED;
     *     }
     *
     *     return OPRT_OK;
     * }
     * @endcode
     *
     * @par Usage Example
     * @code{.c}
     * Qhal_mutex_lock(ackMgrMutex);
     * Quos_twllAdd(&ackMgrHead, &node->head);
     * Qhal_mutex_unlock(ackMgrMutex);
     * @endcode
     */
    oprt_ret Qhal_mutex_lock(Qhal_mutex_t pMutexHandle);

    /**
     * @brief Unlock a mutex.
     * @param[in] pMutexHandle Mutex handle.
     * @return OPRT_OK on success, otherwise error code (see qhal_errorCode.h).
     * @note Caller/ownership rules depend on platform adaptation.
     * @note LTE_AT(required)
     * @note LTE_Open(required)
     * @note WIFI_HEX(required)
     * @note WIFI_Open(required)
     * @note BLE_HEX(optional)
     * @note BLE_Open(optional)
     *
     * @par Requirements
     * - Release the specified mutex lock when mutex support is implemented.
     * - Return `OPRT_NOT_SUPPORTED` explicitly if mutex support is omitted.
     *
     * @par Notes
     * - Ownership checks are platform-specific.
     * - Keep the unlock path paired with the corresponding lock path in the
     *   upper layer.
     *
     * @par Platform Adaptation Example
     * @code{.c}
     * oprt_ret Qhal_mutex_unlock(Qhal_mutex_t handle)
     * {
     *     if (chip_mutex_unlock((chip_mutex_handle_t)handle) != CHIP_OK)
     *     {
     *         return OPRT_MUTEX_UNLOCK_FAILED;
     *     }
     *
     *     return OPRT_OK;
     * }
     * @endcode
     *
     * @par Usage Example
     * @code{.c}
     * Qhal_mutex_lock(ackMgrMutex);
     * Quos_twllDelete(&ackMgrHead, &node->head);
     * Qhal_mutex_unlock(ackMgrMutex);
     * @endcode
     */
    oprt_ret Qhal_mutex_unlock(Qhal_mutex_t pMutexHandle);

    /**
     * @brief Destroy and release a mutex.
     * @param[in] pMutexHandle Mutex handle.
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
     * - Destroy the mutex and release the associated resources when supported by
     *   the platform.
     * - If mutex support is intentionally omitted, return
     *   `OPRT_NOT_SUPPORTED`.
     *
     * @par Notes
     * - After successful release, the mutex handle should be treated as invalid
     *   and must not be reused.
     * - Set the caller-side handle to `NULL` or an equivalent invalid value
     *   after release.
     *
     * @par Platform Adaptation Example
     * @code{.c}
     * oprt_ret Qhal_mutex_release(Qhal_mutex_t handle)
     * {
     *     if (chip_mutex_delete((chip_mutex_handle_t)handle) != CHIP_OK)
     *     {
     *         return OPRT_MUTEX_RELEASE_FAILED;
     *     }
     *
     *     return OPRT_OK;
     * }
     * @endcode
     *
     * @par Usage Example
     * @code{.c}
     * if (ackMgrMutex != NULL)
     * {
     *     (void)Qhal_mutex_release(ackMgrMutex);
     *     ackMgrMutex = NULL;
     * }
     * @endcode
     */
    oprt_ret Qhal_mutex_release(Qhal_mutex_t pMutexHandle);

#ifdef __cplusplus
}
#endif

#endif /* __QHAL_MUTEX_H__ */
