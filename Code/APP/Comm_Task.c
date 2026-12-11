#include "Comm_Task.h"
__IO uint32_t Comm_TimeCnt = 0; 
//数据处理函数
#if WIFI_ENABLE  ==  _enable_
    WIFI_Operations WIFI_Ctrler = {
        .Temp_Limit_Up = 30,
        .Humi_Limit_Down = 60
    };
//处理Onenet下发的控制命令

    __weak void WIFI_DataProcess(void)
    {
        if(WIFI_Ctrler.Update_Flag == 1)
        {
            WIFI_Ctrler.Update_Flag = 0;    /* 清空标志 允许接收新的数据帧 */
            /* 灯光控制 */
            if(WIFI_Ctrler.Led_State_Flag == 1)
            {
                WIFI_Ctrler.Led_State_Flag = 0;
                if(WIFI_Ctrler.Led_State)
                {
                    //LED_ON();
                }
                else
                {
                    //LED_OFF();
                }
            }
            /* 风扇控制 */
            if(WIFI_Ctrler.Fan_State_Flag == 1)
            {
                WIFI_Ctrler.Fan_State_Flag = 0;
                //WIFI_Ctrler.Fan_State;
            }
            /* 加湿器控制 */
            if(WIFI_Ctrler.Humidifier_State_Flag == 1)
            {
                WIFI_Ctrler.Humidifier_State_Flag = 0;
                //WIFI_Ctrler.Humidifier_State;
            }
            //.............
        }
    }

//设置发送到Onenet云平台的数据

    __weak void Onenet_SetPacket(void)  
    {
        char text[48];
        //准备数据 
        char Place[] = "hello world";
        
        memset(text, 0, sizeof(text));
        sprintf(text, "\\\"Temp\\\":{\\\"value\\\":%d}\\,", 25);
        strcat((char*)Wifi_Handler.Tx_Buff,text);
        
        memset(text, 0, sizeof(text));
        sprintf(text, "\\\"Humi\\\":{\\\"value\\\":%d}\\,", 88);
        strcat((char*)Wifi_Handler.Tx_Buff,text);
        
        memset(text, 0, sizeof(text));
        sprintf(text, "\\\"Place\\\":{\\\"value\\\":\\\"%s\\\"}",Place);
        strcat((char*)Wifi_Handler.Tx_Buff,text);
    }
#endif

//数据处理函数结束 

//通信接口初始化

void Comm_Init(void)
{
#if WIFI_ENABLE  ==  _enable_
    WIFI_UARTInit();
    uint8_t Key_Value;
    while(1)
    {
        WIFI_Init();
        if(Wifi_Handler.Error_Code.Bytes == 0x00)
        {
            OLED_Clear();
            OLED_Printf(0,0,OLED_8X16,"WIFI_Init_Success");
            OLED_Update();
            delay_ms(1000);
            break;
        }
        else
        {
            OLED_Clear();
            OLED_Printf(0,0,OLED_8X16,"WIFI_Init_Failed");
            OLED_Printf(0,16,OLED_8X16,"KEY1 Retry");
            OLED_Printf(0,32,OLED_8X16,"KEY2 Run Main");
            OLED_Update();
            while(1)
            {
                Key_Value = Key_Scan(SHORT_PRESS);
                if(Key_Value == KEY1_PRESS)
                {
                    break;
                }
                else if(Key_Value == KEY2_PRESS)
                {
                    goto wifi_init_over;
                }
                
            }
        }
    }
    wifi_init_over:{
        
    }
#endif

}
//通信任务
void Comm_Execute(void)
{
    Comm_TimeCnt++;

#if WIFI_ENABLE  ==  _enable_
    if(Comm_TimeCnt % WIFI_RUN_SPACE == 0 || Wifi_Handler.Update_Property)
    {
        //多模型上传示例 
        static uint8_t WIFI_RunTime = 0;
        WIFI_RunTime++;
        if(WIFI_RunTime >= 30 || Wifi_Handler.Update_Property)    //3s上传一次数据
        {
            WIFI_RunTime = 0;
            Wifi_Handler.Update_Property = 0;
            if(Wifi_Handler.Connect.Bits.Onenet_Connect == true)    //检查是否连接到Onenet服务器 
            {
                WIFI_Publish_Property(Onenet_SetPacket);
            }
        } 
    }
#endif

}
