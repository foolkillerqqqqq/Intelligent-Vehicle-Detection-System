#include "key.h"
struct
{
    uint8_t key_single_flag;    //短按
    uint8_t key_double_flag;    //双击
    uint8_t key_long_flag;      //长按
    uint8_t key_state;          //按键状态
    uint8_t key_judge;          //用于消抖、判断
    uint8_t key_time;           //用于长按键的判定
    uint8_t double_time;        //用于双击间隔时间计时
    uint8_t double_scan_en;     //用于启动双击计数的标识
    uint8_t key_repeat_flag;    //持续按下标志
    uint8_t key_repeat_cnt;     //重复按下计数
}keys[4];


/**
 * @brief   KEY初始化 
 * @param   none
 * @retval  none
 */
void Key_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    // 开启按键对应GPIO时钟
    RCC_APB2PeriphClockCmd(KEY1_CLK | KEY2_CLK | KEY3_CLK | KEY4_CLK, ENABLE);

    // 初始化所有按键为上拉输入
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;  // 上拉输入
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    
    // 初始化 KEY1
    GPIO_InitStructure.GPIO_Pin = KEY1_PIN;
    GPIO_Init(KEY1_PORT, &GPIO_InitStructure);

    // 初始化 KEY2
    GPIO_InitStructure.GPIO_Pin = KEY2_PIN;
    GPIO_Init(KEY2_PORT, &GPIO_InitStructure);

    // 初始化 KEY3
    GPIO_InitStructure.GPIO_Pin = KEY3_PIN;
    GPIO_Init(KEY3_PORT, &GPIO_InitStructure);

    // 初始化 KEY4
    GPIO_InitStructure.GPIO_Pin = KEY4_PIN;
    GPIO_Init(KEY4_PORT, &GPIO_InitStructure);
}

/**
 * @brief   KEY扫描函数
 * @param   key_type 
 *  @note       SHORT_PRESS     获取短按结果
 *  @note       LONG_PRESS      获取长按结果
 *  @note       DOUBLE_PRESS    获取双击结果
 * @retval  key_value   ：   按下KEY的键值 KEY1_PRESS | KEY2_PRESS | KEY3_PRESS | KEY4_PRESS
 */
uint8_t Key_Scan(Key_PressType key_type)
{
    uint8_t key_value = 0;
    /* 1.短按按下 */
    if(key_type == SHORT_PRESS)
    {
        for(uint8_t i = 0; i < 4; i++)
        {
            if(keys[i].key_single_flag)
            {
                keys[i].key_single_flag = 0;
                switch(i)
                {
                    case 0:     // KEY1按下
                        key_value = KEY1_PRESS;
                        break;
                    case 1:     // KEY2按下
                        key_value = KEY2_PRESS;
                        break;
                    case 2:     // KEY3按下
                        key_value = KEY3_PRESS;
                        break;
                    case 3:     // KEY4按下
                        key_value = KEY4_PRESS;
                        break;
                }
                break;  /* 下次再来处理 - 防止按键标志被挤掉 */
            }
        }
    }
    /* 2.长按按下 */
    if(key_type == LONG_PRESS)
    {
        for(uint8_t i = 0; i < 4; i++)
        {
            if(keys[i].key_long_flag)
            {
                keys[i].key_long_flag = 0;
                switch(i)
                {
                    case 0:     // KEY1按下
                        key_value = KEY1_PRESS;
                        break;
                    case 1:     // KEY2按下
                        key_value = KEY2_PRESS;
                        break;
                    case 2:     // KEY3按下
                        key_value = KEY3_PRESS;
                        break;
                    case 3:     // KEY4按下
                        key_value = KEY4_PRESS;
                        break;
                }
                break;  /* 下次再来处理 - 防止按键标志被挤掉 */
            }
        }
    }
    /* 3.持续按下 */
    if(key_type == REPEAT_PRESS)
    {
        for(uint8_t i = 0; i < 4; i++)
        {
            if(keys[i].key_repeat_flag)
            {
                keys[i].key_repeat_flag = 0;
                switch(i)
                {
                    case 0:     // KEY1按下
                        key_value = KEY1_PRESS;
                        break;
                    case 1:     // KEY2按下
                        key_value = KEY2_PRESS;
                        break;
                    case 2:     // KEY3按下
                        key_value = KEY3_PRESS;
                        break;
                    case 3:     // KEY4按下
                        key_value = KEY4_PRESS;
                        break;
                }
                break;  /* 下次再来处理 - 防止按键标志被挤掉 */
            }
        }
    }
    return key_value;
}


