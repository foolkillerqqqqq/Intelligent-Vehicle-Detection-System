#ifndef __BODY_HW_H
#define __BODY_HW_H

#include "sys.h"

#define     BODY_HW_GPIO_CLK                                RCC_APB2Periph_GPIOB
#define     BODY_HW_GPIO_PORT                               GPIOB
#define     BODY_HW_GPIO_PIN                                GPIO_Pin_14            

void BODY_HW_Init(void);
uint8_t BODY_HW_GetValue(void);

#endif

