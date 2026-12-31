/*************************************************************************
** @version : 0.0.1
** @date : 2023.03.03
** @brief : the define of error code for DMP level, range: -0x1000 ~ -0x3fff
** @copyright : Copyright 2022-2023 Quectel Inc. All Rights Reserved.
*************************************************************************/

#ifndef __QTH_ERRORCODE_H__
#define __QTH_ERRORCODE_H__

#include "quos_errorCode.h"


/****************************************************************************
            the error code macro define for module LQTH_CONFIG
****************************************************************************/
#define OPRT_QTH_CONFIG_READ_FAILED                               (-0x1000)  //-4096, 读配置失败
#define OPRT_QTH_CONFIG_WRITE_FAILED                              (-0x1001)  //-4097, 写配置失败
#define OPRT_QTH_CONFIG_SET_DEVINFO_FAILED                        (-0x1002)  //-4098, 设置设备信息失败
#define OPRT_QTH_CONFIG_APPVER_STRDUMP_FAILED                     (-0x1003)  //-4099, 设置APP Version失败
#define OPRT_QTH_CONFIG_FORMT_ERROR                               (-0x1004)  //-4100, 设置数据格式错误
#define OPRT_QTH_CONFIG_MAC_GET_FAILED                            (-0x1005)  //-4101, 设备MAC获取失败
#define OPRT_QTH_CONFIG_NOT_ALLOW_MOD                             (-0x1006)  //-4102, 设备状态不允许修改该参数

/****************************************************************************
            the error code macro define for module LQTH_DEV
****************************************************************************/
#define OPRT_QTH_DEV_GET_CONFIG_FAILED                            (-0x1100)  //-4352, 获取配置失败
#define OPRT_QTH_DEV_NOT_AUTH                                     (-0x1101)  //-4353, 设备未认证
#define OPRT_QTH_DEV_CONN_FAILED                                  (-0x1102)  //-4354, 设备连接失败
#define OPRT_QTH_DEV_RESET_FAILED                                 (-0x1103)  //-4355, 设备重置失败
#define OPRT_QTH_DEV_REMOVE_FAILED                                (-0x1104)  //-4356, 设备移除失败
#define OPRT_QTH_DEV_ALREADY_CONNECTED                            (-0x1105)  //-4357, 设备已连接
#define OPRT_QTH_DEV_RESET_ABNORMAL                               (-0x1106)  //-4358, 设备重置异常(一机一密设备收到了新的设备密钥)
#define OPRT_QTH_DEV_STOP_CONNECTED                               (-0x1107)  //-4359, 设备未发起连接
#define OPRT_QTH_DEV_AUTH_FAILED                                  (-0x1108)  //-4360, 设备认证失败

/****************************************************************************
            the error code macro define for module LQTH_CMD
****************************************************************************/
#define OPRT_QTH_CMD_PKG_FORMAT_INVALID                           (-0x1200)  //-4608, 数据包格式错误
#define OPRT_QTH_CMD_PKG_GENERATE_FAILED                          (-0x1201)  //-4609, 数据包生成失败
#define OPRT_QTH_CMD_UNSUPPORTED                                  (-0x1202)  //-4610, 数据命令不支持
#define OPRT_QTH_CMD_PKG_SEND_FAILED                              (-0x1203)  //-4611, 数据包发送失败
#define OPRT_QTH_CMD_PKG_LEN_FAILED                               (-0x1204)  //-4612, 数据包长度不足
#define OPRT_QTH_CMD_PKG_CRC_FAILED                               (-0x1205)  //-4613, 数据包校验错误

/****************************************************************************
            the error code macro define for module LQTH_WAN
****************************************************************************/
#define OPRT_QTH_WAN_PKG_FORMAT_INVALID                           (-0x1300)  //-4864, 广域网数据包格式错误
#define OPRT_QTH_WAN_PKG_REPEATED                                 (-0x1301)  //-4865, 广域网数据包重复
#define OPRT_QTH_WAN_GET_TOPIC_FAILED                             (-0x1302)  //-4866, 广域网获取 topic 失败
#define OPRT_QTH_WAN_UNKNOWN_FAILED                               (-0x1303)  //-4867, 广域网未知连接错误
#define OPRT_QTH_WAN_GET_TOPICCOUNT_FAILED                        (-0x1304)  //-4868, 广域网获取 topic 数量失败

