#include "battery.h"
/* 电量传感器 */
void Battery_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    
    RCC_APB2PeriphClockCmd (BATTERY_AO_GPIO_CLK, ENABLE );    // 打开 ADC IO端口时钟
    GPIO_InitStructure.GPIO_Pin = BATTERY_AO_GPIO_PIN;        // 配置 ADC IO 引脚模式
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AIN;        // 设置为模拟输入
    
    GPIO_Init(BATTERY_AO_GPIO_PORT, &GPIO_InitStructure);     // 初始化 ADC IO
}


uint16_t Battery_ADC_Read(void)
{
    uint16_t adc_sum = 0;
    //设置指定ADC的规则组通道，采样时间
    for(uint8_t i = 0; i < 10; i++)
    {
        adc_sum += ADC_ConvertedValue[BATTERY_ADC_CHANNEL + i * 10] & 0x0FFF;
    }
    adc_sum /= 10;
    return adc_sum;
}

void Battery_GetValue(float * voltage, uint8_t* level)
{
    *voltage = (Battery_ADC_Read() * 3.3 / 4096) * BATTERY_ZOOM - BATTERY_CALIBRATION;
    *level = (uint8_t)(((*voltage - BATTERY_VMIN) / (BATTERY_VMAX * 1.0 - BATTERY_VMIN)) * 100);
}



