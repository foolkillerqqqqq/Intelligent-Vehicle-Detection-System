#ifndef __ENCODER_H
#define __ENCODER_H

#include "stm32f10x.h"

#define ENCODER_START_STATE     0   /* 0：禁用文件 1：使能文件 */
#if ENCODER_START_STATE
// 编码器引脚宏定义 - 方便移植修改
#define ENCODER_GPIO_PORT          GPIOB
#define ENCODER_GPIO_CLK           RCC_APB2Periph_GPIOB

#define ENCODER_A_PIN              GPIO_Pin_6
#define ENCODER_B_PIN              GPIO_Pin_7

#define ENCODER_A_PIN_SOURCE       GPIO_PinSource6
#define ENCODER_B_PIN_SOURCE       GPIO_PinSource7

#define ENCODER_EXTI_LINE_A        EXTI_Line6
#define ENCODER_EXTI_LINE_B        EXTI_Line7

#define ENCODER_EXTI_IRQn          EXTI9_5_IRQn

// 函数声明
void Encoder_Init(void);
int16_t Encoder_Get(void);

#endif
#endif
