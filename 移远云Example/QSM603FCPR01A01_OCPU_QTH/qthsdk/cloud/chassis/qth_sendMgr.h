#ifndef __QTH_SENDMGR_H__
#define __QTH_SENDMGR_H__
#include "qhal_types.h"

/**
 * @brief Link type enumeration
 *
 * This enumeration defines the different types of data links supported by the QTH system.
 */
typedef enum
{
    QTH_LINK_TYPE_WAN = (1 << 0),     /**< WAN link type */
    QTH_LINK_TYPE_LAN_TCP = (1 << 1), /**< LAN TCP link type */
    QTH_LINK_TYPE_LAN_UDP = (1 << 2), /**< LAN UDP link type */
    QTH_LINK_TYPE_BLE = (1 << 3),     /**< BLE link type */
    QTH_LINK_TYPE_UART = (1 << 4),    /**< UART link type */
    QTH_LINK_TYPE_SUBDEV = (1 << 5),  /**< Sub-device link type */
    QTH_LINK_TYPE_MAX = (1 << 6),     /**< Maximum link type value (not used as a link type) */
} Qth_linkType_e;

/**
 * @brief Message send mode enumeration
 *
 * This enumeration defines the different message delivery guarantees supported by the QTH system.
 */
typedef enum
{
    QTH_SEND_AT_MOST_ONCE = 0,  /**< The message is sent only once, without acknowledgement or retransmission. It may be lost or duplicated */
    QTH_SEND_AT_LEAST_ONCE = 1, /**< The message is sent at least once until an acknowledgement is received. It may be duplicated. */
    QTH_SEND_EXACTLY_ONCE = 2,  /**< The message is sent only once and ensured to be received only once by the receiver. It will not be lost or duplicated. */
} Qth_sendMode_e;

/**
 * @brief Data send result notification callback
 *
 * This callback function is used to notify the sender of the result of a data transmission.
 *
 * @param[in] pkgId Package ID
 * @param[in] result TRUE on success, FALSE on error
 *
eturn None
    */
typedef void (*Qth_sendCb_f)(quint16_t pkgId, qbool result);

/**
 * @brief add wait ack function
 *
 * @param[in] link Link type, see Qth_linkType_e.
 * @param[in] pkgId wait ack pkgId.
 * @param[in] timeout wait ack timeout, unit: ms.
 * @param[in] func Function pointer.
 * @return OPRT_OK on success. Others on error, please refer to qth_errorCode.h
 */
oprt_ret Qth_sendMgrWaitAck(Qth_linkType_e link, quint16_t pkgId, quint32_t timeout, Qth_sendCb_f func);

/**
 * @brief del wait ack
 *
 * @param[in] link Link type, see Qth_linkType_e.
 * @param[in] pkgId wait ack pkgId.
 * @param[in] result wait ack result.
 * @return OPRT_OK on success. Others on error, please refer to qth_errorCode.h
 */
oprt_ret Qth_sendMgrAck(Qth_linkType_e link, quint16_t pkgId, qbool result);

#endif /* __QTH_SENDMGR_H__ */
