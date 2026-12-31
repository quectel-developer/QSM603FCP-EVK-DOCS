/**
 * @file qth_nearCtrl.h
 * @brief Near Control Module Header File
 *
 * This file contains declarations and definitions related to the Near Control
 * component of the QTH SDK, which handles near field communication control functions.
 *
 * @version 0.0.1
 * @date 2025.11.11
 */
#ifndef __QTH_NEARCTRL_H__
#define __QTH_NEARCTRL_H__

#include "qhal_types.h"

/**
 * @brief Initialize the Near Control module
 *
 * This function initializes the Near Control module, setting up necessary
 * resources and configurations for near field communication control.
 *
 * @return oprt_ret Operation result code
 *         - OPRT_OK: Initialization successful
 *         - Other error codes: Initialization failed with specific error
 */
oprt_ret Qth_nearCtrlInit(void);

#endif /* __QTH_NEARCTRL_H__ */
