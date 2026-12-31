/**
 * @file qth_lanMgr.h
 * @brief LAN Manager Header File
 *
 * This file contains declarations and definitions related to the LAN Manager
 * component of the QTH SDK, which handles local area network management functions.
 *
 * @version 0.0.1
 * @date 2025.11.11
 */
#ifndef __QTH_LAN_H__
#define __QTH_LAN_H__

#include "qhal_types.h"

#ifdef __cplusplus
extern "C"
{
#endif

    /**
     * @brief Initialize the LAN Manager module
     *
     * This function initializes the LAN Manager module, setting up necessary
     * resources and configurations for local area network management.
     *
     * @return oprt_ret Operation result code
     *         - OPRT_OK: Initialization successful
     *         - Other error codes: Initialization failed with specific error
     */
    oprt_ret Qth_lanMgrInit(void);

#ifdef __cplusplus
}
#endif

#endif /* __QTH_LAN_H__ */
