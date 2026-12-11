#include "Action_Task.h"
Action_Operations Action_Ctrl = {
    .Temp_Limit_Up = 35,      /* 温度上限 35, 25~45 */
    .Temp_Limit_Down = 10,    /* 温度下限 10, 5~20 */
    .Humi_Limit_Up = 70,      /* 湿度上限 70, 60~80 */
    .Humi_Limit_Down = 30,    /* 湿度下限 30, 20~50 */
    .MS1100_Limit = 40,       /* 甲醛阈值 40, 20~60 */
    .PM25_Limit = 120,        /* 灰尘阈值 120,80~200 */
    .CO2_Limit = 800,         /* 二氧化碳阈值 800, 600~1200  */
};

void Action_Key_Process(void);          /* 按键处理任务 */
void Action_Limit_Press(void);          /* 阈值检测 - 执行动作*/
void Action_Data_Press(void);           /* 监测数据 - 执行动作 */
void Action_OLED_Update(void);          /* OLED液晶显示界面更新 */
/**
 * @brief   动作任务：负责处理各个任务获取的数据 执行动作
 * @param   none
 * @retval  none
 */
void Action_Execute(void)
{
    Action_Ctrl.Run_TimeStamp++;
    /* 1.KEY处理 */
    Action_Ctrl.Key_ShortValue = Key_Scan(SHORT_PRESS);     /* 获取短按键值 */
    Action_Ctrl.Key_LongValue = Key_Scan(LONG_PRESS);       /* 获取长按键值 */
    Action_Ctrl.Key_RepeatValue = Key_Scan(REPEAT_PRESS);   /* 获取持续按下键值 */
    Action_Key_Process();                           /* 执行按键动作 */
    /* 2.OLED显示更新 MENU_UPDATE_SPACE时间更新一次，单位为taskScheduler.Action_Task.eventSpace时间间隔 */
    if(Action_Ctrl.Run_TimeStamp % MENU_UPDATE_SPACE == 0)  
    {
        Action_OLED_Update();
    }
    /* 3.阈值检测 - 动作执行 */
    if(Action_Ctrl.Limit_Flag == false){
        if(Action_Ctrl.Run_TimeStamp > 2000){
            Action_Ctrl.Limit_Flag = true;
        }
    }
    else
    {
        Action_Limit_Press();
    }
    /* 4.数据检测 - 动作执行 */
    Action_Data_Press();
}

/**
 * @brief   按键处理任务：切换菜单页/设置阈值/操控执行器/......
 * @param   none
 * @retval  none
 */
