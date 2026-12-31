/**
 * @file qth_dmpUserSync.h
 * @author Quectel
 * @version 0.0.1
 * @date 2026.11.27
 * @brief DMP user subscription / binding count notification module interface definitions
 * @copyright Copyright (c) 2026 Quectel Wireless Solutions Co., Ltd. All rights reserved.
 */

#ifndef __QTH_DMPUSERSYNC_H__
#define __QTH_DMPUSERSYNC_H__

#include "qhal_types.h"

#ifdef __cplusplus
extern "C"
{
#endif

#define QTH_USER_SYNC_QUERY_INTERVAL_MS (60 * 1000) /*!< 60s polling interval */

    /**
     * @brief Initialize the user subscription / binding count notification module
     * @return OPRT_OK on success, others on error
     * @note Called once by Qth_coreInit(); repeated calls are ignored
     */
    oprt_ret Qth_dmpUserSyncInit(void);

    /**
     * @brief Get current cached user subscribe count
     * @return 0 = no user viewing the panel, 1 = user viewing the panel, -1 = unknown
     * @note Reads the component cache only; never sends 0x00BA
     */
    qint32_t Qth_dmpUserSyncGetSubscribeCount(void);

    /**
     * @brief Get current cached user bind count
     * @return 0..2147483647 = bound user count, -1 = unknown
     * @note Reads the component cache only; never sends 0x00BA
     */
    qint32_t Qth_dmpUserSyncGetBindCount(void);

#ifdef __cplusplus
}
#endif

#endif /* __QTH_DMPUSERSYNC_H__ */
