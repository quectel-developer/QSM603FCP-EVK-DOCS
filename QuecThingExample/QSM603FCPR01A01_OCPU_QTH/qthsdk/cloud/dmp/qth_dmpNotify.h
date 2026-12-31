/**
 * @file qth_dmpNotify.h
 * @version 0.0.1
 * @date 2023.03.21
 * @brief The implements of exception notification functions
 * @copyright Copyright 2022-2023 Quectel Inc. All Rights Reserved.
 */

#ifndef __QTH_DMPNOTIFY_H__
#define __QTH_DMPNOTIFY_H__

#include "qhal_types.h"

#ifdef __cplusplus
extern "C"
{
#endif

typedef enum
{
    QTH_SERVER_ERR_PROTOCOL = 1,      /* Protocol header and version number error */
    QTH_SERVER_ERR_LEN = 2,           /* Data field length check failed */
    QTH_SERVER_ERR_CRC = 3,           /* Checksum check failed */
    QTH_SERVER_ERR_CMD = 4,           /* Invalid command */
    QTH_SERVER_ERR_UNFORMAT_FAIL = 5, /* Unable to parse data field */
} Qth_dmpnNotifyExcept_e;

/**
 * @brief Send exception notification to server
 * @param errcode The exception code
 * @param pkgId The package ID
 * @return oprt_ret OPRT_OK on success, otherwise error code
 */
oprt_ret Qth_dmpNotifyException(Qth_dmpnNotifyExcept_e errcode, quint16_t pkgId);

/**
 * @brief Initialize exception notification module
 * @return oprt_ret OPRT_OK on success, otherwise error code
 */
oprt_ret Qth_dmpNotifyInit(void);

#ifdef __cplusplus
}
#endif

#endif /* __QTH_DMPNOTIFY_H__ */