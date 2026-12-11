#ifndef __SHAKE_MOTOR_H
#define __SHAKE_MOTOR_H
#include "sys.h"
/* 测试情况：本文件已完成测试，功能一切正常 */
#define SHAKE_MOTOR_ON_STATE   1
#define SHAKE_MOTOR_OFF_STATE  0
/* 引脚配置 */
#define SHAKE_MOTOR_CLK                        RCC_APB2Periph_GPIOA
#define SHAKE_MOTOR_GPIO_PIN                   GPIO_Pin_4
#define SHAKE_MOTOR_GPIO_PROT                  GPIOA
/* 高电平触发 */
#define SHAKE_MOTOR_ON                         GPIO_SetBits(SHAKE_MOTOR_GPIO_PROT,SHAKE_MOTOR_GPIO_PIN)
#define SHAKE_MOTOR_OFF                        GPIO_ResetBits(SHAKE_MOTOR_GPIO_PROT,SHAKE_MOTOR_GPIO_PIN)
/* END */
void SHAKE_MOTOR_Init(void);
void SHAKE_MOTOR_On(void);
void SHAKE_MOTOR_Off(void);
uint8_t SHAKE_MOTOR_GetState(void);
#endif