void Action_Key_Process(void)
{
    /* 1.短按处理 */
    if(Action_Ctrl.Key_ShortValue == KEY1_PRESS)         /* KEY1：切换菜单页 */
    {
        if(Action_Ctrl.Menu_Page < MENU_PAGE_NUM)
        {
            Action_Ctrl.Menu_Page++;
        }
        else
        {
            Action_Ctrl.Menu_Page = MENU_MAIN_PAGE; /* 返回首页 */
        }
        Action_Ctrl.Data_SelectIndex = 0;           /* 数据界面显示索引 */
        Action_Ctrl.Para_SelectIndex = 0;           /* 参数设置选择索引 */
        Action_Ctrl.Ctrl_SelectIndex = 0;           /* 设备控制选择索引 */
    }
    else if(Action_Ctrl.Key_ShortValue == KEY2_PRESS)   /* 按键二按下 */
    {
        if(Action_Ctrl.Menu_Page == MENU_MAIN_PAGE)
        {
            if(Action_Ctrl.Shake_Flag)
            {
                Action_Ctrl.Shake_Flag = 0;
            }
        }
        else if(Action_Ctrl.Menu_Page == MENU_PAGE_ONE)
        {
            if(Action_Ctrl.Para_SelectIndex == 0)
            {
                if(Action_Ctrl.Temp_Limit_Up < 45)
                {
                    Action_Ctrl.Temp_Limit_Up++;
                }
            }
            else if(Action_Ctrl.Para_SelectIndex == 1)
            {
                if(Action_Ctrl.Temp_Limit_Down < 20)
                {
                    Action_Ctrl.Temp_Limit_Down++;
                }
            }
            else if(Action_Ctrl.Para_SelectIndex == 2)
            {
                if(Action_Ctrl.Humi_Limit_Up < 80)
                {
                    Action_Ctrl.Humi_Limit_Up++;
                }
            }
            else if(Action_Ctrl.Para_SelectIndex == 3)
            {
                if(Action_Ctrl.Humi_Limit_Down < 50)
                {
                    Action_Ctrl.Humi_Limit_Down++;
                }
            }
            else if(Action_Ctrl.Para_SelectIndex == 4)
            {
                if(Action_Ctrl.MS1100_Limit < 60)
                {
                    Action_Ctrl.MS1100_Limit++;
                }
            }
            else if(Action_Ctrl.Para_SelectIndex == 5)
            {
                if(Action_Ctrl.PM25_Limit < 200)
                {
                    Action_Ctrl.PM25_Limit+=5;
                }
            }
            else if(Action_Ctrl.Para_SelectIndex == 6)
            {
                if(Action_Ctrl.CO2_Limit < 1200)
                {
                    Action_Ctrl.CO2_Limit+=50;
                }
            }
            
        }
        else if(Action_Ctrl.Menu_Page == MENU_PAGE_TWO)
        {
            if(Action_Ctrl.Ctrl_SelectIndex == 0)       /* 工作模式 */
            {
                Action_Ctrl.Work_Mode = !Action_Ctrl.Work_Mode;
            }
            else if(Action_Ctrl.Ctrl_SelectIndex == 1)   /* 安防 */
            {
                Action_Ctrl.Safety_Mode = !Action_Ctrl.Safety_Mode;
                Action_Ctrl.Shake_Flag = 0;
            }
            else if(Action_Ctrl.Ctrl_SelectIndex == 2)   /* 消毒 */
            {
                if(LEDM_Ctrler.RunState())
                {
                    LEDM_Ctrler.Stop();
                }
                else
                {
                    LEDM_Ctrler.Start();
                }
            }
            else if(Action_Ctrl.Ctrl_SelectIndex == 3)   /* 通风 */
            {
                if(FAN_Ctrler.RunState())
                {
                    FAN_Ctrler.Stop();
                }
                else
                {
                    FAN_Ctrler.Start();
                }
            }
            else if(Action_Ctrl.Ctrl_SelectIndex == 4)   /* 加湿 */
            {
                if(JSQ_Ctrler.RunState())
                {
                    JSQ_Ctrler.Stop();
                }
                else
                {
                    JSQ_Ctrler.Start();
                }
            }
            else if(Action_Ctrl.Ctrl_SelectIndex == 5)   /* 加热 */
            {
                if(PTC_Ctrler.RunState())
                {
                    PTC_Ctrler.Stop();
                }
                else
                {
                    PTC_Ctrler.Start();
                }
            }
            else if(Action_Ctrl.Ctrl_SelectIndex == 6)   /* 制冷 */
            {
                if(TEC_Ctrler.RunState())
                {
                    TEC_Ctrler.Stop();
                }
                else
                {
                    TEC_Ctrler.Start();
                }
            }
        }
    }
    else if(Action_Ctrl.Key_ShortValue == KEY3_PRESS)   /* 按键三按下 */
    {
        if(Action_Ctrl.Menu_Page == MENU_PAGE_ONE)
        {
            if(Action_Ctrl.Para_SelectIndex == 0)
            {
                if(Action_Ctrl.Temp_Limit_Up > 25)
                {
                    Action_Ctrl.Temp_Limit_Up--;
                }
            }
            else if(Action_Ctrl.Para_SelectIndex == 1)
            {
                if(Action_Ctrl.Temp_Limit_Down > 5)
                {
                    Action_Ctrl.Temp_Limit_Down--;
                }
            }
            else if(Action_Ctrl.Para_SelectIndex == 2)
            {
                if(Action_Ctrl.Humi_Limit_Up > 60)
                {
                    Action_Ctrl.Humi_Limit_Up--;
                }
            }
            else if(Action_Ctrl.Para_SelectIndex == 3)
            {
                if(Action_Ctrl.Humi_Limit_Down > 20)
                {
                    Action_Ctrl.Humi_Limit_Down--;
                }
            }
            else if(Action_Ctrl.Para_SelectIndex == 4)
            {
                if(Action_Ctrl.MS1100_Limit > 20)
                {
                    Action_Ctrl.MS1100_Limit--;
                }
            }
            else if(Action_Ctrl.Para_SelectIndex == 5)
            {
                if(Action_Ctrl.PM25_Limit > 80)
                {
                    Action_Ctrl.PM25_Limit-=5;
                }
            }
            else if(Action_Ctrl.Para_SelectIndex == 6)
            {
                if(Action_Ctrl.CO2_Limit > 600)
                {
                    Action_Ctrl.CO2_Limit-=50;
                }
            }
            
        }
    }
    else if(Action_Ctrl.Key_ShortValue == KEY4_PRESS)
    {
        if(Action_Ctrl.Menu_Page == MENU_MAIN_PAGE)
        {
            if(Action_Ctrl.Data_SelectIndex < 1)
            {
                Action_Ctrl.Data_SelectIndex++;
            }
            else
            {
                Action_Ctrl.Data_SelectIndex = 0;
            }
        }
        else if(Action_Ctrl.Menu_Page == MENU_PAGE_ONE)
        {
            if(Action_Ctrl.Para_SelectIndex < 6)
            {
                Action_Ctrl.Para_SelectIndex++;
            }
            else
            {
                Action_Ctrl.Para_SelectIndex = 0;
            }
        }
        else if(Action_Ctrl.Menu_Page == MENU_PAGE_TWO)
        {
            if(Action_Ctrl.Ctrl_SelectIndex < 6)
            {
                Action_Ctrl.Ctrl_SelectIndex++;
            }
            else
            {
                Action_Ctrl.Ctrl_SelectIndex = 0;
            }
        }
    }

}
/**
 * @brief   显示指定星期
 * @param   none
 * @retval  none
 */
