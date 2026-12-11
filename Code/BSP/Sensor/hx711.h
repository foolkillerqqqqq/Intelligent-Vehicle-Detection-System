#ifndef __HX711_H
#define __HX711_H

#include "sys.h"
/* 引脚分配宏定义 */
#define HX711_SCK_CLK   RCC_APB2Periph_GPIOB
#define HX711_SCK_PORT  GPIOB
#define HX711_SCK_PIN   GPIO_Pin_0
#define HX711_SCK       PBout(0)    // PB0

#define HX711_SDA_CLK   RCC_APB2Periph_GPIOB
#define HX711_SDA_PORT  GPIOB
#define HX711_SDA_PIN   GPIO_Pin_1
#define HX711_DOUT      PBin(1)     // PB1
/* END */

void HX711_Init(void);
uint32_t HX711_Read(void);
uint32_t HX711_GetMaopi(void);
int32_t HX711_GetWeight(void);

#endif

