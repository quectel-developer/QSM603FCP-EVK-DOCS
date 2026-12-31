/**
 * @file qhal_thread.h
 * @version 0.0.1
 * @date 2023.03.02
 * @brief Thread/task HAL abstraction for background work.
 * @details These APIs are used to start the QTH main loop and other worker
 *          tasks that coordinate cloud, OTA, and network state machines.
 *
 * @par Recommended Fallback Behavior
 * If the current project does not rely on platform thread support, these APIs
 * may explicitly return `OPRT_NOT_SUPPORTED`. In LTE/WIFI builds in this repo,
 * real task creation is normally expected.
 * @note This header only defines the common API contract.
 *       Thread scheduling, lifecycle, and priority mapping are platform-dependent.
 * @copyright Copyright 2022-2023 Quectel Inc. All Rights Reserved.
 */

#ifndef __QHAL_THREAD_H__
#define __QHAL_THREAD_H__

#include "qhal_types.h"
#include "qhal_os_define.h"

#ifdef __cplusplus
extern "C"
{
#endif

    /**
     * @brief Thread priority abstraction.
     */
    typedef enum
    {
        QHAL_THREAD_PRIO_HIGH = 0, /**< High priority thread */
        QHAL_THREAD_PRIO_MIDHIGH,  /**< Medium-high priority thread */
        QHAL_THREAD_PRIO_MID,      /**< Medium priority thread */
        QHAL_THREAD_PRIO_MIDLOW,   /**< Medium-low priority thread */
        QHAL_THREAD_PRIO_LOW       /**< Low priority thread */
    } Qhal_threadPrio_e;

    /**
     * @brief Create and start a thread.
     * @param[out] thread Output thread handle pointer.
     * @param[in] name Thread name string.
     * @param[in] stack_size Requested stack size, typically in bytes.
     * @param[in] priority Thread priority.
     * @param[in] func Thread entry function.
     * @param[in] arg Entry argument pointer.
     * @return OPRT_OK on success, otherwise error code (see qhal_errorCode.h).
     * @note LTE_AT(required)
     * @note LTE_Open(required)
     * @note WIFI_HEX(required)
     * @note WIFI_Open(required)
     * @note BLE_HEX(optional)
     * @note BLE_Open(optional)
     *
     * @par Requirements
     * - Create a runnable thread or task on the target platform.
     * - Map `stack_size` and `priority` to the closest platform-native values.
     * - When the platform thread API manages stacks internally, pass the size
     *   hint only and do not allocate a separate heap-backed stack buffer.
     * - If the project does not use thread APIs, return `OPRT_NOT_SUPPORTED`
     *   explicitly.
     *
     * @par Notes
     * - Priority mapping is platform-dependent and does not need to preserve a
     *   one-to-one relationship with the enumeration values.
     * - `name` is typically used for debugging or task identification only.
     *
     * @par Platform Adaptation Example
     * @code{.c}
     * oprt_ret Qhal_thread_create(Qhal_thread_t *thread,
     *                             char *name,
     *                             quint32_t stack_size,
     *                             Qhal_threadPrio_e priority,
     *                             Qhal_threadFunc_f func,
     *                             void *arg)
     * {
     *     quint8_t native_prio = 0;
     *     chip_thread_handle_t native_thread = NULL;
     *
     *     if (thread == NULL)
     *     {
     *         return OPRT_INVALID_PARM;
     *     }
     *
     *     switch (priority)
     *     {
     *     case QHAL_THREAD_PRIO_HIGH:    native_prio = 98;  break;
     *     case QHAL_THREAD_PRIO_MIDHIGH: native_prio = 99;  break;
     *     case QHAL_THREAD_PRIO_MID:     native_prio = 100; break;
     *     case QHAL_THREAD_PRIO_MIDLOW:  native_prio = 101; break;
     *     case QHAL_THREAD_PRIO_LOW:     native_prio = 102; break;
     *     default:
     *         return OPRT_INVALID_PARM;
     *     }
     *
     *     if (chip_thread_create(&native_thread, NULL, stack_size, native_prio, name, func, arg) != CHIP_OK)
     *     {
     *         return OPRT_THRD_CREAT_FAILED;
     *     }
     *
     *     *thread = (Qhal_thread_t)native_thread;
     *     return OPRT_OK;
     * }
     * @endcode
     *
     * @par Usage Example
     * @code{.c}
     * Qhal_thread_t kernelThread = NULL;
     * if (Qhal_thread_create(&kernelThread, "QTH", 4 * 1024, QHAL_THREAD_PRIO_MID, ql_iotRun, NULL) != OPRT_OK)
     * {
     *     return FALSE;
     * }
     * @endcode
     */
    oprt_ret Qhal_thread_create(Qhal_thread_t *thread,
                                char *name,
                                quint32_t stack_size,
                                Qhal_threadPrio_e priority,
                                Qhal_threadFunc_f func,
                                void *arg);

    /**
     * @brief Delete a thread or release its handle, depending on platform behavior.
     * @param[in] thread Thread handle.
     * @return OPRT_OK on success, otherwise error code (see qhal_errorCode.h).
     * @note Final behavior is defined by platform adaptation and may map to task deletion,
     *       self-exit, or handle cleanup.
     * @note LTE_AT(required)
     * @note LTE_Open(required)
     * @note WIFI_HEX(required)
     * @note WIFI_Open(required)
     * @note BLE_HEX(optional)
     * @note BLE_Open(optional)
     *
     * @par Requirements
     * - Release, delete, or clean up the specified thread according to the
     *   target platform behavior.
     * - If thread support is intentionally omitted, return
     *   `OPRT_NOT_SUPPORTED`.
     *
     * @par Notes
     * - Depending on the platform, this API may map to task deletion, self-exit,
     *   handle cleanup, or a combination of those actions.
     * - `Qhal_thread_release(NULL)` is used in the QTH startup task to exit the
     *   current worker after initialization completes.
     * - Platforms should define a single exit path for the current thread:
     *   either release the current thread inside `Qhal_thread_release(NULL)` or
     *   return and terminate through `QHAL_THREAD_END`, but avoid both.
     *
     * @par Platform Adaptation Example
     * @code{.c}
     * oprt_ret Qhal_thread_release(Qhal_thread_t thread)
     * {
     *     if (thread == NULL)
     *     {
     *         chip_thread_handle_t currentThread = chip_thread_current();
     *         return (chip_thread_delete(currentThread) == CHIP_OK) ? OPRT_OK : OPRT_THRD_RELEASE_FAILED;
     *     }
     *
     *     return (chip_thread_delete((chip_thread_handle_t)thread) == CHIP_OK) ? OPRT_OK : OPRT_THRD_RELEASE_FAILED;
     * }
     * @endcode
     *
     * @par Usage Example
     * @code{.c}
     * if (need_self_exit)
     * {
     *     (void)Qhal_thread_release((Qhal_thread_t)NULL);
     *     return OPRT_OK;
     * }
     * @endcode
     */
    oprt_ret Qhal_thread_release(Qhal_thread_t thread);

#ifdef __cplusplus
}
#endif

#endif /* __QHAL_THREAD_H__ */