/****************************************************************************
            the error code macro define for module LQTH_LAN
****************************************************************************/
#define OPRT_QTH_LAN_UDP_INIT_FAILED                              (-0x1400)  //-5120, UDP初始化失败
#define OPRT_QTH_LAN_TCP_INIT_FAILED                              (-0x1401)  //-5121, TCP初始化失败
#define OPRT_QTH_LAN_GET_TCP_RANDOM_FAILED                        (-0x1402)  //-5122, 获取 TCP 链路 random 失败


/****************************************************************************
            the error code macro define for module LQTH_LOC
****************************************************************************/
#define OPRT_QTH_LOC_OUTSIDE_IS_NULL                              (-0x1500)  //-5376, 外置定位数据为空


/****************************************************************************
            the error code macro define for module QTH_SEND
****************************************************************************/
#define OPRT_QTH_SEND_INSERT_FAILED                               (-0x1600)  //-5632, 插入发送链表失败
#define OPRT_QTH_SEND_SOCKET_FAILED                               (-0x1601)  //-5633, SOCKET发送数据失败
#define OPRT_QTH_SEND_ACK_FAILED                                  (-0x1602)  //-5634, 等待发送ACK失败
#define OPRT_QTH_SEND_LINK_FAILED                                 (-0x1603)  //-5635, 没有可用的发送链路
#define OPRT_QTH_SEND_WAN_FAILED                                  (-0x1604)  //-5636, 广域网连接异常
#define OPRT_QTH_SEND_PHYMODEL_FAILED                             (-0x1605)  //-5637, 发送 PHYMODEL 数据失败
#define OPRT_QTH_SEND_TRANS_FAILED                                (-0x1606)  //-5638, 发送 TRANS 数据失败
#define OPRT_QTH_SEND_LOCATION_FAILED                             (-0x1607)  //-5639, 发送 LOCATION 数据失败
#define OPRT_QTH_SEND_NTP_FAILED                                  (-0x1608)  //-5640, 发送 NTP 数据失败


/****************************************************************************
            the error code macro define for module QTH_DMP(IOT平台下发的异常)
****************************************************************************/
#define OPRT_QTH_DMP_SERVER_ERROR                               (-0x1700)  //-5888, 调用其他微服务接口网络错误
#define OPRT_QTH_DMP_SEND_NOT_ALLOW                             (-0x1701)  //-5889, 设备消息被限制
#define OPRT_QTH_DMP_AUTH_NOT_ALLOW                             (-0x1702)  //-5890, 设备不能激活
#define OPRT_QTH_DMP_AUTH_ALREADY                               (-0x1703)  //-5891, 设备已认证
#define OPRT_QTH_DMP_PK_NOT_FOUND                               (-0x1704)  //-5892, 通过PK没有查到产品信息
#define OPRT_QTH_DMP_PAYLOAD_INVALID                            (-0x1705)  //-5893, 密码解析错误
#define OPRT_QTH_DMP_SIGN_ERROR                                 (-0x1706)  //-5894, Sign错误
#define OPRT_QTH_DMP_RAND_ILLEGAL                               (-0x1707)  //-5895, Rand不符合规则
#define OPRT_QTH_DMP_MISMATCH                                   (-0x1708)  //-5896, 参数传入的DK,PK与数据库存储的DK,PK不一致
#define OPRT_QTH_DMP_DK_ILLEGAL                                 (-0x1709)  //-5897, DK不符合规则
#define OPRT_QTH_DMP_FLAG_ILLEGAL                               (-0x170a)  //-5898, Flag不符合规则
#define OPRT_QTH_DMP_CLIENTID_ERROR                             (-0x170b)  //-5899, ClientId规则和Password不匹配
#define OPRT_QTH_DMP_DS_ERROR                                   (-0x170c)  //-5900, 设备的DS错误
#define OPRT_QTH_DMP_DK_NOT_FOUND                               (-0x170d)  //-5901, 没查到设备信息
#define OPRT_QTH_DMP_SUB_RELATED                                (-0x170e)  //-5902, 网关与子设备没有关联关系
#define OPRT_QTH_DMP_SUB_CONNECT_ALREADY                        (-0x170f)  //-5903, 子设备重复登录
#define OPRT_QTH_DMP_DEV_OFFLINE                                (-0x1710)  //-5904, 设备不在线
#define OPRT_QTH_DMP_UNKNOWN_ERROR                              (-0x1711)  //-5905, 未知错误
#define OPRT_QTH_DMP_DEV_STATIC                                 (-0x1712)  //-5906, 静态设备不可认证
#define OPRT_QTH_DMP_SERVER_CHANGE                              (-0x1713)  //-5907, 服务器信息发生变更
#define OPRT_QTH_DMP_DISCONNECT                                 (-0x1714)  //-5908, 主动断开连接
#define OPRT_QTH_DMP_RESET                                      (-0x1715)  //-5909, 云端重置
#define OPRT_QTH_DMP_NET_SWITCH                                 (-0x1716)  //-5910, 网络切换
/****************************************************************************
            the error code macro define for module LQTH_BIND
****************************************************************************/
#define OPRT_QTH_BIND_START_TIMER_FAILED                          (-0x1800)  //-6144, 开启binding信息上报定时器失败


