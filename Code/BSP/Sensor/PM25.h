#ifndef __PM25_H
#define __PM25_H
#include "adcx.h"
#include "sys.h"
#include "math.h"


#define     PM25_LED_GPIO_CLK                       RCC_APB2Periph_GPIOA
#define     PM25_LED_GPIO_PORT                      GPIOA
#define     PM25_LED_GPIO_PIN                       GPIO_Pin_5


#define     PM25_LED_H                              GPIO_SetBits(PM25_LED_GPIO_PORT,PM25_LED_GPIO_PIN);
#define     PM25_LED_L                              GPIO_ResetBits(PM25_LED_GPIO_PORT,PM25_LED_GPIO_PIN);

// ADC 通道宏定义
#define     PM25_VO_GPIO_CLK                        RCC_APB2Periph_GPIOA
#define     PM25_VO_GPIO_PORT                       GPIOA
#define     PM25_VO_GPIO_PIN                        GPIO_Pin_6
#define     PM25_ADC_CHANNEL                        ADC_Channel_6

void PM25_Init(void);
uint16_t PM25_GetValue(void);

#endif

