/*************************************************************************
** @version : 0.0.1
** @date : 2023.03.02
** @brief : the implements of driver dependent definitions
** @copyright : Copyright 2022-2023 Quectel Inc. All Rights Reserved.
*************************************************************************/
#ifndef __QHAL_DRIVER_DEFINE_H__
#define __QHAL_DRIVER_DEFINE_H__
#include "qhal_types.h"

#ifdef __cplusplus
extern "C"
{
#endif

    /*******************************************************************************
                                    qhal_timer
     *******************************************************************************/
    typedef enum
    {
        QHAL_TIMER_NUM_0, /* TIMER 0 */
        QHAL_TIMER_NUM_MAX,
    } Qhal_timerNum_e;
    #define QHAL_TIMER_NUM_SWDT QHAL_TIMER_NUM_0
    /*******************************************************************************
                                    qhal_gpio
    *******************************************************************************/
    typedef  quint32_t Qhal_gpioNum_t;
    typedef  void* Qhal_gpioType_t;
    /*******************************************************************************
                                    qhal_uart
    *******************************************************************************/
    typedef enum
    {
        QHAL_UART_NUM_0, /* UART 0 */
        QHAL_UART_NUM_MAX,
    } Qhal_uartNum_e;
    /*******************************************************************************
                                    qhal_adc
    *******************************************************************************/
    typedef enum
    {
        // QHAL_ADC_NUM_0, /* ADC 0 */
        QHAL_ADC_NUM_MAX,
    } Qhal_adcNum_e;
    /*******************************************************************************
                                    qhal_i2c
    *******************************************************************************/
    typedef enum
    {
        // QHAL_I2C_NUM_0, /* I2C 0 */
        QHAL_I2C_NUM_MAX,
    } Qhal_i2cNum_e;
    /*******************************************************************************
                                    qhal_pwm
    *******************************************************************************/
    typedef enum
    {
        // QHAL_PWM_NUM_0, /* PWM 0*/
        QHAL_PWM_NUM_MAX,
    } Qhal_pwmNum_e;
    /*******************************************************************************
                                    qhal_sdio
    *******************************************************************************/
    typedef enum
    {
        // QHAL_SDIO_NUM_0, /* SDIO 0*/
        QHAL_SDIO_NUM_MAX,
    } Qhal_sdioNum_e;
    
#ifdef __cplusplus
}
#endif
#endif /*__QHAL_DRIVER_DEFINE_H__ */
