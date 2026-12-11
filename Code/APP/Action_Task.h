#ifndef __ACTION_TASK_H
#define __ACTION_TASK_H


#include "main.h"
#include "Task.h"

#define MENU_PAGE_NUM       2   /* 菜单页数，不含首页 */
#define MENU_UPDATE_SPACE   100 /* OLED刷新间隔单位ms 最小值为1 */
#define DEVICE_AUTO_MODE    0   /* 自动模式 */
#define DEVICE_HAND_MODE    1   /* 手动模式 */

typedef enum
{
    MENU_MAIN_PAGE = 0,     /* 菜单页首页 */
    MENU_PAGE_ONE = 1,      /* 菜单页第一页 */
    MENU_PAGE_TWO = 2,      /* 菜单页第二页 */
    MENU_PAGE_THREE = 3,    /* 菜单页第三页 */
}Memu_Items;

typedef struct
{
    uint32_t Run_TimeStamp;     /* 当前程序执行时间 */
    uint8_t Key_ShortValue;     /* 按键短按键值 */
    uint8_t Key_LongValue;      /* 按键长按键值 */
    uint8_t Key_RepeatValue;    /* 按键持续按下键值 */
    uint8_t Menu_Page;          /* 指示当前菜单页 */
    uint8_t Limit_Flag;         /* 开始检测阈值的标志 */
    
    uint8_t Data_SelectIndex;   /* 数据界面显示索引 */
    uint8_t Para_SelectIndex;   /* 参数设置选择索引 */
    uint8_t Ctrl_SelectIndex;   /* 设备控制选择索引 */
    
    uint8_t Work_Mode;          /* 工作模式 0:手动 1:自动 */
    uint8_t Safety_Mode;        /* 安防模式 0:关闭 1:开启 */
    
    uint8_t Temp_Limit_Up;      /* 温度上限 35, 25~45 */
    uint8_t Temp_Limit_Down;    /* 温度下限 10, 5~15 */
    uint8_t Humi_Limit_Up;      /* 湿度上限 70, 60~80 */
    uint8_t Humi_Limit_Down;    /* 湿度下限 30, 20~50 */
    uint16_t MS1100_Limit;      /* 甲醛阈值 40, 20~60 */
    uint16_t PM25_Limit;        /* 灰尘阈值 120,100~200 */
    uint16_t CO2_Limit;         /* 二氧化碳阈值 800, 600~1200  */
    
    uint16_t Alarm_Cnt;         /* 报警计数 */
    uint8_t Alarm_State;        /* 报警状态 */
    
    uint16_t Filter_Cnt;        /* 滤波检测计数 */
    uint8_t Shake_Flag;         /* 震动标记 */
}Action_Operations;


extern Action_Operations Action_Ctrl;

void Action_Execute(void);


#endif
