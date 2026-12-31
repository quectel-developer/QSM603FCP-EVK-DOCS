/**
 * @file qth_dmpInfo.h
 * @version 0.0.1
 * @date 2023.03.21
 * @brief The implements of device information management
 * @copyright Copyright 2022-2023 Quectel Inc. All Rights Reserved.
 */

#ifndef __QTH_DMPINFO_H__
#define __QTH_DMPINFO_H__

#include "qhal_types.h"

#ifdef __cplusplus
extern "C"
{
#endif

    /** @defgroup QTH_DEVINFO_API Device Information API Functions
     *  @{ */

    /**
     * @brief Initialize the device information module
     *
     * This function initializes the device information module, preparing it for operation.
     * It must be called before any device information operations.
     *
     * @return Operation result
     * @retval OPRT_OK Initialization successful
     * @retval Other values Initialization failed, returns corresponding error code
     */
    oprt_ret Qth_dmpInfoInit(void);

    /**
     * @brief Report device information to DMP server
     *
     * This function sends specified device information data to the DMP server.
     *
     * @param[in] ids Array of device information IDs to report
     * @param[in] size Number of device information IDs in the array
     * @return Operation result
     * @retval OPRT_OK Reporting successful
     * @retval Other values Reporting failed, returns corresponding error code
     * @note When size is 0, all available ID data will be reported
     */
    oprt_ret Qth_wanSendDevInfo(quint16_t ids[], quint32_t size);

    /**
     * @brief Report device status to DMP server
     *
     * This function sends specified device status data to the DMP server.
     *
     * @param[in] ids Array of device status IDs to report
     * @param[in] size Number of device status IDs in the array
     * @return Operation result
     * @retval OPRT_OK Reporting successful
     * @retval Other values Reporting failed, returns corresponding error code
     * @note When size is 0, all available ID data will be reported
     */
    oprt_ret Qth_wanSendDevStatus(quint16_t ids[], quint32_t size);

    /** @} */

#ifdef __cplusplus
}
#endif

#endif /* __QTH_DMPINFO_H__ */