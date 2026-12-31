#ifndef __QTH_TIMEALIGNED_H__
#define __QTH_TIMEALIGNED_H__

#include "qth_nearMgr.h"

/**
 * @brief: recv time aligned rsp
 * @param [in] chlFd: channel fd
 * @param [in] pkgId: pkgId
 * @param [in] payload: data
 * @param [in] payloadLen: data len
 * @return: none
 * @note: none
 */
void Qth_cmdRecvTimeAlignedRsp(void *chlFd, quint16_t pkgId, quint8_t *payload, quint16_t payloadLen);

/**
 * @brief: recv time aligned notify
 * @param [in] chlFd: channel fd
 * @param [in] pkgId: pkgId
 * @param [in] payload: data
 * @param [in] payloadLen: data len
 * @return: none
 * @note: none
 */
void Qth_cmdRecvTimeAlignedNotify(void *chlFd, quint16_t pkgId, quint8_t *payload, quint16_t payloadLen);

/**
 * @brief: send time aligned request
 * @param [in] chlFd: ble client channel fd
 * @return: OPRT_OK on success. Others on error, please refer to qth_errorCode.h
 * @note: none
 */
oprt_ret Qth_timeAlignedReq(void);

#endif /* __QTH_TIMEALIGNED_H__ */
