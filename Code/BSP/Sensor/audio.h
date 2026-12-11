#ifndef  __AUDIO_H
#define  __AUDIO_H
#include "stm32f10x.h"
#include "adcx.h"
#include "sys.h"
#include <math.h>
/* 本文件功能测试完成 功能一切正常 */
/***************根据自己需求更改****************/
#define    AUDIO_MODE     1   /* 0:数字输入 1:模拟输入 */
#if AUDIO_MODE
#define     AUDIO_AO_GPIO_CLK                       RCC_APB2Periph_GPIOA
#define     AUDIO_AO_GPIO_PORT                      GPIOA
#define     AUDIO_AO_GPIO_PIN                       GPIO_Pin_1
#define     AUDIO_ADC_CHANNEL                       ADC_Channel_1    // ADC 通道宏定义

#else
#define     AUDIO_DO_GPIO_CLK                       RCC_APB2Periph_GPIOA
#define     AUDIO_DO_GPIO_PORT                      GPIOA
#define     AUDIO_DO_GPIO_PIN                       GPIO_Pin_1            

#endif
/*********************END**********************/


void Audio_Init(void);
uint16_t Audio_GetValue(void);

#endif

