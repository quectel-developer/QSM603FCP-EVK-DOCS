/**
 * @file qth_bus.h
 * @version 0.0.1
 * @date [Date]
 * @brief business module interface definitions.
 * @copyright Copyright 2022-2023 Quectel Inc. All Rights Reserved.
 */

#ifndef __QTH_BUS_H__
#define __QTH_BUS_H__

#include "qhal_types.h" /**< Basic type definitions */
#include "qth_sendMgr.h"

#ifdef __cplusplus
extern "C"
{
#endif

#if (1 == CONFIG_CLOUD_ENABLE_TSL)
    /**
     * @brief Send TSL data.
     * @param [in] mode: Data sending mode.
     * @param [in] ttlvHead: Pointer to TTLV data structure containing TSL information.
     * @param [out] pkgId: Pointer to store the package ID assigned to this transmission.
     * @param [in] sendCb: Callback function to be invoked when the transmission is completed.
     * @return OPRT_OK on success. Others on error, please refer to qth_errorCode.h.
     */
    oprt_ret Qth_cmdSendTsl(Qth_sendMode_e mode, void *ttlvHead, quint16_t *pkgId, Qth_sendCb_f sendCb);
#if (2 == CONFIG_CLOUD_ENABLE_DMPTYPE)
    /**
     * @brief Send TSL event data.
     * @param [in] mode: Data sending mode.
     * @param [in] ttlvHead: Pointer to TTLV data structure containing TSL event information.
     * @param [out] pkgId: Pointer to store the package ID assigned to this transmission.
     * @param [in] sendCb: Callback function to be invoked when the transmission is completed.
     * @return OPRT_OK on success. Others on error, please refer to qth_errorCode.h.
     */
    oprt_ret Qth_cmdSendTslEvent(Qth_sendMode_e mode, void *ttlvHead, quint16_t *pkgId, Qth_sendCb_f sendCb);
#endif /* CONFIG_CLOUD_ENABLE_DMPTYPE */
#endif /* CONFIG_CLOUD_ENABLE_TSL */

#if (1 == CONFIG_CLOUD_ENABLE_TRANS)
    /**
     * @brief Send command data.
     * @param [in] mode: Data sending mode.
     * @param [in] value: Pointer to the command data to be sent.
     * @param [in] valLen: Length of the command data in bytes.
     * @param [out] pkgId: Pointer to store the package ID assigned to this transmission.
     * @param [in] sendCb: Callback function to be invoked when the transmission is completed.
     * @return OPRT_OK on success. Others on error, please refer to qth_errorCode.h.
     */
    oprt_ret Qth_cmdSendTrans(Qth_sendMode_e mode, quint8_t *value, quint32_t valLen, quint16_t *pkgId, Qth_sendCb_f sendCb);
#endif /* CONFIG_CLOUD_ENABLE_TRANS */
    /**
     * @}
     */

#ifdef __cplusplus
}
#endif

#endif /* __QTH_BUS_H__ */