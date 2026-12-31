/**
 * @file qth_dmpBind.h
 * @version 0.0.1
 * @date 2023.03.21
 * @brief The implements of binding process
 * @copyright Copyright 2022-2023 Quectel Inc. All Rights Reserved.
 */

#ifndef __QTH_DMPBIND_H__
#define __QTH_DMPBIND_H__

#include "qhal_types.h"

#ifdef __cplusplus
extern "C"
{
#endif

    /** @defgroup QTH_BIND_API Binding API Functions
     *  @{ */

    /**
     * @brief Initialize the binding module
     *
     * This function initializes the binding module, preparing it for operation.
     * It must be called before any binding operations to ensure all binding functions work properly.
     *
     * @return Operation result
     * @retval OPRT_OK Initialization successful
     * @retval Other values Initialization failed, returns corresponding error code
     */
    oprt_ret Qth_dmpBindInit(void);

    /**
     * @brief Set binding timeout period
     *
     * This function sets the maximum time allowed for the binding process to complete.
     * If the binding process times out, the device will not report binding code/secret to DMP.
     *
     * @param[in] msec Binding timeout period in milliseconds
     * @return Operation result
     * @retval OPRT_OK Setting successful
     * @retval Other values Setting failed, returns corresponding error code
     */
    oprt_ret Qth_bindSetBindingTime(quint32_t msec);

    /**
     * @brief Start reporting binding information
     *
     * This function initiates the process of reporting binding-related information to the DMP server.
     *
     * @return Operation result
     * @retval OPRT_OK Reporting started successfully
     * @retval Other values Reporting failed to start, returns corresponding error code
     */
    oprt_ret Qth_bindStartReport(void);

    /**
     * @brief Send device reset notification
     *
     * This function sends a notification to the server indicating that the device has been reset.
     *
     * @return Operation result
     * @retval OPRT_OK Notification sent successfully
     * @retval Other values Notification failed to send, returns corresponding error code
     */
    oprt_ret Qth_dmpBindSendRstNotify(void);

    /** @} */

#ifdef __cplusplus
}
#endif

#endif /* __QTH_DMPBIND_H__ */