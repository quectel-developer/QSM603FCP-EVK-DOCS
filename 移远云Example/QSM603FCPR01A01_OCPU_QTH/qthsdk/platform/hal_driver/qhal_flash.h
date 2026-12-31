/**
 * @file qhal_flash.h
 * @version 0.0.1
 * @date 2023.03.08
 * @brief Flash HAL driver interface.
 * @details Flash APIs are primarily used for:
 * - Persistent configuration storage.
 * - OTA image storage.
 * - Partition information lookup.
 *
 * @par Adaptation Notes
 * Before porting, make sure the following items are confirmed:
 * - Erase granularity.
 * - Write granularity.
 * - Partition addresses and sizes.
 *
 *
 * @copyright Copyright 2022-2023 Quectel Inc. All Rights Reserved.
 */

#ifndef __QHAL_FLASH_H__
#define __QHAL_FLASH_H__

#include "qhal_types.h"

#ifdef __cplusplus
extern "C"
{
#endif

    /**
     * @brief Flash partition type.
     */
    typedef enum
    {
        QHAL_FLASH_PARTITION_TYPE_BOOTLOADER = 0,    /**< Bootloader partition */
        QHAL_FLASH_PARTITION_TYPE_APP,               /**< Application partition */
        QHAL_FLASH_PARTITION_TYPE_FOTA,              /**< FOTA partition */
        QHAL_FLASH_PARTITION_TYPE_SOTA,              /**< SOTA partition */
        QHAL_FLASH_PARTITION_TYPE_QTHSDK_CONFIG,     /**< QTHSDK configuration partition */
        QHAL_FLASH_PARTITION_TYPE_QTHSDK_CONFIG_BAK, /**< QTHSDK configuration backup partition */
        QHAL_FLASH_PARTITION_TYPE_TIME_STAMP,        /**< Time stamp partition */
        QHAL_FLASH_PARTITION_TYPE_TIME_STAMP_BAK,    /**< Time stamp backup partition */
        QHAL_FLASH_PARTITION_TYPE_APP_INFO,          /**< Application information partition */
        QHAL_FLASH_PARTITION_TYPE_APP_INFO_BAK,      /**< Application information backup partition */
        QHAL_FLASH_PARTITION_TYPE_FREE,              /**< Free or unused partition */
        QHAL_FLASH_PARTITION_TYPE_MAX                /**< Invalid upper bound */
    } Qhal_flash_paritionType_e;

    /**
     * @brief Flash partition information.
     */
    typedef struct
    {
        quint32_t block_size;    /**< Size of each erase block in bytes */
        quint32_t start_addr;    /**< Start address of the partition */
        quint32_t size;          /**< Total partition size in bytes */
        quint32_t facePartition; /**< Platform-specific physical partition identifier */
    } Qhal_flash_partitionInfo_t;

    /**
     * @brief Read data from flash.
     * @param[in] addr Flash address.
     * @param[out] dst Destination buffer.
     * @param[in] size Number of bytes to read.
     * @return OPRT_OK on success, otherwise an error code.
     * @note LTE_AT(optional)
     * @note LTE_Open(optional)
     * @note WIFI_HEX(required)
     * @note WIFI_Open(required)
     * @note BLE_HEX(required)
     * @note BLE_Open(required)
     * 
     * @par Platform Adaptation Example
     * @code{.c}
     * oprt_ret Qhal_flash_read(quint32_t addr, quint8_t *dst, quint32_t size)
     * {
     *     chip_flash_read(addr, dst, size);
     *     return OPRT_OK;
     * }
     * @endcode
     */
    oprt_ret Qhal_flash_read(quint32_t addr, quint8_t *dst, quint32_t size);

    /**
     * @brief Write data to flash.
     * @param[in] addr Flash address.
     * @param[in] src Source buffer.
     * @param[in] size Number of bytes to write.
     * @return OPRT_OK on success, otherwise an error code.
     * @note Most platforms require the target region to be erased before writing.
     * @note Write granularity and alignment requirements are platform-dependent.
     * @note LTE_AT(optional)
     * @note LTE_Open(optional)
     * @note WIFI_HEX(required)
     * @note WIFI_Open(required)
     * @note BLE_HEX(required)
     * @note BLE_Open(required)
     * 
     * @par Platform Adaptation Example
     * @code{.c}
     * oprt_ret Qhal_flash_write(quint32_t addr, quint8_t *src, quint32_t size)
     * {
     *     if (src == NULL)
     *     {
     *         return OPRT_INVALID_PARM;
     *     }
     *
     *     chip_flash_write(addr, src, size);
     *     return OPRT_OK;
     * }
     * @endcode
     */
    oprt_ret Qhal_flash_write(quint32_t addr, quint8_t *src, quint32_t size);

    /**
     * @brief Erase a flash region.
     * @param[in] addr Start flash address.
     * @param[in] size Number of bytes to erase.
     * @return OPRT_OK on success, otherwise an error code.
     * @note The actual erase granularity depends on the platform flash sector or page layout.
     * @note LTE_AT(optional)
     * @note LTE_Open(optional)
     * @note WIFI_HEX(required)
     * @note WIFI_Open(required)
     * @note BLE_HEX(required)
     * @note BLE_Open(required)
     * 
     * @par Platform Adaptation Example
     * @code{.c}
     * oprt_ret Qhal_flash_erase(quint32_t addr, quint32_t size)
     * {
     *     chip_flash_erase(addr, size);
     *     return OPRT_OK;
     * }
     * @endcode
     */
    oprt_ret Qhal_flash_erase(quint32_t addr, quint32_t size);

    /**
     * @brief Query flash partition information.
     * @param[in] type Partition type.
     * @param[out] info Output partition information.
     * @return OPRT_OK on success, otherwise an error code.
     * @note Supported partition types depend on the platform adaptation.
     * @note LTE_AT(optional)
     * @note LTE_Open(optional)
     * @note WIFI_HEX(required)
     * @note WIFI_Open(required)
     * @note BLE_HEX(required)
     * @note BLE_Open(required)
     *
     * @par Requirements
     * - The partition information must match the actual layout of the target
     *   platform.
     * - The returned start address, size, and block size must directly support
     *   upper-layer use cases such as OTA and configuration storage.
     *
     * @par Platform Adaptation Example
     * @code{.c}
     * oprt_ret Qhal_flash_getPartitionInfo(Qhal_flash_paritionType_e type,
     *                                      Qhal_flash_partitionInfo_t *info)
     * {
     *     if (info == NULL)
     *     {
     *         return OPRT_INVALID_PARM;
     *     }
     *
     *     switch (type)
     *     {
     *     case QHAL_FLASH_PARTITION_TYPE_FOTA:
     *         info->block_size = 4096;
     *         info->start_addr = 0x100000;
     *         info->size = 0x40000;
     *         return OPRT_OK;
     *
     *     case QHAL_FLASH_PARTITION_TYPE_QTHSDK_CONFIG:
     *         info->block_size = 4096;
     *         info->start_addr = 0x140000;
     *         info->size = 0x1000;
     *         return OPRT_OK;
     *
     *     case QHAL_FLASH_PARTITION_TYPE_QTHSDK_CONFIG_BAK:
     *         info->block_size = 4096;
     *         info->start_addr = 0x141000;
     *         info->size = 0x1000;
     *         return OPRT_OK;
     *
     *     default:
     *         return OPRT_NOT_SUPPORTED;
     *     }
     * }
     * @endcode
     */
    oprt_ret Qhal_flash_getPartitionInfo(Qhal_flash_paritionType_e type, Qhal_flash_partitionInfo_t *info);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* __QHAL_FLASH_H__ */
