/**
 * @file qth_cmdHandout.h
 * @brief Command Handout Header File
 *
 * This file contains declarations for the Command Handout component of the QTH SDK,
 * which provides interfaces for registering and retrieving command distribution
 * function pointers per link type and command ID.
 *
 * @version 0.0.1
 * @date 2024.01.01
 * @copyright Copyright (c) 2024 Quectel Wireless Solutions Co., Ltd. All rights reserved.
 */
#ifndef __QTH_CMDHANDOUT_H__
#define __QTH_CMDHANDOUT_H__

#include "qth_sendMgr.h"
#include "qhal_types.h"

/**
 * @brief Data distribution callback function type.
 *
 * This callback is invoked when a command packet is dispatched to the registered handler.
 *
 * @param[in] chlAttr    Pointer to the link channel attribute structure.
 * @param[in] devAttr    Pointer to the link device attribute structure.
 * @param[in] pkgId      Package ID of the received command.
 * @param[in] payload    Pointer to the command payload data buffer.
 * @param[in] payloadLen Length of the payload data in bytes.
 */
typedef void (*Qth_cmdHandoutFunc_f)(void *chlFd, quint16_t pkgId, quint8_t *payload, quint16_t payloadLen);

/**
 * @brief Register a data distribution function for a command.
 *
 * Associates a handler function with the specified link type and command ID.
 * When a matching command packet is received, the registered function will be called.
 *
 * @param[in] link Link type, see Qth_linkType_e.
 * @param[in] cmd  Command ID to associate with the handler.
 * @param[in] func Handler function pointer to register.
 * @return OPRT_OK on success. Others on error, please refer to qth_errorCode.h.
 */
oprt_ret Qth_cmdHandoutAddFunc(Qth_linkType_e link, quint16_t cmd, Qth_cmdHandoutFunc_f func);

/**
 * @brief Retrieve the registered data distribution function for a command.
 *
 * Looks up and returns the handler function pointer associated with the given
 * link type and command ID.
 *
 * @param[in] link Link type, see Qth_linkType_e.
 * @param[in] cmd  Command ID to look up.
 * @return Registered handler function pointer on success, NULL if not found.
 */
Qth_cmdHandoutFunc_f Qth_cmdHandoutGetFunc(Qth_linkType_e link, quint16_t cmd);

#endif /* __QTH_CMDHANDOUT_H__ */
