#ifndef __SENSOR_TASK_H
#define __SENSOR_TASK_H


#include "main.h"

#define BODY_HW_ENABLE      _enable_       /* HC-SR505人体红外传感器：IO输入，任意IO脚即可 */
#define SW420_ENABLE        _enable_       /* SW420震动传感器：IO输入，任意IO脚即可 */
#define DHT11_ENABLE        _enable_       /* 温湿度传感器：单总线，仅需一个IO引脚，可任意使用空闲IO引脚 */
#define PM25_ENABLE         _enable_       /* GP2Y1010AU0F粉尘浓度传感器：ADC采集，需要使用带有ADC通道的引脚和一个IO引脚 */
#define MS1100_ENABLE       _enable_       /* MS1100甲醛传感器：ADC采集，需要使用带有ADC通道的引脚 */
#define JW01_ENABLE         _enable_       /* JW01二氧化碳传感器：USART3串口通信，可切换为USART1/2 */

#if DHT11_ENABLE == _enable_
#include    "dht11.h"
#define     DHT11_RUN_SPACE         1000    /* DHT11温湿度数据采集间隔 时间单位为Sensor_Task执行间隔 */
extern      DHT11_Data_TypeDef DHT11_Data;
#endif

#if BODY_HW_ENABLE == _enable_
#include    "body_hw.h"
#define     BODY_HW_RUN_SPACE       200     /* 人体红外传感器数据采集间隔 时间单位为Sensor_Task执行间隔 */
extern uint8_t BodyHw_State;                /* 人体红外检测结果，0x01（有人），0x00（无人） */
#endif

#if PM25_ENABLE == _enable_
#include    "PM25.h"
#define     PM25_RUN_SPACE          500   /* 粉尘浓度传感器数据采集间隔 时间单位为Sensor_Task执行间隔  */
extern uint16_t PM25_Value;               /* PM2.5浓度值，供外界使用 */
#endif

#if JW01_ENABLE == _enable_
#include    "JW01.h"
#define     JW01_RUN_SPACE          300   /* 二氧化碳传感器数据采集间隔 时间单位为Sensor_Task执行间隔  */
extern uint16_t JW01_Value;               /* 二氧化碳浓度，供外界使用 */
#endif

#if SW420_ENABLE == _enable_
#include    "sw420.h"
#define     SW420_RUN_SPACE         1       /* 震动传感器数据采集间隔 时间单位为Sensor_Task执行间隔 */
extern float SW420_Flag;                    /* 检测结果，0x01（震动），0x02（未震动），0x00（状态保持不变） */
#endif

#if MS1100_ENABLE == _enable_
#include    "ms1100.h"
#define     MS1100_RUN_SPACE        200     /* 甲醛传感器数据获取间隔 时间单位为Sensor_Task执行间隔 */
extern double MS1100_Value;                 /* 甲醛ADC采样值 - 未转换 */
#endif
void Sensor_Init(void);     /* 传感器底层接口初始化 */
void Sensor_Execute(void);  /* 传感器数据获取任务 *
#endif
