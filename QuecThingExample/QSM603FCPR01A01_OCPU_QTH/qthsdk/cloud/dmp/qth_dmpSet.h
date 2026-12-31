/**
 * @file qth_dmpSet.h
 * @version 0.0.1
 * @date 2023.03.08
 * @brief Cloud-active provisioning module interface definitions.
 * @copyright Copyright 2022-2023 Quectel Inc. All Rights Reserved.
 */

#ifndef __QTH_DMPSET_H__
#define __QTH_DMPSET_H__

#include "qhal_types.h"

#ifdef __cplusplus
extern "C"
{
#endif

    /**
     * @defgroup QTH_DMPSET_API DMP Cloud Set API
     * @brief Functions for handling cloud-active provisioning operations.
     * @{
     */

    /**
     * @brief Handle platform configuration received from DMP.
     * @param [in] ttlvHead: Pointer to TTLV data structure received from DMP.
     * @return void
     */
    void Qth_dmpSetPlatformCfg(void *ttlvHead);

    /**
     * @brief Check if DMP set operation is currently running.
     * @param [in] info: Double pointer to product information structure.
     * @return true if DMP set is running, false otherwise.
     */
    qbool Qth_dmpSetIsRunning(void **info);

    /**
     * @brief Delete temporary product information.
     * @param [in] isSave: Flag indicating whether to save the deletion to flash memory.
     *                     true: Save changes to flash
     *                     false: Do not save changes to flash
     * @return OPRT_OK on success. Others on error, please refer to qth_errorCode.h.
     */
    oprt_ret Qth_dmpSetProductInfoDel(qbool isSave);

    /**
     * @}
     */

#ifdef __cplusplus
}
#endif

#endif /* __QTH_DMPSET_H__ */