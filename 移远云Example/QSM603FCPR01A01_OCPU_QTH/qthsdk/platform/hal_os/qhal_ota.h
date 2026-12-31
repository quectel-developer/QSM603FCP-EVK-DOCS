/**
 * @file qhal_ota.h
 * @brief OTA download, storage, and apply HAL abstraction.
 * @version 0.0.1
 * @date 2023.03.02
 * @details `qhal_ota.c` is often easier to get wrong than BLE adaptation,
 * because it involves partition layout, erase/write constraints, image
 * validation, and boot switching. The comments and examples below are
 * organized around a "raw chunk write OTA" model:
 * - The QTH SDK or cloud layer passes OTA data chunks down to the platform.
 * - `Qhal_ota_start()` prepares the partition and OTA context.
 * - `Qhal_ota_process()` writes each chunk according to `offset`.
 * - `Qhal_ota_end()` verifies, marks, and switches or applies the image.
 *
 * @par Items to Confirm Before Adaptation
 * - Which partition receives the OTA image, and whether it matches
 *   `Qhal_flash_getPartitionInfo(QHAL_FLASH_PARTITION_TYPE_FOTA)`.
 * - The erase granularity, write granularity, and alignment constraints of the
 *   target flash.
 * - How image integrity is verified after download, such as MD5, CRC,
 *   signature verification, or a platform-native validation flow.
 * - How a validated image is marked as usable, and how the boot partition is
 *   switched or an upgrade is triggered.
 *
 * @par Unified Strategy When OTA Is Unsupported
 * - `Qhal_ota_getMaxSize()` returns `0`.
 * - `Qhal_ota_start()` returns `OPRT_NOT_SUPPORTED`.
 * - `Qhal_ota_process()` returns `OPRT_NOT_SUPPORTED`.
 * - `Qhal_ota_end()` returns `OPRT_NOT_SUPPORTED`.
 * - `Qhal_ota_getData()` returns `OPRT_NOT_SUPPORTED`.
 *
 * @par Common Failure Points
 * - Treating `offset` as an absolute flash address instead of an offset from
 *   the image start, which causes data to be written into the wrong partition.
 * - Verifying only that individual chunk writes succeeded, without doing a full
 *   image integrity check in `Qhal_ota_end()`.
 * - Handling erase granularity or write granularity incorrectly, causing
 *   failures when crossing a sector or page boundary.
 * - Returning a `Qhal_ota_getMaxSize()` value that does not match the actual
 *   OTA partition size.
 * - Finishing the image write but forgetting to store the upgrade mark or to
 *   switch the boot target.
 * - Leaving the semantics of `start/process/end/getData` inconsistent, which
 *   leads to an unstable OTA state machine.
 *
 * @note All APIs in this file are optional for platform adaptation.
 * @copyright Copyright 2022-2023 Quectel Inc. All Rights Reserved.
 */

#ifndef __QHAL_OTA_H__
#define __QHAL_OTA_H__

#include "qhal_types.h"

