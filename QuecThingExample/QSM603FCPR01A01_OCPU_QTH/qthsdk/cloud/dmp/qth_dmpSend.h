/**
 * @file qth_dmpSend.h
 * @version 0.0.1
 * @date 2023.03.07
 * @brief The implements of DMP (Device Management Platform) data send.
 * @copyright Copyright 2022-2023 Quectel Inc. All Rights Reserved.
 */

#ifndef __QTH_DMPSEND_H__
#define __QTH_DMPSEND_H__

#include "qhal_types.h"
#include "qth_sendMgr.h"

#ifdef __cplusplus
extern "C"
{
#endif

    /**
     * @brief Send data to DMP in the format of raw
     *
     * @param mode message send mode, see Qth_sendMode_e.
     * @param topic mqtt topic.
     * @param payload data to be sent.
     * @param payloadLen data length.
     * @param sendCb data send result notification callback, see Qth_sendCb_f.
     * @return OPRT_OK on success. Others on error, please refer to qth_errorCode.h
     */
    oprt_ret Qth_dmpSendRaw(Qth_sendMode_e mode, char *topic, quint8_t *payload, quint16_t payloadLen, Qth_sendCb_f sendCb);

    /**
     * @brief Send data to DMP in binary data packet format
     *
     * @param mode message send mode, see Qth_sendMode_e.
     * @param cmd command.
     * @param pkgId package id.
     * @param payload data to be sent.
     * @param payloadLen data length.
     * @param sendCb data send result notification callback, see Qth_sendCb_f.
     * @return OPRT_OK on success. Others on error, please refer to qth_errorCode.h
     */
    oprt_ret Qth_dmpSendHex(Qth_sendMode_e mode, quint16_t cmd, quint16_t pkgId, quint8_t *payload, quint16_t payloadLen, Qth_sendCb_f sendCb);

    /**
     * @brief Send data to DMP in the format of ttlv
     *
     * @param mode message send mode, see Qth_sendMode_e.
     * @param cmd command.
     * @param pkgId package id.
     * @param ttlvHead the head pointer of ttlv data structure.
     * @param sendCb data send result notification callback, see Qth_sendCb_f.
     * @return OPRT_OK on success. Others on error, please refer to qth_errorCode.h
     */
    oprt_ret Qth_dmpSendTtlv(Qth_sendMode_e mode, quint16_t cmd, quint16_t pkgId, void *ttlvHead, Qth_sendCb_f sendCb);

    /**
     * @brief Send Hex payload data to DMP with specified topic
     *
     * @param mode Message send mode, see Qth_sendMode_e.
     * @param topic MQTT topic for message routing.
     * @param cmd Command identifier.
     * @param pkgId Package ID for tracking and response matching.
     * @param payload Hex payload data to be sent.
     * @param payloadLen data length.
     * @param sendCb Data send result notification callback, see Qth_sendCb_f.
     * @return OPRT_OK on success. Others on error, please refer to qth_errorCode.h
     * @note This interface is currently used for rrpc transmission.
     */
    oprt_ret Qth_dmpSendHexWithTopic(Qth_sendMode_e mode, char *topic, quint16_t cmd, quint16_t pkgId, quint8_t *payload, quint16_t payloadLen, Qth_sendCb_f sendCb);

    /**
     * @brief Send TTLV format data to DMP with specified topic
     *
     * @param mode Message send mode, see Qth_sendMode_e.
     * @param topic MQTT topic for message routing.
     * @param cmd Command identifier.
     * @param pkgId Package ID for tracking and response matching.
     * @param ttlvHead The head pointer of TTLV data structure.
     * @param sendCb Data send result notification callback, see Qth_sendCb_f.
     * @return OPRT_OK on success. Others on error, please refer to qth_errorCode.h
     * @note This interface is currently used for rrpc transmission.
     */
    oprt_ret Qth_dmpSendTtlvWithTopic(Qth_sendMode_e mode, char *topic, quint16_t cmd, quint16_t pkgId, void *ttlvHead, Qth_sendCb_f sendCb);

#ifdef __cplusplus
}
#endif

#endif /* __QTH_DMPSEND_H__ */