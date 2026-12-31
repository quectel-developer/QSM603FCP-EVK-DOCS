/**
 * @file qhal_prdtest.h
 * @version 0.0.1
 * @date 2023.03.02
 * @brief Production-test command registration HAL abstraction.
 * @note All APIs in this file are optional for platform adaptation.
 * @copyright Copyright 2022-2023 Quectel Inc. All Rights Reserved.
 */

#ifndef __QHAL_PRDTEST_H__
#define __QHAL_PRDTEST_H__

#include "qhal_types.h"

#ifdef __cplusplus
extern "C"
{
#endif

    /**
     * @brief Product-test command descriptor.
     */
    typedef struct
    {
        const char *name;
        const char *help; /**< Command help text, can be shown by the platform shell */
        void (*function)(char *pcWriteBuffer, int xWriteBufferLen, int argc, char **argv);
    } Qhal_prdtestCmd_t;

    /**
     * @brief Register product-test commands.
     * @param[in] command Command array pointer.
     * @param[in] command_num Number of command entries.
     * @return OPRT_OK on success, otherwise error code (see qhal_errorCode.h).
     * @note Registered commands are exposed through the platform product-test entry when this feature is implemented.
     * @note LTE_AT(optional)
     * @note LTE_Open(optional)
     * @note WIFI_HEX(optional)
     * @note WIFI_Open(optional)
     * @note BLE_HEX(optional)
     * @note BLE_Open(optional)
     */
    oprt_ret Qhal_prdtest_register(Qhal_prdtestCmd_t *command, quint16_t command_num);

#ifdef CONFIG_PLATFORM_ENABLE_AT_PROD_TEST
    /**
     * @brief Query whether AT production-test mode has been entered.
     * @return TRUE if production-test mode is active, otherwise FALSE.
     * @note The flag is set by the "ql_prod 1" debug-console command and is RAM only.
     * @note WIFI_HEX(optional)
     */
    qbool Qhal_prdtest_prodModeGet(void);
#endif

#ifdef __cplusplus
}
#endif

#endif /* __QHAL_PRDTEST_H__ */
