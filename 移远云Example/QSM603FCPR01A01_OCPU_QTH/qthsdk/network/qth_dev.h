/*************************************************************************
** @version : 0.0.1
** @date : 2026.03.31
** @brief : Device management module
** @copyright : Copyright 2022-2023 Quectel Inc. All Rights Reserved.
*************************************************************************/

#ifndef __QTH_DEV_H__
#define __QTH_DEV_H__

#include "qhal_types.h"

#ifdef __cplusplus
extern "C"
{
#endif

    /**
    ** @brief : device connect status
    **/
    typedef enum
    {
        QTH_DEV_STATUS_NETCFG = 0,          /* 配网状态，已开启配网广播 */
        QTH_DEV_STATUS_NETCFGED = 2,        /* 配网完成，已获取到 ssid/pwd */
        QTH_DEV_STATUS_CONNECTED_ROUTE = 3, /* 已连接路由 */
        QTH_DEV_STATUS_CONNECTED_DMP = 4,   /* 已连接 DMP 平台 */
        QTH_DEV_STATUS_SLIENT = 5,          /* 静默状态，未开启配网广播 */
    } Qth_devStatus_e;

    /**
    ** @brief 统一网络管理（NWM）抽象：供日志上报等"数据用户"查询/占用网络
    ** @note  qthsdk-cloud 为多网络架构，网络由设备管理器(Qth_devStart)统一拉起与回收，
    **       故 Occupy/Release 仅维护占用计数（首占用不重复拉网、末释放不自动关网，
    **       避免与设备管理器生命周期冲突）；状态查询按当前 PDP 类型分发到对应模块。
    **/

    /* 统一网络事件 ID：供数据用户（日志上报等）订阅网络连通事件。
       define/qth_eventid.h 未被纳入模块构建产物，故在此本地定义；取值避开
       Qth_devEvent_e(0~10) 区间，由事件系统按 ID 链表分发，互不冲突 */
    enum
    {
        QTH_EVENT_ID_NETWORK_LTE  = 0x100,  /*!< LTE 网络事件 */
        QTH_EVENT_ID_NETWORK_WIFI = 0x101,  /*!< WiFi 网络事件 */
        QTH_EVENT_ID_NETWORK_ETH  = 0x102,  /*!< Ethernet 网络事件 */
    };

    /* 网络状态真值枚举：Qth_nwGetStatus 返回值（与平台语义一致） */
    typedef enum
    {
        QTH_EVENT_VAL_NETWORK_CLOSED = 0,
        QTH_EVENT_VAL_NETWORK_CONNECTING = 1,
        QTH_EVENT_VAL_NETWORK_CONNECTED = 2,
        QTH_EVENT_VAL_NETWORK_DISCONNECT = 3,
        QTH_EVENT_VAL_NETWORK_CONNTIMEOUT = 4,
    } Qth_eventValNetwork_e;

    /**
    ** @brief 获取当前网络状态（统一真值来源）
    ** @return 当前网络状态（CONNECTED / CLOSED，多网络架构下不区分 CONNECTING）
    **/
    Qth_eventValNetwork_e Qth_nwGetStatus(void);


    /**
    ** @brief : init all components
    ** @param [in] : none
    ** @param [out] : none
    ** @return : OPRT_OK on success. Others on error, please refer to qth_errorCode.h
    ** @note: 初始化所有组件，包括协议栈、网络配置等，需要 QthSDK 其他接口前调用
    **/
    oprt_ret Qth_devInit(void);

    /**
    ** @brief : start process
    ** @param [in] : none
    ** @param [out] : none
    ** @return : OPRT_OK on success. Others on error, please refer to qth_errorCode.h
    ** @note: 开启设备连接
        支持WIFI网络的情况下：若存在 SSID/PWD 信息，会连接到指定 SSID，否则会开启 BLE 广播 进入网络配置状态
    **/
    oprt_ret Qth_devStart(void);

    /**
    ** @brief : stop process
    ** @param [in] : none
    ** @param [out] : none
    ** @return : OPRT_OK on success. Others on error, please refer to qth_errorCode.h
    ** @note: 断开设备连接
    **/
    oprt_ret Qth_devStop(void);

    /**
    ** @brief: dev reset
    ** @param [in]: none
    ** @return: OPRT_OK on success. Others on error, please refer to qth_errorCode.h
    ** @note: 重置设备绑定状态，清除所有网络配置信息，恢复到初始状态，将重启设备
    **/
    oprt_ret Qth_devReset(void);

    /**
    ** @brief: dev remove
    ** @param [in]: none
    ** @return: OPRT_OK on success. Others on error, please refer to qth_errorCode.h
    ** @note: 移除设备：清除所有绑定码与网络配置信息，重新生成绑定信息，恢复初始状态并复位设备
            已配网时先断开云端连接，等socket真正关闭后再清除WiFi信息并复位
    **/
    oprt_ret Qth_devRemove(void);

    /**
    ** @brief : get dev status
    ** @param [out] status: dev status
    ** @return : OPRT_OK on success. Others on error, please refer to qth_errorCode.h
    **/
    oprt_ret Qth_devGetStatus(Qth_devStatus_e *status);

    /**
    ** @brief : set dev status
    ** @param [in] status: dev status
    ** @return : OPRT_OK on success. Others on error, please refer to qth_errorCode.h
    **/
    oprt_ret Qth_devSetStatus(Qth_devStatus_e status);

#ifdef __cplusplus
}
#endif

#endif /* __QTH_DEV_H__ */