/****************************************************************************
            the error code macro define for module LQTH_LOC
****************************************************************************/
#define OPRT_QTH_LOC_GET_INSIDE_FAILED                            (-0x1900)  //-6400, 获取内置定位数据失败


/****************************************************************************
            the error code macro define for module LQTH_OTA
****************************************************************************/
#define OPRT_QTH_OTA_REQUEST_FAILED                               (-0x1a00)  //-6656, 发起OTA请求失败
#define OPRT_QTH_OTA_ID_NOT_TASK                                  (-0x1a01)  //-6657, 该组件标识没有在进行的OTA任务
#define OPRT_QTH_OTA_DEV_OFFLINE                                  (-0x1a02)  //-6658, 设备离线状态无法更新OTA状态
#define OPRT_QTH_OTA_BUSY                                         (-0x1a03)  //-6659, 已经处于OTA任务重
#define OPRT_QTH_OTA_CANCELED                                     (-0x1a04)  //-6660, 平台主动取消升级
#define OPRT_QTH_OTA_SOTA_CB_REFUSED                              (-0x1a05)  //-6661, SOTA回调拒绝
#define OPRT_QTH_OTA_MCU_TIMEOUT                                  (-0x1a06)  //-6662, MCU更新超时
#define OPRT_QTH_OTA_VER_MISMATCH                                 (-0x1a07)  //-6663, 版本比对不匹配
#define OPRT_QTH_OTA_CAPABILITY_DISABLED                          (-0x1a08)  //-6664, 对应OTA子能力(FOTA/SOTA)未编译启用
#define OPRT_QTH_OTA_CONFIRM_TIMEOUT                              (-0x1a09)  //-6665, 应用层未在超时内响应plan确认回调
#define OPRT_QTH_OTA_CONTROL_TIMEOUT                              (-0x1a0a)  //-6666, 云端未在超时内下发0x0117升级控制命令
#define OPRT_QTH_OTA_PLAN_PARSE_FAILED                            (-0x1a0b)  //-6667, 0x0119计划报文解析失败(字段缺失/格式异常)
#define OPRT_QTH_OTA_RECOVERY_FAILED                              (-0x1a0c)  //-6668, 冷启动恢复OTA任务失败(持久化目标组件丢失)
#define OPRT_QTH_OTA_SELF_DOWNLOAD_TIMEOUT                        (-0x1a0d)  //-6669, SOTA下载阶段超时


