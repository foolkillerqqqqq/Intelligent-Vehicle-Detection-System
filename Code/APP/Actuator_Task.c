#include "Actuator_Task.h"
__IO uint32_t Actuator_TimeCnt = 0;   /* 执行器动作任务运行时间 单位为Sensor_Task任务运行间隔；如运行间隔为5ms 单位则为5ms */



#if BEEP_ENABLE == _enable_
    BEEP_Operations BEEP_Ctrler = {
        .RunState = BEEP_GetState,
        .Stop = BEEP_Off,
        .Start = BEEP_On
    };
#endif

#if FAN_ENABLE == _enable_
    FAN_Operations FAN_Ctrler = {
        .RunState = FAN_GetState,
        .Stop = FAN_Off,
        .Start = FAN_On
    };
#endif

#if LED_MODULE_ENABLE == _enable_
    LEDM_Operations LEDM_Ctrler = {
#if LED_MODE == LED_MODE_DATA
        .RunState = LED_MOUDLE_GetState,
        .Stop = LED_MOUDLE_Off,
        .Start = LED_MOUDLE_On,
#else
        .SetDuty = LED_MODULE_SetDuty
#endif
    };
#endif
#if JSQ_ENABLE == _enable_
    JSQ_Operations JSQ_Ctrler = {
        .RunState = JSQ_GetState,
        .Stop = JSQ_Off,
        .Start = JSQ_On
    };
#endif

#if PTC_ENABLE == _enable_
    PTC_Operations PTC_Ctrler = {
        .RunState = PTC_GetState,
        .Stop = PTC_Off,
        .Start = PTC_On
    };
#endif
#if TEC_ENABLE == _enable_
    TEC_Operations TEC_Ctrler = {
        .RunState = TEC_GetState,
        .Stop = TEC_Off,
        .Start = TEC_On
    };
#endif


/**
 * @brief   执行器底层接口初始化
 * @param   none
 * @retval  none
 */
void Actuator_Init(void)
{

#if BEEP_ENABLE == _enable_
    BEEP_Init();
#endif

#if FAN_ENABLE == _enable_
    FAN_Init();
#endif

#if LED_MODULE_ENABLE == _enable_
    LED_MODULE_Init();
#endif
#if JSQ_ENABLE == _enable_
    JSQ_Init();
#endif

#if PTC_ENABLE == _enable_
    PTC_Init();
#endif

#if TEC_ENABLE == _enable_
    TEC_Init();
#endif


}
/**
 * @brief   执行器动作任务
 * @param   none
 * @retval  none
 */
void Actuator_Execute(void)
{
    Actuator_TimeCnt++;

#if BEEP_ENABLE == _enable_
    if(Actuator_TimeCnt % BEEP_RUN_SPACE == 0)
    {

    }
#endif

#if FAN_ENABLE == _enable_
    if(Actuator_TimeCnt % FAN_RUN_SPACE == 0)
    {

    }
#endif

#if LED_MODULE_ENABLE == _enable_
    if(Actuator_TimeCnt % LED_MODULE_RUN_SPACE == 0)
    {

    }
#endif
#if JSQ_ENABLE == _enable_
    if(Actuator_TimeCnt % JSQ_RUN_SPACE == 0)
    {

    }
#endif

#if PTC_ENABLE == _enable_
    if(Actuator_TimeCnt % PTC_RUN_SPACE == 0)
    {

    }
#endif
#if TEC_ENABLE == _enable_
    if(Actuator_TimeCnt % TEC_RUN_SPACE == 0)
    {

    }
#endif

}
