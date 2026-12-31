/**
 * @file qth_prdtest.h
 * @version 0.0.1
 * @date 2024.11.15
 * @brief The implements of product test function
 * @copyright Copyright 2022-2023 Quectel Inc. All Rights Reserved.
 */

#ifndef __QTH_PRDTEST_H__
#define __QTH_PRDTEST_H__

#include "qhal_types.h"

#ifdef __cplusplus
extern "C"
{
#endif

    /** @defgroup QTH_PRDTEST_API Product Test API Functions
     *  @{ */

    /**
     * @brief Initialize the product test module
     *
     * This function initializes the product test module, preparing it for operation.
     * It must be called before any tests to ensure all test functions work properly.
     *
     * @return Operation result
     * @retval OPRT_OK Initialization successful
     * @retval Other values Initialization failed, returns corresponding error code
     */
    oprt_ret Qth_prdtestInit(void);

    /** @} */

#endif

#ifdef __cplusplus
}
#endif
