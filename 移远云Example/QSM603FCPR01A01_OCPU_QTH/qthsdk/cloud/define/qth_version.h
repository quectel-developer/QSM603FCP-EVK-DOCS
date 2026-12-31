/**
 * @file qth_version.h
 * @version 0.0.1
 * @date 2026.03.06
 * @brief The implements of version function
 * @copyright Copyright 2022-2023 Quectel Inc. All Rights Reserved.
 */

#ifndef __QTH_VERSION_H__
#define __QTH_VERSION_H__

#include "qhal_types.h"

#ifdef __cplusplus
extern "C"
{
#endif

/** @brief SDK version information */
#define QTH_DEV_INFO_SDK_VER "2.35.0"
/** @brief Data protocol version information */
#if (CONFIG_CLOUD_ENABLE_DMPOTA == 2)
#define QTH_DEV_INFO_DATA_PROTOCOL_VER "1.21.1"
#else
#define QTH_DEV_INFO_DATA_PROTOCOL_VER "1.20.3"
#endif
/** @brief Command protocol version information */
#define QTH_DEV_INFO_CMD_PROTOCOL_VER "3.2.0"
/** @brief Near Field protocol version information */
#define QTH_DEV_INFO_NEAR_FIELD_PROTOCOL_VER "1.8.0"

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* __QTH_VERSION_H__ */
