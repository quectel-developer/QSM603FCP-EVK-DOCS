/**
 * @file qth_bleMgr.h
 * @brief BLE Protocol Manager Header File
 * @version 0.0.1
 * @date 2025.11.11
 *
 * This file defines the interface for BLE (Bluetooth Low Energy) protocol management,
 * including functions for receiving data, establishing connections, and disconnecting.
 */
#ifndef __QTH_BLEMGR_H__
#define __QTH_BLEMGR_H__

#include "qhal_types.h"

#ifdef __cplusplus
extern "C"
{
#endif

    /**
     * @brief Receive BLE data
     *
     * Receives data from a BLE connection identified by the connection index
     *
     * @param conn_idx BLE connection index
     * @param buf Buffer to store received data
     * @param bufLen Length of the buffer
     * @return Operation result
     * @retval OPRT_OK Success
     * @retval Other error codes if receiving fails
     */
    oprt_ret Qth_bleMgrRecv(quint8_t conn_idx, quint8_t *buf, quint16_t bufLen);

    /**
     * @brief Establish BLE connection
     *
     * Initiates a BLE connection using the specified connection index
     *
     * @param conn_idx BLE connection index
     * @return Operation result
     * @retval OPRT_OK Success
     * @retval Other error codes if connection fails
     */
    oprt_ret Qth_bleMgrConnect(quint8_t conn_idx);

    /**
     * @brief Disconnect BLE connection
     *
     * Terminates a BLE connection identified by the connection index
     *
     * @param conn_idx BLE connection index
     * @return Operation result
     * @retval OPRT_OK Success
     * @retval Other error codes if disconnection fails
     */
    oprt_ret Qth_bleMgrDisConnect(quint8_t conn_idx);

#ifdef __cplusplus
}
#endif

#endif /* __QTH_BLEMGR_H__ */
