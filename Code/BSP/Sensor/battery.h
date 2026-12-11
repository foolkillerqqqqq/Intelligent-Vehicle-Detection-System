#ifndef     __BATTERY_H
#define     __BATTERY_H

#include "sys.h"
#include "adcx.h"
/******************************** 移植修改宏定义 开始 *********************************************/
#define     BATTERY_VMAX            12      /* 电池电压 电压最大值 */
#define     BATTERY_VMIN            8.4     /* 电池电压 电压最小值 */
#define     BATTERY_ZOOM            5       /* 电池电压 缩放倍数 */
#define     BATTERY_CALIBRATION     0.2     /* 电池电压 获取到的电压减去校准参数为真实电压 */

#define     BATTERY_AO_GPIO_CLK                                RCC_APB2Periph_GPIOA
#define     BATTERY_AO_GPIO_PORT                               GPIOA
#define     BATTERY_AO_GPIO_PIN                                GPIO_Pin_1
#define     BATTERY_ADC_CHANNEL                                ADC_Channel_1    // ADC 通道宏定义

/******************************** 移植修改宏定义 结束 *********************************************/

void Battery_Init(void);
void Battery_GetValue(float * voltage, uint8_t* level);  /* 电池电压 电量 */

#endif /* __ADC_H */

