#include "encoder.h"
#if ENCODER_START_STATE
int16_t Encoder_Count = 0;

void Encoder_Init(void)
{
    /* 初始化代码使用宏定义 */
    RCC_APB2PeriphClockCmd(ENCODER_GPIO_CLK | RCC_APB2Periph_AFIO, ENABLE);
    
    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_InitStructure.GPIO_Pin = ENCODER_A_PIN | ENCODER_B_PIN;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(ENCODER_GPIO_PORT, &GPIO_InitStructure);
    
    GPIO_EXTILineConfig(GPIO_PortSourceGPIOB, ENCODER_A_PIN_SOURCE);
    GPIO_EXTILineConfig(GPIO_PortSourceGPIOB, ENCODER_B_PIN_SOURCE);
    
    EXTI_InitTypeDef EXTI_InitStructure;
    EXTI_InitStructure.EXTI_Line = ENCODER_EXTI_LINE_A | ENCODER_EXTI_LINE_B;
    EXTI_InitStructure.EXTI_LineCmd = ENABLE;
    EXTI_InitStructure.EXTI_Mode = EXTI_Mode_Interrupt;
    EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Rising_Falling;
    EXTI_Init(&EXTI_InitStructure);
    
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);
    
    NVIC_InitTypeDef NVIC_InitStructure;
    NVIC_InitStructure.NVIC_IRQChannel = ENCODER_EXTI_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;
    NVIC_Init(&NVIC_InitStructure);
}

int16_t Encoder_Get(void)
{
    int16_t Temp;
    Temp = Encoder_Count;
    Encoder_Count = 0;
    return Temp;
}

void EXTI9_5_IRQHandler(void)
{
    static uint8_t lastState = 0xFF;
    uint8_t currentState;
    
    // 读取当前AB相状态（使用宏定义）
    currentState = (GPIO_ReadInputDataBit(ENCODER_GPIO_PORT, ENCODER_A_PIN) << 1) | 
                   GPIO_ReadInputDataBit(ENCODER_GPIO_PORT, ENCODER_B_PIN);
    
    if (lastState == 0xFF) {
        lastState = currentState;
        
        if (EXTI_GetITStatus(ENCODER_EXTI_LINE_A) == SET)
        {
            if (GPIO_ReadInputDataBit(ENCODER_GPIO_PORT, ENCODER_A_PIN) == 0)
            {
                if (GPIO_ReadInputDataBit(ENCODER_GPIO_PORT, ENCODER_B_PIN) == 0)
                {
                    Encoder_Count++;
                }
                else
                {
                    Encoder_Count--;
                }
            }
            else
            {
                if (GPIO_ReadInputDataBit(ENCODER_GPIO_PORT, ENCODER_B_PIN) == 1)
                {
                    Encoder_Count++;
                }
                else
                {
                    Encoder_Count--;
                }
            }
            EXTI_ClearITPendingBit(ENCODER_EXTI_LINE_A);
        }
        
        if (EXTI_GetITStatus(ENCODER_EXTI_LINE_B) == SET)
        {
            if (GPIO_ReadInputDataBit(ENCODER_GPIO_PORT, ENCODER_B_PIN) == 0)
            {
                if (GPIO_ReadInputDataBit(ENCODER_GPIO_PORT, ENCODER_A_PIN) == 1)
                {
                    Encoder_Count++;
                }
                else
                {
                    Encoder_Count--;
                }
            }
            else
            {
                if (GPIO_ReadInputDataBit(ENCODER_GPIO_PORT, ENCODER_A_PIN) == 0)
                {
                    Encoder_Count++;
                }
                else
                {
                    Encoder_Count--;
                }
            }
            EXTI_ClearITPendingBit(ENCODER_EXTI_LINE_B);
        }
        EXTI_ClearITPendingBit(ENCODER_EXTI_LINE_A | ENCODER_EXTI_LINE_B);
        return;
    }
    
    if (currentState == lastState) {
        EXTI_ClearITPendingBit(ENCODER_EXTI_LINE_A | ENCODER_EXTI_LINE_B);
        return;
    }
    
    switch (lastState) {
        case 0x00:
            if (currentState == 0x02) Encoder_Count--;
            else if (currentState == 0x01) Encoder_Count++;
            break;
        case 0x01:
            if (currentState == 0x00) Encoder_Count--;
            else if (currentState == 0x03) Encoder_Count++;
            break;
        case 0x03:
            if (currentState == 0x01) Encoder_Count--;
            else if (currentState == 0x02) Encoder_Count++;
            break;
        case 0x02:
            if (currentState == 0x03) Encoder_Count--;
            else if (currentState == 0x00) Encoder_Count++;
            break;
    }
    
    lastState = currentState;
    EXTI_ClearITPendingBit(ENCODER_EXTI_LINE_A | ENCODER_EXTI_LINE_B);
}
#endif
