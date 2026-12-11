#include "AUDIO.h"

void Audio_Init(void)
{
    #if AUDIO_MODE
    {
        GPIO_InitTypeDef GPIO_InitStructure;
        
        RCC_APB2PeriphClockCmd (AUDIO_AO_GPIO_CLK, ENABLE );              // 打开 ADC IO端口时钟
        GPIO_InitStructure.GPIO_Pin = AUDIO_AO_GPIO_PIN;                  // 配置 ADC IO 引脚模式
        GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AIN;                   // 设置为模拟输入
        
        GPIO_Init(AUDIO_AO_GPIO_PORT, &GPIO_InitStructure);               // 初始化 ADC IO
    }
    #else
    {
        GPIO_InitTypeDef GPIO_InitStructure;
        
        RCC_APB2PeriphClockCmd (AUDIO_DO_GPIO_CLK, ENABLE );          // 打开连接 传感器DO 的单片机引脚端口时钟
        GPIO_InitStructure.GPIO_Pin = AUDIO_DO_GPIO_PIN;              // 配置连接 传感器DO 的单片机引脚模式
        GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;               // 设置为上拉输入
        
        GPIO_Init(AUDIO_DO_GPIO_PORT, &GPIO_InitStructure);           // 初始化 
        
    }
    #endif
}

uint16_t Audio_GetValue(void)
{
    #if AUDIO_MODE
    uint16_t adc_sum = 0;
    
    for(uint8_t i = 0; i < 10; i++)
    {
        adc_sum += ADC_ConvertedValue[AUDIO_ADC_CHANNEL + i * 10] & 0x0FFF;
    }
    adc_sum /= 10;
    
    uint16_t db = (adc_sum * 3300 / 4096);
    return db;
    #else
    return GPIO_ReadInputDataBit(AUDIO_DO_GPIO_PORT,AUDIO_DO_GPIO_PIN);
    #endif
}