void OLED_WeekDispaly(void)
{
    OLED_Printf(0,48,OLED_8X16,"星期");
    switch(MyRTC_Time[6])
    {
        case 0x01:
            OLED_Printf(32,48,OLED_8X16,"一");
            break;
        case 0x02:
            OLED_Printf(32,48,OLED_8X16,"二");
            break;
        case 0x03:
            OLED_Printf(32,48,OLED_8X16,"三");
            break;
        case 0x04:
            OLED_Printf(32,48,OLED_8X16,"四");
            break;
        case 0x05:
            OLED_Printf(32,48,OLED_8X16,"五");
            break;
        case 0x06:
            OLED_Printf(32,48,OLED_8X16,"六");
            break;
        case 0x00:
            OLED_Printf(32,48,OLED_8X16,"日");
            break;
        default:
            OLED_Printf(32,48,OLED_8X16,"一");
            break;
    }
}
/**
 * @brief   OLED液晶显示界面更新：数据显示/阈值显示/执行器状态/......
 * @param   none
 * @retval  none
 */
void Action_OLED_Update(void)
{
    OLED_Clear();
    /* 这里填充显示数据.... */
    switch((Memu_Items)Action_Ctrl.Menu_Page)
    {
        case MENU_MAIN_PAGE:{       /* OLED液晶屏显示首页 */
            if(Action_Ctrl.Data_SelectIndex == 0)
            {
                OLED_Printf(0, 0, OLED_8X16, "模式:%s %s%s%s", Action_Ctrl.Work_Mode ? "自动":"手动", 
                    (BodyHw_State && Action_Ctrl.Safety_Mode)?"!":" ",Action_Ctrl.Safety_Mode ? "安防":"    ", Action_Ctrl.Shake_Flag ? "!":" ");
                OLED_Printf(0, 16,OLED_8X16, "温度:%02d%s湿度:%02d%s", DHT11_Data.temp_int, 
                    DHT11_Data.temp_int > Action_Ctrl.Temp_Limit_Up ? "H":(DHT11_Data.temp_int < Action_Ctrl.Temp_Limit_Down?"L":" "),
                    DHT11_Data.humi_int, 
                    DHT11_Data.humi_int > Action_Ctrl.Humi_Limit_Up ?"H":(DHT11_Data.humi_int < Action_Ctrl.Humi_Limit_Down?"L":" "));
                OLED_Printf(10,32,OLED_8X16, "%d年%02d月%02d日",MyRTC_Time[0],MyRTC_Time[1],
                    MyRTC_Time[2]);
                OLED_WeekDispaly();
                OLED_Printf(64,48,OLED_8X16, "%02d:%02d:%02d",MyRTC_Time[3],MyRTC_Time[4],
                MyRTC_Time[5]);
            }
            else
            {
                OLED_Printf(0, 0, OLED_8X16, "二氧化碳:%04d %s", JW01_Value, JW01_Value > Action_Ctrl.CO2_Limit ? "H":" ");
                OLED_Printf(0, 16,OLED_8X16, "甲醛浓度:%04.1f %s", MS1100_Value, MS1100_Value > Action_Ctrl.MS1100_Limit ? "H":" ");
                OLED_Printf(0, 32,OLED_8X16, "灰尘浓度:%03d %s", PM25_Value, PM25_Value > Action_Ctrl.PM25_Limit ? "H":" ");
                OLED_Printf(0, 48,OLED_8X16, "人体:%s    %s", BodyHw_State?"有":"无", SW420_Flag?"震动":"正常");
            }
        }
            break;
        case MENU_PAGE_ONE:{       /* OLED液晶屏显示第一页 */
            if(Action_Ctrl.Para_SelectIndex < 3)
            {
                OLED_Printf(32, 0, OLED_8X16, "阈值设置");
                OLED_Printf(0, 16 + (Action_Ctrl.Para_SelectIndex % 3) * 16, OLED_8X16, "*");
                OLED_Printf(8, 16, OLED_8X16, "温度上限:%02d", Action_Ctrl.Temp_Limit_Up);
                OLED_Printf(8, 32, OLED_8X16, "温度下限:%02d", Action_Ctrl.Temp_Limit_Down);
                OLED_Printf(8, 48, OLED_8X16, "湿度上限:%02d", Action_Ctrl.Humi_Limit_Up);
            }
            else
            {
                OLED_Printf(8, 0,  OLED_8X16, "湿度下限:%02d", Action_Ctrl.Humi_Limit_Down);
                OLED_Printf(8, 16, OLED_8X16, "甲醛阈值:%02d", Action_Ctrl.MS1100_Limit);
                OLED_Printf(8, 32, OLED_8X16, "灰尘阈值:%03d", Action_Ctrl.PM25_Limit);
                OLED_Printf(8, 48, OLED_8X16, "二氧化碳:%d", Action_Ctrl.CO2_Limit);
                if(Action_Ctrl.Para_SelectIndex == 3)
                {
                    OLED_Printf(0, 0,  OLED_8X16, "*");
                }
                else if(Action_Ctrl.Para_SelectIndex == 4)
                {
                    OLED_Printf(0, 16, OLED_8X16, "*");
                }
                else if(Action_Ctrl.Para_SelectIndex == 5)
                {
                    OLED_Printf(0, 32, OLED_8X16, "*");
                }
                else if(Action_Ctrl.Para_SelectIndex == 6)
                {
                    OLED_Printf(0, 48, OLED_8X16, "*");
                }
            }
            
        }
            break;
        case MENU_PAGE_TWO:{       /* OLED液晶屏显示第二页 */
            if(Action_Ctrl.Ctrl_SelectIndex < 3)
            {
                OLED_Printf(32, 0, OLED_8X16, "设备控制");
                OLED_Printf(0, 16 + (Action_Ctrl.Ctrl_SelectIndex % 3) * 16, OLED_8X16, "*");
                OLED_Printf(8, 16, OLED_8X16, "工作模式:%s", Action_Ctrl.Work_Mode ? "自动":"手动");
                OLED_Printf(8, 32, OLED_8X16, "安防控制:%s", Action_Ctrl.Safety_Mode ? "开启":"关闭");
                OLED_Printf(8, 48, OLED_8X16, "消毒控制:%s", LEDM_Ctrler.RunState()?"开启":"关闭");
            }
            else
            {
                OLED_Printf(8, 0,  OLED_8X16, "通风控制:%s", FAN_Ctrler.RunState()?"开启":"关闭");
                OLED_Printf(8, 16, OLED_8X16, "加湿控制:%s", JSQ_Ctrler.RunState()?"开启":"关闭");
                OLED_Printf(8, 32, OLED_8X16, "加热控制:%s", PTC_Ctrler.RunState()?"开启":"关闭");
                OLED_Printf(8, 48, OLED_8X16, "制冷控制:%s", TEC_Ctrler.RunState()?"开启":"关闭");
                if(Action_Ctrl.Ctrl_SelectIndex == 3)
                {
                    OLED_Printf(0, 0,  OLED_8X16, "*");
                }
                else if(Action_Ctrl.Ctrl_SelectIndex == 4)
                {
                    OLED_Printf(0, 16, OLED_8X16, "*");
                }
                else if(Action_Ctrl.Ctrl_SelectIndex == 5)
                {
                    OLED_Printf(0, 32, OLED_8X16, "*");
                }
                else if(Action_Ctrl.Ctrl_SelectIndex == 6)
                {
                    OLED_Printf(0, 48, OLED_8X16, "*");
                }
            }
        }
            break;
        case MENU_PAGE_THREE:{     /* OLED液晶屏显示第三页 */
            
        }
            break;
        default:
            break;
    }
    OLED_Update();
}

