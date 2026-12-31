/**
 * @file qth_dmpDesired.h
 * @version 0.0.1
 * @date [Date]
 * @brief DMP desired module interface definitions.
 * @copyright Copyright 2022-2023 Quectel Inc. All Rights Reserved.
 */

#ifndef __QTH_DMP_DESIRED_H__
#define __QTH_DMP_DESIRED_H__

#include "qhal_types.h"
#include "qth_sendMgr.h"

#ifdef __cplusplus
extern "C"
{
#endif

    typedef enum
    {
        QTH_DESIRED_ALL = 1,    /**< Query all desired data */
        QTH_DESIRED_CHANGE = 2, /**< Query only changed (delta) desired data */
    } Qth_desiredReq_e;

    /**
     * @brief Send TSL desired data request to cloud.
     * @param [in] mode: Data sending mode (QTH_SEND_AT_MOST_ONCE or QTH_SEND_AT_LEAST_ONCE).
     * @param [in] desiredreq: Desired request type (DESIRED_ALL for full query, DESIRED_CHANGE for delta query).
     * @param [out] pkgId: MQTT packet ID on success; may be NULL. Unchanged on failure.
     * @param [in] sendCb: Callback function to be invoked when the transmission is completed.
     * @return OPRT_OK on success; negative error code on failure.
     * @note Return value indicates whether the data was successfully added to the send queue.
     *       The actual sending result is available through the send callback function.
     *       Requests are sent using the QoS specified by mode. With QTH_SEND_AT_MOST_ONCE, pkgId is 0 and sendCb is not invoked.
     *       This function sends a desired data request to the cloud server via MQTT topic "tm/desired/ttlv".
     *       The request type is encoded as TTLV with ID=1 containing the desiredreq value.
     *       The cloud will respond with desired properties that match the request type.
     */
    oprt_ret Qth_dmpDesiredReq(Qth_sendMode_e mode, Qth_desiredReq_e desiredreq, quint16_t *pkgId, Qth_sendCb_f sendCb);

    /**
     * @brief Initialize the DMP desired module.
     * @return OPRT_OK on success. Others on error, please refer to qth_errorCode.h.
     * @note This function initializes the desired data management module for cloud communication.
     */
    oprt_ret Qth_dmpDesiredInit(void);

#ifdef __cplusplus
}
#endif

#endif /* __QTH_DMP_DESIRED_H__ */
