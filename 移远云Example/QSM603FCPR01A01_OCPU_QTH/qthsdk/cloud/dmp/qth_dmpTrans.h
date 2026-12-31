/**
 * @file qth_dmpTrans.h
 * @version 0.0.1
 * @date 2023.03.07
 * @brief The implements of DMP (Device Management Platform) data transparent transmission.
 * @copyright Copyright 2022-2023 Quectel Inc. All Rights Reserved.
 */

#ifndef __QTH_DMPTRANS_H__
#define __QTH_DMPTRANS_H__

#include "qhal_types.h"

#ifdef __cplusplus
extern "C"
{
#endif

    /**
     * @brief Initialize DMP transparent transmission module
     *
     * @return OPRT_OK on success. Others on error, please refer to qth_errorCode.h
     */
    oprt_ret Qth_dmpTransInit(void);

#ifdef __cplusplus
}
#endif

#endif /* __QTH_DMPTRANS_H__ */