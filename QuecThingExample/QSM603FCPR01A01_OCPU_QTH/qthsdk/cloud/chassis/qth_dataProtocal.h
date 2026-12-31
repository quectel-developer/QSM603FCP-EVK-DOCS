/**
 * @file qth_dataProtocal.h
 * @brief Data Protocol Header File
 *
 * This file contains declarations and definitions for the data protocol component
 * of the QTH SDK, which provides interfaces for parsing, constructing, and
 * processing binary packet protocols used in cloud communication.
 *
 * @version 0.0.1
 * @date 2025.09.10
 * @copyright Copyright (c) 2024 Quectel Wireless Solutions Co., Ltd. All rights reserved.
 */

#ifndef __QTH_DATAPROTOCAL_H__
#define __QTH_DATAPROTOCAL_H__
#include "qhal_types.h"
#include "quos_socket.h"

/** @brief Data protocol version string. */
#define QTH_DATA_PROTOCOL_VER "1.1.0"

/**
 * @brief Data packet structure.
 *
 * This structure represents a parsed protocol data packet including header,
 * checksum, package ID, command, and payload information.
 */
typedef struct
{
    quint16_t head;       /*!< Packet header magic word. */
    quint8_t sum;         /*!< Checksum byte for data integrity verification. */
    quint16_t pkgId;      /*!< Package ID used to match requests and responses. */
    quint16_t cmd;        /*!< Command ID indicating the packet type or operation. */
    quint16_t payloadLen; /*!< Length of the payload data in bytes. */
    quint8_t *payload;    /*!< Pointer to the payload data buffer. */
} Qth_pkg_t;

/**
 * @brief Extract a packet from a data stream.
 *
 * Parses the incoming data stream and attempts to extract a complete packet.
 * Updates the offset to indicate the position of the next byte to process.
 *
 * @param[in]     buf         Pointer to the received data stream buffer.
 * @param[in]     bufLen      Length of the received data stream in bytes.
 * @param[in,out] offset      Pointer to the offset of the next byte to process in the stream.
 * @param[in,out] unformTemp  Pointer to the temporary structure for storing incomplete packet data.
 * @return QTRUE if a complete packet was successfully extracted, QFALSE otherwise.
 */
qbool Qth_cmdUnformPkg(const quint8_t *buf, quint32_t bufLen, quint32_t *offset, Quos_socketTempData_t *unformTemp);

/**
 * @brief Convert a data stream to packet format.
 *
 * Parses the raw data stream and fills in the provided packet structure
 * with the extracted header, command, payload, and other fields.
 *
 * @param[in]  buf  Pointer to the raw data stream buffer.
 * @param[in]  len  Length of the data stream in bytes.
 * @param[out] pkg  Pointer to the packet structure to be filled.
 * @return OPRT_OK on success. Others on error, please refer to qth_errorCode.h.
 */
oprt_ret Qth_cmdFormatPkg(quint8_t *buf, quint32_t len, Qth_pkg_t *pkg);

/**
 * @brief Handle escape characters and verify packet integrity.
 *
 * Processes escape sequences within the data stream and verifies the
 * packet checksum. The buffer is modified in place.
 *
 * @param[in,out] buf Pointer to the data stream buffer to process.
 * @param[in]     len Length of the data stream in bytes.
 * @return Length of the processed data packet on success.
 *         Others on error, please refer to qth_errorCode.h.
 */
oprt_ret Qth_cmdProcessPkg(quint8_t *buf, quint32_t len);

/**
 * @brief Generate a data stream according to the protocol.
 *
 * Constructs a complete protocol packet from the given parameters and
 * allocates a buffer for the serialized data stream.
 *
 * @param[out] buf        Pointer to receive the allocated output buffer pointer.
 * @param[out] buf_len    Pointer to receive the length of the generated data stream.
 * @param[in]  pkgId      Package ID for the packet.
 * @param[in]  cmd        Command ID for the packet.
 * @param[in]  payload    Pointer to the payload data buffer.
 * @param[in]  payloadLen Length of the payload data in bytes.
 * @return OPRT_OK on success. Others on error, please refer to qth_errorCode.h.
 */
oprt_ret Qth_cmdGenPkg(quint8_t **buf, quint32_t *buf_len, quint16_t pkgId, quint16_t cmd, quint8_t *payload, quint16_t payloadLen);

/**
 * @brief Update pkgId
 *
 * @param pkgId the pointer of pkgId to be updated
 * @return the updated pkgId
 */
quint16_t Qth_cmdUpdatePkgId(quint16_t *pkgId);

#endif /* __QTH_DATAPROTOCAL_H__ */
