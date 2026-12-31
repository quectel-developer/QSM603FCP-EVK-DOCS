/*************************************************************************
** @version : 0.0.1
** @date : 2026.03.31
** @brief : WiFi network management module
** @copyright : Copyright 2022-2023 Quectel Inc. All Rights Reserved.
*************************************************************************/

#ifndef __QTH_WIFI_H__
#define __QTH_WIFI_H__

#include "qhal_types.h"

#ifdef __cplusplus
extern "C"
{
#endif

typedef enum
{
    QTH_WIFI_CFGMODE_SLIENT = 0,   /* Distribution network after the timeout in silent mode */
    QTH_WIFI_CFGMODE_BACKROUTE = 1, /* Distribution network timeout after connected backup routing */
}Qth_wifiConfigMode_e;

typedef enum
{
    QTH_WIFI_CFGSTA_NOT_CONFIG = 0,   /* Not configured network */
    QTH_WIFI_CFGSTA_CONFIGING,        /* In network configuration */
    QTH_WIFI_CFGSTA_ALREADY_CONFIG,   /* Network has been configured */
} Qth_wifiConfigStatus_e;


    /**
    ** @brief: wifi init
    ** @param [in]: none
    ** @return: OPRT_OK on success. Others on error, please refer to qth_errorCode.h
    ** @note: 初始化WiFi模块(包含协议栈初始化)
    **/
    oprt_ret Qth_wifiInit(void);

    /**
    ** @brief: 配置恢复后，对未配置项填充默认值并落盘，最后打印当前 WiFi 配置
    ** @param [in]: none
    ** @return: none
    ** @note: 对外接口，可在需要时手动重置/补全 WiFi 默认配置
    **/
    void Qth_wifiSetDefault(void);

    /**
    ** @brief: get wifi PDP context id
    ** @return: PDP context id (owned & persisted by WIFI module)
    **/
    quint8_t Qth_wifiGetPdpcid(void);

    /**
    ** @brief: set wifi PDP context id (persist to this module's KV)
    ** @param [in]: pdpcid - PDP context id
    ** @return: OPRT_OK on success. Others on error, please refer to qth_errorCode.h
    ** @note: PDP CID 由 WIFI 模块自行持久化
    **/
    oprt_ret Qth_wifiSetPdpcid(quint8_t pdpcid);

    /**
    ** @brief: WiFi 配网信息读写接口（由 WIFI 模块自行持久化，兼容原 Qth_configXxx 命名）
    **/
    /**
    ** @brief: set wifi info (ssid/pwd/mcc), persist to this module's KV
    ** @param [in] ssid: WiFi SSID
    ** @param [in] pwd: WiFi password
    ** @param [in] mcc: Mobile Network Code, 0 means default(China)
    ** @return: OPRT_OK on success. Others on error, please refer to qth_errorCode.h
    **/
    oprt_ret Qth_configSetWifiInfo(const char *ssid, const char *pwd, quint16_t mcc);

    /**
    ** @brief: get wifi info (ssid/pwd/mcc)
    ** @param [out] ssid: WiFi SSID buffer
    ** @param [out] pwd: WiFi password buffer
    ** @param [out] mcc: Mobile Network Code
    ** @return: OPRT_OK on success. Others on error, please refer to qth_errorCode.h
    **/
    oprt_ret Qth_configGetWifiInfo(char *ssid, char *pwd, quint16_t *mcc);

    /**
    ** @brief: clear saved wifi info (ssid/pwd), persist
    ** @return: OPRT_OK on success. Others on error, please refer to qth_errorCode.h
    **/
    oprt_ret Qth_configClearWifiInfo(void);

    /**
    ** @brief: set netcfg mode (whether enable netcfg and timeout)
    ** @param [in] enable: TRUE-enable netcfg, FALSE-silent
    ** @param [in] timeout: netcfg timeout, range 180-600s, 0xffff means no timeout
    ** @return: OPRT_OK on success. Others on error, please refer to qth_errorCode.h
    **/
    oprt_ret Qth_configSetNetcfgMode(qbool enable, quint16_t timeout);

    /**
    ** @brief: get netcfg mode
    ** @param [out] enable: netcfg enable state
    ** @param [out] timeout: netcfg timeout
    ** @return: OPRT_OK on success. Others on error, please refer to qth_errorCode.h
    **/
    oprt_ret Qth_configGetNetcfgMode(qbool *enable, quint16_t *timeout);

    /**
    ** @brief: wifi deinit
    ** @brief: wifi deinit
    ** @param [in]: none
    ** @return: OPRT_OK on success. Others on error, please refer to qth_errorCode.h
    ** @note: 释放WiFi模块(包含协议栈释放)
    **/
    oprt_ret Qth_wifiDeinit(void);

    /**
    ** @brief: open wifi netcfg
    ** @param [in]: mode - QTH_WIFI_CFGMODE_SLIENT: silent mode, QTH_WIFI_CFGMODE_BACKROUTE: backup routing mode
    ** @return: OPRT_OK on success. Others on error, please refer to qth_errorCode.h
    ** @note: 开启配网
    **/
    oprt_ret Qth_wifiOpenNetcfg(Qth_wifiConfigMode_e mode);

    /**
    ** @brief:close wifi netcfg
    ** @param [in]: none
    ** @return: OPRT_OK on success. Others on error, please refer to qth_errorCode.h
    ** @note: 仅关闭配网，保留当前WIFI连接（新增接口），
            替换原有的 Qth_wifiCloseNetcfg 接口，后者会同时关闭配网和当前连接
    **/
    oprt_ret Qth_wifiCloseNetcfg_v2(void);

    /**
    ** @brief: get wifi network config status
    ** @param: none
    ** @return: wifi config status
    ** @note: 获取配网绑定状态
    **/
    Qth_wifiConfigStatus_e Qth_wifiGetCfgStatus(void);

    /**
    ** @brief: connect route
    ** @param [in] ssid: ssid
    ** @param [in] pwd: pwd
    ** @param [in] mcc: Mobile Network Code, If the value is 0, the default is China
    ** @return: OPRT_OK on success. Others on error, please refer to qth_errorCode.h
    ** @note: 连接指定路由器，连接成功需要保存路由器信息
    **/
    oprt_ret Qth_wifiConnect(char *ssid, char *pwd, quint16_t mcc);

    /**
    ** @brief: start wifi connect
    ** @param [in]: none
    ** @param [in]: none
    ** @return: OPRT_OK on success. Others on error, please refer to qth_errorCode.h
    ** @note: 若当前保存有路由器信息，将使用保存的路由器信息连接；若没有保存的路由器信息，将返回错误码(OPRT_QTH_WIFI_ROUTER_SSID_NOTFOUND)
    **/
    oprt_ret Qth_wifiStartConnect(void);

    /**
    ** @brief: stop wifi connect
    ** @param: none
    ** @return : OPRT_OK on success. Others on error, please refer to qth_errorCode.h
    ** @note: 停止当前连接，但不清除保存的路由器信息
    **/
    oprt_ret Qth_wifiStopConnect(void);

    /**
    ** @brief: get wifi connection state
    ** @param [in]: none
    ** @return: TRUE if connected, FALSE otherwise
    ** @note: 获取当前连接状态
    **/
    qbool Qth_wifiGetConnState(void);

    /**
    ** @brief : get wifi rssi
    ** @param [in]: none
    ** @return : rssi value, unit: dBm, the smaller the value, the worse the signal quality, and the value is 0 when there is no signal
    ** @note : 获取当前信号强度，单位为dBm，值越小，信号质量越差，值为0表示未连接
    **/
    qint8_t Qth_wifiGetRssi(void);

#ifdef __cplusplus
}
#endif

#endif /* __QTH_WIFI_H__ */
