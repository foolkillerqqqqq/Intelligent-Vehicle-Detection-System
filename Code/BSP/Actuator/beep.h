#ifndef __BEEP_H
#define __BEEP_H
#include "sys.h"
#define BEEP_ON_STATE   1
#define BEEP_OFF_STATE  0
/* 引脚配置 */
#define BEEP_CLK                        RCC_APB2Periph_GPIOB
#define BEEP_GPIO_PIN                   GPIO_Pin_15
#define BEEP_GPIO_PROT                  GPIOB
/* 低电平触发 */
#define BEEP_ON                         GPIO_SetBits(BEEP_GPIO_PROT,BEEP_GPIO_PIN)
#define BEEP_OFF                        GPIO_ResetBits(BEEP_GPIO_PROT,BEEP_GPIO_PIN)
/* END */
void BEEP_Init(void);
void BEEP_On(void);
void BEEP_Off(void);
uint8_t BEEP_GetState(void);
#endif



