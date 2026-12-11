#include "Extern_Task.h"
__IO uint32_t Extern_TimeCnt = 0;   /* 数据更新任务运行时间 单位为Extern_Task任务运行间隔；如运行间隔为1ms 单位则为1ms */

/**
 * @brief   扩展模块驱动初始化
 * @param   none
 * @retval  none
 */
void Extern_Init(void)
{

}
/**
 * @brief   扩展任务
 * @param   none
 * @retval  none
 */
void Extern_Execute(void)
{

    Extern_TimeCnt++;
}
