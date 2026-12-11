#ifndef __ACTUATOR_TASK_H
#define __ACTUATOR_TASK_H


#include "main.h"

/* _enable_:使能某个执行器 _disable_:失能某个执行器 */
#define BEEP_ENABLE             _enable_    /* 蜂鸣器驱动：需要任意一个IO引脚 */
#define FAN_ENABLE              _enable_    /* 无刷风扇驱动：需要一个IO引脚和一个继电器 */
#define JSQ_ENABLE              _enable_    /* 加湿器模块驱动：需要一个IO引脚和一个继电器/专用驱动板 */
#define PTC_ENABLE              _enable_    /* PTC加热器模块驱动：需要一个IO引脚和一个继电器 */
#define TEC_ENABLE              _enable_    /* TEC制冷片模块驱动：需要一个IO引脚和一个继电器 */
#define LED_MODULE_ENABLE       _enable_    /* 大功率LED模块驱动：需要一个IO引脚 或者 使用一个带有PWM通道的引脚 */
/* ***************************宏定义 结束*********************************** */

/* ***************************预编译 开始*********************************** */
/* 注意：标志类变量使用后需要清除 */

#if BEEP_ENABLE == _enable_
#include "beep.h"
#define     BEEP_RUN_SPACE              30
typedef struct
{
    uint8_t (*RunState)(void);                  /* 运行状态 0x00（关闭状态） 0x01(开启状态) */
    void (*Stop)(void);
    void (*Start)(void);
}BEEP_Operations;
extern BEEP_Operations BEEP_Ctrler;             /* 蜂鸣器控制器，控制蜂鸣器开启/关闭 */
#endif

#if FAN_ENABLE == _enable_
#include "fan.h"
#define     FAN_RUN_SPACE               20
typedef struct
{
    uint8_t (*RunState)(void);                  /* 运行状态 0x00（关闭状态） 0x01(开启状态) */
    void (*Stop)(void);
    void (*Start)(void);
}FAN_Operations;
extern FAN_Operations FAN_Ctrler;               /* 风扇控制器，控制风扇开启/关闭 */
#endif

#if LED_MODULE_ENABLE == _enable_
#include "led_module.h"
#define     LED_MODULE_RUN_SPACE        25
typedef struct
{
#if LED_MODE == LED_MODE_DATA
    uint8_t (*RunState)(void);                  /* 运行状态 0x00（关闭状态） 0x01(开启状态) */
    void (*Stop)(void);
    void (*Start)(void);
#else
    void (*SetDuty)(uint8_t);
#endif
}LEDM_Operations;
extern LEDM_Operations LEDM_Ctrler;             /* 大功率LED控制器，控制灯光开启/关闭 */
#endif

#if JSQ_ENABLE == _enable_
#include "jsq.h"
#define     JSQ_RUN_SPACE               15
typedef struct
{
    uint8_t (*RunState)(void);                  /* 运行状态 0x00（关闭状态） 0x01(开启状态) */
    void (*Stop)(void);
    void (*Start)(void);
}JSQ_Operations;
extern JSQ_Operations JSQ_Ctrler;               /* 加湿器控制器，控制加湿器开启/关闭 */
#endif


#if PTC_ENABLE == _enable_
#include "ptc.h"
#define     PTC_RUN_SPACE               10
typedef struct
{
    uint8_t (*RunState)(void);                  /* 运行状态 0x00（关闭状态） 0x01(开启状态) */
    void (*Stop)(void);
    void (*Start)(void);
}PTC_Operations;
extern PTC_Operations PTC_Ctrler;               /* PTC加热片控制器，控制加热片开启/关闭 */
#endif

#if TEC_ENABLE == _enable_
#include "tec.h"
#define     TEC_RUN_SPACE               5
typedef struct
{
    uint8_t (*RunState)(void);                  /* 运行状态 0x00（关闭状态） 0x01(开启状态) */
    void (*Stop)(void);
    void (*Start)(void);
}TEC_Operations;
extern TEC_Operations TEC_Ctrler;               /* TEC制冷片控制器，控制制冷片开启/关闭 */
#endif


void Actuator_Init(void);       /* 执行器底层接口初始化 */
void Actuator_Execute(void);    /* 执行器动作任务 */


#endif