/****************************************************************************
            the error code macro define for module LQTH_BLE
****************************************************************************/
#define OPRT_QTH_BLE_CREATE_DB_FAILED                             (-0x1b00)  //-6912, 创建 ble db 失败
#define OPRT_QTH_BLE_ADD_SOCKET_CHANNEL_FAILED                    (-0x1b01)  //-6913, 添加 ble socket channel 失败
#define OPRT_QTH_BLE_APP_CONFIG_TIMEOUT                           (-0x1b02)  //-6914, 等待APP配网超时
#define OPRT_QTH_BLE_ALREADY_CONNECT                              (-0x1b03)  //-6915, ble 已连接
#define OPRT_QTH_BLE_GET_INDEX_FAILED                             (-0x1b04)  //-6916, 获取ble索引失败

/****************************************************************************
            the error code macro define for module LQTH_WIFI
****************************************************************************/
#define OPRT_QTH_WIFI_OPEN_NETCFG_FAILED                          (-0x1c00)  //-7168, 打开 wifi 配网失败
#define OPRT_QTH_WIFI_CONN_ROUTER_FAILED                          (-0x1c01)  //-7169, 连接路由器失败
#define OPRT_QTH_WIFI_ROUTER_DISCONNECTED                         (-0x1c02)  //-7170, 路由器断连
#define OPRT_QTH_WIFI_ROUTER_SSID_NOTFOUND                        (-0x1c03)  //-7171, 路由器SSID为空
#define OPRT_QTH_WIFI_ROUTER_NOT_CONNECT                          (-0x1c04)  //-7172, 当前未连接路由器
#define OPRT_QTH_WIFI_CONN_INTERNET_FAILED                        (-0x1c05)  //-7173, 无法连接因特网
#define OPRT_QTH_WIFI_SWITCH_FAILED                               (-0x1c06)  //-7174, 切换路由器失败
#define OPRT_QTH_WIFI_BEACON_LOST                                 (-0x1c08)  //-7176, WIFI连接BEACON丢失
#define OPRT_QTH_WIFI_PASSWORD                                    (-0x1c09)  //-7177, WIFI连接密码错误
#define OPRT_QTH_WIFI_NO_AP                                       (-0x1c0A)  //-7178, WIFI连接找不到AP
#define OPRT_QTH_WIFI_AP_AUTH                                     (-0x1c0B)  //-7179, WIFI连接鉴权失败
#define OPRT_QTH_WIFI_DHCP_FAIL                                   (-0x1c0C)  //-7180, WIFI连接DHCP失败
#define OPRT_QTH_WIFI_ASSOC_FULL                                  (-0x1c0D)  //-7181, WIFI连接AP接入点已满
#define OPRT_QTH_WIFI_ASSOC_FAIL                                  (-0x1c0E)  //-7182, WIFI连接关联失败(通常为AP被拉黑)
#define OPRT_QTH_WIFI_TIMEOUT                                     (-0x1c0F)  //-7183, WIFI连接超时

/****************************************************************************
            the error code macro define for module LQTH_SUBDEV
****************************************************************************/
#define OPRT_QTH_SUBDEV_OFFLINE                                   (-0x1d00)  //-7424, 当前子设备离线
#define OPRT_QTH_SUBDEV_NODE_NOTFOUND                             (-0x1d01)  //-7425, 未找到当前子设备
#define OPRT_QTH_SUBDEV_PS_NOTFOUNT                               (-0x1d02)  //-7426, 未找到当前子设备产品密钥
#define OPRT_QTH_SUBDEV_DS_NOTFOUNT                               (-0x1d03)  //-7427, 未找到当前子设备设备密钥
#define OPRT_QTH_SUBDEV_ALREADY_LOGIN                             (-0x1d04)  //-7428, 当前子设备已登陆

/****************************************************************************
            the error code macro define for module LQTH_SUBMGR
****************************************************************************/
#define OPRT_QTH_SUBMGR_OPEN_NETCFG_FAILED                    (-0x1e00)  //-7680, 

