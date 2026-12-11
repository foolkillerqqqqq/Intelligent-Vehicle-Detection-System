#include "shake_motor.h"

void SHAKE_MOTOR_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    RCC_APB2PeriphClockCmd(SHAKE_MOTOR_CLK, ENABLE ); //≈‰÷√ ±÷”
    
    GPIO_InitStructure.GPIO_Pin = SHAKE_MOTOR_GPIO_PIN;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_Init(SHAKE_MOTOR_GPIO_PROT,&GPIO_InitStructure);

    SHAKE_MOTOR_OFF;
}
__IO uint8_t SHAKE_MOTOR_State;
uint8_t SHAKE_MOTOR_GetState(void)
{
    return SHAKE_MOTOR_State;
}
void SHAKE_MOTOR_Off(void)
{
    SHAKE_MOTOR_State = SHAKE_MOTOR_OFF_STATE;
    SHAKE_MOTOR_OFF;
}
void SHAKE_MOTOR_On(void)
{
    SHAKE_MOTOR_State = SHAKE_MOTOR_ON_STATE;
    SHAKE_MOTOR_ON;
}
