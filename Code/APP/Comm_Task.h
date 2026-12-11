#ifndef __COMM_TASK_H
#define __COMM_TASK_H
#include "main.h"
#include <stdbool.h>

/* _enable_:使能某个通信模块 _disable_:失能某个通信模块 */
#define WIFI_ENABLE             _enable_    /* ESP01S WIFI模块：需要一个串口 USART1/2/3均可 */

#if WIFI_ENABLE  ==  _enable_
#include "wifi.h"
#define WIFI_RUN_SPACE          1       /* 数据检查间隔，检查是否接受到新的数据 时间单位为Comm_Task执行间隔 */
typedef struct
{
    /* 接收部分 */
    __IO uint8_t Update_Flag;           /* ESP01S接收完一帧数据标志 外部通过判断该标志位判断是否接收到新的信息 使用后需要清除 */
    __IO uint8_t Led_State;             /* 接收云端发送的控制信息 */
    __IO uint8_t Led_State_Flag;        /* LED控制状态更新标志 */
    __IO uint8_t Fan_State;             /* 接收云端发送的控制信息 */
    __IO uint8_t Fan_State_Flag;        /* 风扇控制状态更新标志 */
    __IO uint8_t Humidifier_State;      /* 接收云端发送的控制信息 */
    __IO uint8_t Humidifier_State_Flag; /* 加湿器控制状态更新标志 */
    __IO uint8_t Temp_Limit_Up;         /* 温度上限值 */
    __IO uint8_t Humi_Limit_Down;       /* 湿度下限值 */
    //......后续信息需要根据云平台下发信息定义
}WIFI_Operations;
extern WIFI_Operations WIFI_Ctrler;
#endif

void Comm_Init(void);       /* 通信接口初始化 */
void Comm_Execute(void);    /* 通信任务 */

#endif