/****************************************************************************
            the error code macro define for module LQTH_SUBOTA
****************************************************************************/
#define OPRT_QTH_SUBOTA_ISBUSY                    (-0x1f00)  //-7936, 正处于OTA进程中


/****************************************************************************
            the error code macro define for module LQTH_CORE
****************************************************************************/
#define OPRT_QTH_CORE_NOT_START                            (-0x2000)  //-8192, CORE未启动，无法使用相关功能


/****************************************************************************
            the error code macro define for module LQTH_AICHAT
****************************************************************************/
#define OPRT_QTH_AICHAT_INVALID_PARAM                      (-0x3000)  //-12288, 参数无效（空指针、长度为0等）
#define OPRT_QTH_AICHAT_MEM_ALLOC_FAILED                   (-0x3001)  //-12289, 内存分配失败
#define OPRT_QTH_AICHAT_GET_CONFIG_FAILED                  (-0x3002)  //-12290, 获取设备配置失败（PK/DK/DS）
#define OPRT_QTH_AICHAT_ALREADY_CONNECTED                  (-0x3003)  //-12291, 已处于连接状态，需先断开
#define OPRT_QTH_AICHAT_URI_BUILD_FAILED                   (-0x3004)  //-12292, 构建连接 URI 失败
#define OPRT_QTH_AICHAT_HEADER_BUILD_FAILED                (-0x3005)  //-12293, 构建鉴权请求头失败
#define OPRT_QTH_AICHAT_WS_INIT_FAILED                     (-0x3006)  //-12294, WebSocket 初始化失败
#define OPRT_QTH_AICHAT_WS_START_FAILED                    (-0x3007)  //-12295, WebSocket 启动失败
#define OPRT_QTH_AICHAT_NOT_CONNECTED                      (-0x3008)  //-12296, 当前未处于连接状态
#define OPRT_QTH_AICHAT_JSON_BUILD_FAILED                  (-0x3009)  //-12297, 构建上行 JSON 事件失败（缓冲区不足）
#define OPRT_QTH_AICHAT_SEND_FAILED                        (-0x300a)  //-12298, WebSocket 数据发送失败
#define OPRT_QTH_AICHAT_TEXT_TOO_LONG                      (-0x300b)  //-12299, 输入文本超出最大长度限制（AI_TEXT_MAX_LEN）
#define OPRT_QTH_AICHAT_EVT_QUEUE_FULL                     (-0x300c)  //-12300, 事件分发队列已满，音频帧被丢弃
#define OPRT_QTH_AICHAT_LLM_INPUTS_INVALID                 (-0x300d)  //-12301, LLM 自定义输入参数非法（非 JSON 对象/过长/未闭合）

/****************************************************************************
            the error code macro define for module LQTH_BS (domain bootstrap)
****************************************************************************/
#define OPRT_QTH_BS_NOT_INIT                               (-0x3100)  //-12544, core初始化未完成
#define OPRT_QTH_BS_NOT_READY                              (-0x3101)  //-12545, Get地址为空或冻结，稍后重试
#define OPRT_QTH_BS_BUSY                                   (-0x3102)  //-12546, revision冲突或MQTT涉及DMPSET，零修改不缓存
/* -0x3103 保留空洞：原RSP_ERROR并入TRANSIENT */
#define OPRT_QTH_BS_TRANSIENT                              (-0x3104)  //-12548, 响应/网络查询失败统一分类，经QUERY_FAILED报告
#define OPRT_QTH_BS_DISABLED                               (-0x3105)  //-12549, 引导被裁剪，桩不可伪装成功
#define OPRT_QTH_BS_INVALID_URL                            (-0x3106)  //-12550, URL非法/超长/协议不在白名单
#define OPRT_QTH_BS_RESETTING                              (-0x3107)  //-12551, 修改被CLEAR/RESET冻结拒绝，不排队
#define OPRT_QTH_BS_CLEANUP_FAILED                         (-0x3108)  //-12552, 保留，本期不产生（DMP生命周期超预算属独立加固任务）

#endif /* __QTH_ERRORCODE_H__ */