#ifdef __cplusplus
extern "C"
{
#endif

    /**
     * @brief OTA file metadata.
     */
    typedef struct
    {
        char *url;      /**< Firmware download URL */
        char *md5;      /**< Firmware MD5 checksum */
        quint32_t size; /**< Firmware size in bytes */
    } Qhal_ota_file_info_t;

    /**
     * @brief OTA target type.
     */
    typedef enum
    {
        QHAL_OTA_TYPE_MODULE = 0, /**< Module OTA upgrade */
        QHAL_OTA_TYPE_MCU = 1     /**< MCU OTA upgrade */
    } Qhal_otaType_e;

    /**
     * @brief Get the maximum OTA payload size supported by the platform.
     * @param[in] type OTA target type.
     * @return Maximum supported OTA image size in bytes.
     * @note Return `0` when type is unsupported.
     * @note LTE_AT(optional)
     * @note LTE_Open(optional)
     * @note WIFI_HEX(optional)
     * @note WIFI_Open(optional)
     * @note BLE_HEX(optional)
     * @note BLE_Open(optional)
     *
     * @par Requirements
     * - Return the maximum image size accepted by the current platform for the
     *   specified OTA type.
     * - The returned value must match the actual writable size of the OTA
     *   partition.
     * - Return `0` for unsupported OTA types.
     *
     * @par Notes
     * - This value usually maps directly to the FOTA partition size.
     * - The result must stay consistent with the size check performed in
     *   `Qhal_ota_start()`.
     *
     * @par Platform Adaptation Example
     * @code{.c}
     * quint32_t Qhal_ota_getMaxSize(Qhal_otaType_e type)
     * {
     *     Qhal_flash_partitionInfo_t info;
     *
     *     if (type > QHAL_OTA_TYPE_MCU)
     *     {
     *         return 0;
     *     }
     *
     *     if (OPRT_OK != Qhal_flash_getPartitionInfo(QHAL_FLASH_PARTITION_TYPE_FOTA, &info))
     *     {
     *         return 0;
     *     }
     *
     *     return info.size;
     * }
     * @endcode
     */
    quint32_t Qhal_ota_getMaxSize(Qhal_otaType_e type);

    /**
     * @brief Start an OTA transaction.
     * @param[in] type OTA target type.
     * @param[in] pdpcid Network context ID or PDP context ID. May be unused on some platforms.
     * @param[in] info OTA file info array.
     * @param[in] count Number of file entries in `info`.
     * @param[in] sourceVer Source version string.
     * @param[in] targetVer Target version string.
     * @return OPRT_OK on success, otherwise error code (see qhal_errorCode.h).
     * @note Some LTE platforms may start module-side download in this call, while raw-write platforms usually only prepare erase and context here.
     * @note LTE_AT(optional)
     * @note LTE_Open(optional)
     * @note WIFI_HEX(optional)
     * @note WIFI_Open(optional)
     * @note BLE_HEX(optional)
     * @note BLE_Open(optional)
     *
     * @par Requirements
     * - Validate OTA type, file information, version information, and other
     *   input parameters.
     * - Initialize the OTA context and record the target partition, target
     *   version, file size, and related state.
     * - Perform erase preparation in this API.
     *
     * @par Notes
     * - A common implementation erases the entire OTA partition here before
     *   chunk writes begin.
     * - If the platform must preserve a bootloader region or image header,
     *   explicitly protect those areas in this flow.
     *
     * @par Platform Adaptation Example
     * @code{.c}
     * oprt_ret Qhal_ota_start(Qhal_otaType_e type,
     *                         quint8_t pdpcid,
     *                         Qhal_ota_file_info_t info[],
     *                         quint8_t count,
     *                         char *sourceVer,
     *                         char *targetVer)
     * {
     *     Qhal_flash_partitionInfo_t part = {0};
     *
     *     UNUSED(pdpcid);
     *     UNUSED(sourceVer);
     *     UNUSED(targetVer);
     *
     *     if (type > QHAL_OTA_TYPE_MCU || info == NULL || count == 0 || info[0].size == 0)
     *     {
     *         return OPRT_INVALID_PARM;
     *     }
     *
     *     if (OPRT_OK != Qhal_flash_getPartitionInfo(QHAL_FLASH_PARTITION_TYPE_FOTA, &part))
     *     {
     *         return OPRT_COM_ERROR;
     *     }
     *
     *     if (info[0].size > part.size)
     *     {
     *         return OPRT_OTA_FILE_OVERSIZE;
     *     }
     *
     *     chip_ota_ctx_init(type, info[0].size, sourceVer, targetVer);
     *     chip_ota_prepare_partition(part.start_addr, part.size);
     *
     *     return OPRT_OK;
     * }
     * @endcode
     */
    oprt_ret Qhal_ota_start(Qhal_otaType_e type, quint8_t pdpcid, Qhal_ota_file_info_t info[], quint8_t count, char *sourceVer, char *targetVer);

    /**
     * @brief Write one OTA data chunk.
     * @param[in] type OTA target type.
     * @param[in] offset Byte offset from image start.
     * @param[in] data OTA data buffer.
     * @param[in] len Data length in bytes.
     * @return OPRT_OK on success, otherwise error code (see qhal_errorCode.h).
     * @note URL-download platforms may choose to return `OPRT_NOT_SUPPORTED` here.
     * @note LTE_AT(optional)
     * @note LTE_Open(optional)
     * @note WIFI_HEX(optional)
     * @note WIFI_Open(optional)
     * @note BLE_HEX(optional)
     * @note BLE_Open(optional)
     *
     * @par Requirements
     * - Write OTA data into the target storage according to `offset`.
     * - Perform boundary checks, alignment handling, and proper write-failure
     *   error reporting.
     *
     * @par Notes
     * - Interpret `offset` as the relative offset from the image start address,
     *   not as an absolute flash address.
     * - If the platform requires sector or page erasure before writing, keep
     *   the erase logic compatible with the write order.
     * - If the platform supports resume or read-back verification, it can be
     *   combined with `Qhal_ota_getData()` for incremental validation.
     *
     * @par Platform Adaptation Example
     * @code{.c}
     * oprt_ret Qhal_ota_process(Qhal_otaType_e type,
     *                           quint32_t offset,
     *                           quint8_t *data,
     *                           quint32_t len)
     * {
     *     Qhal_flash_partitionInfo_t part = {0};
     *
     *     if (type > QHAL_OTA_TYPE_MCU || data == NULL || len == 0)
     *     {
     *         return OPRT_INVALID_PARM;
     *     }
     *
     *     if (OPRT_OK != Qhal_flash_getPartitionInfo(QHAL_FLASH_PARTITION_TYPE_FOTA, &part))
     *     {
     *         return OPRT_COM_ERROR;
     *     }
     *
     *     if ((offset + len) > part.size)
     *     {
     *         return OPRT_OTA_FILE_OVERSIZE;
     *     }
     *
     *     return chip_ota_write(part.start_addr + offset, data, len) == CHIP_OK ? OPRT_OK : OPRT_COM_ERROR;
     * }
     * @endcode
     */
    oprt_ret Qhal_ota_process(Qhal_otaType_e type, quint32_t offset, quint8_t *data, quint32_t len);

    /**
     * @brief Finish the OTA transaction.
     * @param[in] reset TRUE to request immediate apply or reset when supported, FALSE to close the transaction without immediate reset.
     * @return OPRT_OK on success, otherwise error code (see qhal_errorCode.h).
     * @note Platform adaptation decides how to mark the image valid and whether or how to reboot.
     * @note LTE_AT(optional)
     * @note LTE_Open(optional)
     * @note WIFI_HEX(optional)
     * @note WIFI_Open(optional)
     * @note BLE_HEX(optional)
     * @note BLE_Open(optional)
     *
     * @par Requirements
     * - Finish the OTA transaction.
     * - Perform finalize, full-image validation, and upgrade-mark persistence.
     * - If `reset == TRUE`, immediately reboot or trigger the image switch when
     *   the platform supports it.
     *
     * @par Notes
     * - `reset == FALSE` does not mean OTA failure. It means "finish marking the
     *   image first, but do not reboot immediately".
     * - Some platforms switch the boot partition directly inside
     *   `Qhal_ota_end()`, while others only write an upgrade flag and switch on
     *   the next boot.
     *
     * @par Platform Adaptation Example
     * @code{.c}
     * oprt_ret Qhal_ota_end(qbool reset)
     * {
     *     if (chip_ota_finalize() != CHIP_OK)
     *     {
     *         return OPRT_COM_ERROR;
     *     }
     *
     *     if (chip_ota_verify_image() != CHIP_OK)
     *     {
     *         return OPRT_OTA_CHECK_FAILED;
     *     }
     *
     *     if (chip_ota_mark_pending() != CHIP_OK)
     *     {
     *         return OPRT_COM_ERROR;
     *     }
     *
     *     if (reset)
     *     {
     *         Qhal_system_reset();
     *     }
     *
     *     return OPRT_OK;
     * }
     * @endcode
     */
    oprt_ret Qhal_ota_end(qbool reset);

    /**
     * @brief Read back OTA image data.
     * @param[in] type OTA target type.
     * @param[in] offset Byte offset from image start.
     * @param[out] data Output data buffer.
     * @param[in] len Read length in bytes.
     * @return OPRT_OK on success, otherwise error code (see qhal_errorCode.h).
     * @note Usually used for verification, resume, or debug scenarios. URL-download platforms may return `OPRT_NOT_SUPPORTED`.
     * @note LTE_AT(optional)
     * @note LTE_Open(optional)
     * @note WIFI_HEX(optional)
     * @note WIFI_Open(optional)
     * @note BLE_HEX(optional)
     * @note BLE_Open(optional)
     *
     * @par Requirements
     * - Support reading back image data for verification, resume, or debug
     *   scenarios when the platform OTA model allows it.
     *
     * @par Notes
     * - On platforms that download OTA data by URL on the module side, this API
     *   may reasonably return `OPRT_NOT_SUPPORTED`.
     *
     * @par Platform Adaptation Example
     * @code{.c}
     * oprt_ret Qhal_ota_getData(Qhal_otaType_e type,
     *                           quint32_t offset,
     *                           quint8_t *data,
     *                           quint32_t len)
     * {
     *     Qhal_flash_partitionInfo_t part = {0};
     *
     *     if (type > QHAL_OTA_TYPE_MCU || data == NULL || len == 0)
     *     {
     *         return OPRT_INVALID_PARM;
     *     }
     *
     *     if (OPRT_OK != Qhal_flash_getPartitionInfo(QHAL_FLASH_PARTITION_TYPE_FOTA, &part))
     *     {
     *         return OPRT_COM_ERROR;
     *     }
     *
     *     if ((offset + len) > part.size)
     *     {
     *         return OPRT_INVALID_PARM;
     *     }
     *
     *     return Qhal_flash_read(part.start_addr + offset, data, len);
     * }
     * @endcode
     */
    oprt_ret Qhal_ota_getData(Qhal_otaType_e type, quint32_t offset, quint8_t *data, quint32_t len);

#ifdef __cplusplus
}
#endif

#endif /* __QHAL_OTA_H__ */