/**
 * @brief   按键检测函数，需要实现调用周期为1ms，建议放在1ms的中断处理函数中
 * @param   none
 * @retval  none
 */
void Key_Tick(void)
{
    static uint8_t Tick_Count = 0;
    Tick_Count++;
    if(Tick_Count >= 10)
    {
        Tick_Count = 0;
        /* 1.读取引脚电平 */
        keys[0].key_state = GPIO_ReadInputDataBit(KEY1_PORT, KEY1_PIN);
        keys[1].key_state = GPIO_ReadInputDataBit(KEY2_PORT, KEY2_PIN);
        keys[2].key_state = GPIO_ReadInputDataBit(KEY3_PORT, KEY3_PIN);
        keys[3].key_state = GPIO_ReadInputDataBit(KEY4_PORT, KEY4_PIN);
        
        for(int i=0 ;i<4 ;i++){
        switch(keys[i].key_judge){
            case 0:
            {
                if(keys[i].double_scan_en){
                    keys[i].double_time++;
                    if(keys[i].double_time>=20){//单击触发
                        //keys[i].key_single_flag =1;
                        keys[i].double_time=0;
                        keys[i].double_scan_en = 0;//关闭双击判定
                        break;
                    }
                }
                if(keys[i].key_state == 0){
                    keys[i].key_judge = 1;
                }
                break;
            }
            case 1://消抖检测
            {
                if(keys[i].double_scan_en && (keys[i].key_state == 0) && (keys[i].double_time<30)){//双击触发
                    keys[i].double_time = 0;
                    keys[i].double_scan_en = 0;
                    keys[i].key_double_flag = 1;
                    keys[i].key_judge = 3;//等待按键松开
                    break;
                }
              
                if(keys[i].key_state == 0){//按键确定被按下：需要处理三种情况：按实现难易程度进行处理：先判断长按键->双击->单击
                    keys[i].key_time = 0;
                    keys[i].key_single_flag =1;
                    keys[i].key_judge = 2;
                }else{//按键抖动
                    keys[i].key_judge = 0;//重新检测
                }
                break;
            }
            case 2:
            {
                //长按键：每进入一次中断key_time++
                if(keys[i].key_state == 0){//按键仍被按住
                    keys[i].key_time++;
                    if(keys[i].key_time>=100){//长按触发 1s长按
                        keys[i].key_long_flag = 1;
                        keys[i].key_time = 0;
                        keys[i].key_judge = 3;//等待此按键松开
                        break;
                    }
                }else{//按键松开:判断是双击还是单击
                    //keys[i].key_single_flag =1;
                    //keys[i].double_scan_en = 1;//启动双击检测
                    keys[i].key_judge = 0;//重新检测
                }
              break;
            }
            case 3:
            {
                if(keys[i].key_state == 0)
                {
                    keys[i].key_repeat_cnt++;
                    if(keys[i].key_repeat_cnt >= 10)
                    {
                        keys[i].key_repeat_cnt = 0;
                        keys[i].key_repeat_flag = 1;
                    }
                }
                if(keys[i].key_state == 1){
                    keys[i].key_repeat_cnt = 0;
                    keys[i].key_judge = 0;//按键松开，重新检测
                }
            }
        }
        }
    }
}
