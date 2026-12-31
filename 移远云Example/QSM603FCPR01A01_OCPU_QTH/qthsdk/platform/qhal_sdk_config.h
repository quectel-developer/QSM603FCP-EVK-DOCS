#ifndef __QHAL_SDK_CONFIG_H__
#define __QHAL_SDK_CONFIG_H__
#include "qthsdk_config.h"

#ifndef CONFIG_CLOUD_OTA_SOURCE
#define CONFIG_CLOUD_OTA_SOURCE          1 /* FOTA下载服务源，1：Quecthing,0：模组自身 */
#endif

#ifndef CONFIG_CLOUD_TLS_AUTH_MODE
#define CONFIG_CLOUD_TLS_AUTH_MODE         0 /*0-x509 认证 1-psk 认证*/
#endif

/* 平台是否提供TLS socket能力,独立于内核TLS配置。 */
#ifndef CONFIG_PLATFORM_ENABLE_TLS
#define CONFIG_PLATFORM_ENABLE_TLS 0
#endif

/* WIFI扫描功能,默认保持关闭。 */
#ifndef CONFIG_PLATFORM_ENABLE_WIFI_SCAN
#define CONFIG_PLATFORM_ENABLE_WIFI_SCAN 0
#endif

/* 模组原生OTA是否需要HTTP下载地址。 */
#ifndef CONFIG_PLATFORM_ENABLE_OTA_HTTP
#define CONFIG_PLATFORM_ENABLE_OTA_HTTP 0
#endif

/* AT OTA异步读取,本平台尚未接入异步任务。 */
#ifndef CONFIG_PLATFORM_ENABLE_OTA_RD_ASYNC
#define CONFIG_PLATFORM_ENABLE_OTA_RD_ASYNC 0
#endif

#if (1 == CONFIG_PLATFORM_ENABLE_OTA_RD_ASYNC)
#error "OTA async read is not implemented for this platform"
#endif

/* 云端日志上传至PASS,默认关闭;AT手动命令需单独注册。 */
#ifndef CONFIG_PLATFORM_ENABLE_LOG_PASS_REPORT
#define CONFIG_PLATFORM_ENABLE_LOG_PASS_REPORT 0
#endif

/* BLE功能,默认保持关闭。 */
#ifndef CONFIG_PLATFORM_ENABLE_BLE
#define CONFIG_PLATFORM_ENABLE_BLE 1
#endif

/* 内核mbedTLS连接适配补丁。 */
#ifndef CONFIG_PATCH_KERNEL_MBEDTLS_CONNECT
#define CONFIG_PATCH_KERNEL_MBEDTLS_CONNECT 0
#endif

/* mbedTLS私钥解析适配补丁。 */
#ifndef CONFIG_PATCH_KERNEL_MBEDTLS_PARSE_PK
#define CONFIG_PATCH_KERNEL_MBEDTLS_PARSE_PK 0
#endif

/* 通过QHAL socket提供mbedTLS BIO收发。 */
#ifndef CONFIG_PATCH_KERNEL_MBEDTLS_NET
#define CONFIG_PATCH_KERNEL_MBEDTLS_NET 0
#endif

#endif /* __QHAL_SDK_CONFIG_H__ */