/**
 * @brief   监测数据，执行动作
 * @param   none
 * @retval  none
 */
void Action_Data_Press(void)
{
    
}
/**
 * @brief   阈值检测，执行动作
 * @param   none
 * @retval  none
 */
void Action_Limit_Press(void)
{
    
    /* 报警标记 */
    if(MS1100_Value > Action_Ctrl.MS1100_Limit) /* 甲醛超限 */
    {
        Action_Ctrl.Alarm_State |= 0x01;
    }
    else
    {
        Action_Ctrl.Alarm_State &= ~0x01;
    }
    if(PM25_Value > Action_Ctrl.PM25_Limit) /* 灰尘超限 */
    {
        Action_Ctrl.Alarm_State |= (0x01 << 1);
    }
    else
    {
        Action_Ctrl.Alarm_State &= ~(0x01 << 1);
    }
    if(JW01_Value > Action_Ctrl.CO2_Limit)  /* 二氧化碳超限 */
    {
        Action_Ctrl.Alarm_State |= (0x01 << 2);
    }
    else
    {
        Action_Ctrl.Alarm_State &= ~(0x01 << 2);
    }
    if(Action_Ctrl.Shake_Flag)  /* 安防模式下检测到异常震动 */
    {
        Action_Ctrl.Alarm_State |= (0x01 << 3);
    }
    else
    {
        Action_Ctrl.Alarm_State &= ~(0x01 << 3);
    }
    if(BodyHw_State && Action_Ctrl.Safety_Mode)  /* 安防模式下检测到人体 */
    {
        Action_Ctrl.Alarm_State |= (0x01 << 4);
    }
    else
    {
        Action_Ctrl.Alarm_State &= ~(0x01 << 4);
    }
    /* 自动模式 */
    if(Action_Ctrl.Work_Mode)
    {
        /* 1.风扇控制 */
        if(MS1100_Value > Action_Ctrl.MS1100_Limit
            || PM25_Value  > Action_Ctrl.PM25_Limit || JW01_Value > Action_Ctrl.CO2_Limit 
            || DHT11_Data.humi_int > Action_Ctrl.Humi_Limit_Up)
        {
            FAN_Ctrler.Start();
        }
        else
        {
            FAN_Ctrler.Stop();
        }
        /* 2.加湿控制 */
        if(DHT11_Data.humi_int < Action_Ctrl.Humi_Limit_Down)
        {
            JSQ_Ctrler.Start();
        }
        else
        {
            JSQ_Ctrler.Stop();
        }
        /* 3.加热控制 */
        if(DHT11_Data.temp_int < Action_Ctrl.Temp_Limit_Down)
        {
            PTC_Ctrler.Start();
        }
        else
        {
            PTC_Ctrler.Stop();
        }
        /* 4.制冷控制 */
        if(DHT11_Data.temp_int > Action_Ctrl.Temp_Limit_Up)
        {
            TEC_Ctrler.Start();
        }
        else
        {
            TEC_Ctrler.Stop();
        }
    }
    /* 安防模式 */
    if(Action_Ctrl.Safety_Mode == 1)
    {
        if(SW420_Flag)
        {
            Action_Ctrl.Filter_Cnt++;
            if(Action_Ctrl.Filter_Cnt >= 25)
            {
                Action_Ctrl.Filter_Cnt = 0;
                Action_Ctrl.Shake_Flag = 1; /* 标记异常震动 */
            }
        }
        else
        {
            Action_Ctrl.Filter_Cnt = 0;
        }
    }
}

