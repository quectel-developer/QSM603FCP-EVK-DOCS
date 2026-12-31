/*************************************************************************
** @version : 0.0.1
** @date : 2026.03.31
** @brief : Bluetooth network management module
** @copyright : Copyright 2022-2023 Quectel Inc. All Rights Reserved.
*************************************************************************/

#ifndef __QTH_BLE_H__
#define __QTH_BLE_H__

#include "qhal_types.h"

#ifdef __cplusplus
extern "C"
{
#endif

    /**
    ** @brief: ble init
    ** @param [in]: none
    ** @return: OPRT_OK on success. Others on error, please refer to qth_errorCode.h
    ** @note: 初始化BLE模块(包含协议栈初始化)
    **/
    oprt_ret Qth_bleInit(void);

    /**
    ** @brief: ble deinit
    ** @param [in]: none
    ** @return: OPRT_OK on success. Others on error, please refer to qth_errorCode.h
    ** @note: 释放BLE模块资源(包含协议栈释放)
    **/
    oprt_ret Qth_bleDeinit(void);

    /**
    ** @brief: start or update ble adv
    ** @param [in]: none
    ** @return: OPRT_OK on success. Others on error, please refer to qth_errorCode.h
    ** @note: 开启或更新BLE广播，调用该接口后，手机端可以扫描到设备广播，并且可以连接设备；如果已经在广播了，再调用该接口会更新广播数据
    **/
    oprt_ret Qth_bleStartAdv(void);

    /**
    ** @brief: stop ble adv
    ** @param [in]: none
    ** @return: OPRT_OK on success. Others on error, please refer to qth_errorCode.h
    ** @note: 停止BLE广播，调用该接口后，手机端将无法扫描到设备广播，也无法连接设备
    **/
    oprt_ret Qth_bleStopAdv(void);

    /**
    ** @brief: update ble adv data
    ** @param [in]: none
    ** @return: OPRT_OK on success. Others on error, please refer to qth_errorCode.h
    ** @note: 更新BLE广播数据，仅当广播已开启(Qth_bleStartAdv)时有效；若未开启广播则返回OPRT_NOT_EXIST。调用后将以最新广播数据重新下发
    **/
    oprt_ret Qth_bleUpdateAdv(void);

    /**
    ** @brief: stop ble connect
    ** @param [in]: none
    ** @return: OPRT_OK on success. Others on error, please refer to qth_errorCode.h
    ** @note: 断开当前BLE连接
    **/
    oprt_ret Qth_bleStopConnect(void);

    /**
    ** @brief: get ble connection RSSI
    ** @param [out]: rssi pointer to store RSSI value (in dBm)
    ** @return: OPRT_OK on success. Others on error, please refer to qth_errorCode.h
    ** @note: 获取当前BLE连接的信号强度(RSSI)，RSSI值通过QHAL_BLE_SLAVE_RSSI_SET_EVENT事件定时更新
    **/
    oprt_ret Qth_bleGetRssi(qint8_t *rssi);

    /**
    ** @brief: get ble connection status
    ** @param [in]: none
    ** @return: TRUE if connected, FALSE otherwise
    ** @note: 获取当前BLE连接状态
    **/
    qbool Qth_bleGetConnStatus(void);

    /**
    ** @brief: update ble connection parameters
    ** @param [in]: none
    ** @return: OPRT_OK on success. Others on error, please refer to qth_errorCode.h
    ** @note: 更新BLE连接参数
    **/
    oprt_ret Qth_bleUpdateConnParam(void);

#ifdef __cplusplus
}
#endif

#endif /* __QTH_BLE_H__ */