#if WIFI_ENABLE
void Onenet_SetPacket(void)
{
    Wifi_Handler.Tx_Length = 0;
    /* 1.添加数据头 */
    Wifi_Handler.Tx_Length += snprintf((char*)Wifi_Handler.Tx_Buff + Wifi_Handler.Tx_Length,
                                    WIFI_USART_TXBUFF_MAX - Wifi_Handler.Tx_Length,
                                    "{\"id\":\"123\",\"params\":{");
    /* 2.添加上报属性 */
    /* 2.1 Bool类型上传 */
    Wifi_Handler.Tx_Length += snprintf((char*)Wifi_Handler.Tx_Buff + Wifi_Handler.Tx_Length,
                                    WIFI_USART_TXBUFF_MAX - Wifi_Handler.Tx_Length,
                                    "\"Work_Mode\":{\"value\":%s},",Action_Ctrl.Work_Mode ? "true":"false");/* 工作模式 */
    Wifi_Handler.Tx_Length += snprintf((char*)Wifi_Handler.Tx_Buff + Wifi_Handler.Tx_Length,
                                    WIFI_USART_TXBUFF_MAX - Wifi_Handler.Tx_Length,
                                    "\"Invade_State\":{\"value\":%s},",Action_Ctrl.Safety_Mode ? "true":"false");/* 安防控制 */
    Wifi_Handler.Tx_Length += snprintf((char*)Wifi_Handler.Tx_Buff + Wifi_Handler.Tx_Length,
                                    WIFI_USART_TXBUFF_MAX - Wifi_Handler.Tx_Length,
                                    "\"Fan_Ctrl\":{\"value\":%s},",FAN_Ctrler.RunState() ? "true":"false"); /* 通风控制 */
    Wifi_Handler.Tx_Length += snprintf((char*)Wifi_Handler.Tx_Buff + Wifi_Handler.Tx_Length,
                                    WIFI_USART_TXBUFF_MAX - Wifi_Handler.Tx_Length,
                                    "\"PTC_Ctrl\":{\"value\":%s},",PTC_Ctrler.RunState() ? "true":"false");  /* 加热控制 */

    Wifi_Handler.Tx_Length += snprintf((char*)Wifi_Handler.Tx_Buff + Wifi_Handler.Tx_Length,
                                    WIFI_USART_TXBUFF_MAX - Wifi_Handler.Tx_Length,
                                    "\"Led_State\":{\"value\":%s},",LEDM_Ctrler.RunState() ? "true":"false");/* 消毒控制 */
    Wifi_Handler.Tx_Length += snprintf((char*)Wifi_Handler.Tx_Buff + Wifi_Handler.Tx_Length,
                                    WIFI_USART_TXBUFF_MAX - Wifi_Handler.Tx_Length,
                                    "\"Jsq_Ctrl\":{\"value\":%s},",JSQ_Ctrler.RunState() ? "true":"false");  /* 加湿控制 */
    Wifi_Handler.Tx_Length += snprintf((char*)Wifi_Handler.Tx_Buff + Wifi_Handler.Tx_Length,
                                    WIFI_USART_TXBUFF_MAX - Wifi_Handler.Tx_Length,
                                    "\"Tec_Ctrl\":{\"value\":%s},",TEC_Ctrler.RunState() ? "true":"false");  /* 制冷控制 */
    
    Wifi_Handler.Tx_Length += snprintf((char*)Wifi_Handler.Tx_Buff + Wifi_Handler.Tx_Length,
                                    WIFI_USART_TXBUFF_MAX - Wifi_Handler.Tx_Length,
                                    "\"Human_State\":{\"value\":%d},",BodyHw_State);    /* 人体检测 */
    Wifi_Handler.Tx_Length += snprintf((char*)Wifi_Handler.Tx_Buff + Wifi_Handler.Tx_Length,
                                    WIFI_USART_TXBUFF_MAX - Wifi_Handler.Tx_Length,
                                    "\"Alarm_State\":{\"value\":%d},",Action_Ctrl.Alarm_State);/* 报警状态 */
    Wifi_Handler.Tx_Length += snprintf((char*)Wifi_Handler.Tx_Buff + Wifi_Handler.Tx_Length,
                                    WIFI_USART_TXBUFF_MAX - Wifi_Handler.Tx_Length,
                                    "\"Temp\":{\"value\":%d},",DHT11_Data.temp_int);    /* 温度 */
    Wifi_Handler.Tx_Length += snprintf((char*)Wifi_Handler.Tx_Buff + Wifi_Handler.Tx_Length,
                                    WIFI_USART_TXBUFF_MAX - Wifi_Handler.Tx_Length,
                                    "\"PM25_Value\":{\"value\":%d},",PM25_Value);       /* 灰尘浓度 */
    Wifi_Handler.Tx_Length += snprintf((char*)Wifi_Handler.Tx_Buff + Wifi_Handler.Tx_Length,
                                    WIFI_USART_TXBUFF_MAX - Wifi_Handler.Tx_Length,
                                    "\"Co2_Value\":{\"value\":%d},",JW01_Value);        /* 二氧化碳浓度 */
    Wifi_Handler.Tx_Length += snprintf((char*)Wifi_Handler.Tx_Buff + Wifi_Handler.Tx_Length,
                                    WIFI_USART_TXBUFF_MAX - Wifi_Handler.Tx_Length,
                                    "\"MS1100_Value\":{\"value\":%.1f},",MS1100_Value); /* 甲醛浓度 */
    Wifi_Handler.Tx_Length += snprintf((char*)Wifi_Handler.Tx_Buff + Wifi_Handler.Tx_Length,
                                    WIFI_USART_TXBUFF_MAX - Wifi_Handler.Tx_Length,
                                    "\"Humi\":{\"value\":%d}",DHT11_Data.humi_int);     /* 湿度 */

    /* 3.添加数据尾 */
    Wifi_Handler.Tx_Length += snprintf((char*)Wifi_Handler.Tx_Buff + Wifi_Handler.Tx_Length,
                                    WIFI_USART_TXBUFF_MAX - Wifi_Handler.Tx_Length,
                                    "}}\r\n\r\n");
}
#endif
