#include "air780ep.h"
#include "Action_Task.h"
#include "cJSON.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <stdbool.h>
/* AIR780EP驱动 */
#if AIR780EP_NETWORK_START_STATE
AIR780EP_Handler Air780ep_Handler = {0};    /* 定义AIR780EP控制器 */
/**
 * @brief   AIR780EP串口初始化
 * @param   none
 * @retval  none
 */
void AIR780EP_UARTInit(void)
{
    GPIO_InitTypeDef GPIO_InitStruct;
    USART_InitTypeDef USART_InitStruct;
    NVIC_InitTypeDef NVIC_InitStruct;
    /* 1.1 使能时钟 */
    RCC_APB2PeriphClockCmd(AIR780EP_GPIO_CLK, ENABLE);
    if (AIR780EP_USARTx == 1)
        RCC_APB2PeriphClockCmd(AIR780EP_USART_CLK, ENABLE);
    else
        RCC_APB1PeriphClockCmd(AIR780EP_USART_CLK, ENABLE);
    /* 1.2 配置GPIO */
    GPIO_InitStruct.GPIO_Pin = AIR780EP_GPIO_TX_PIN;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(AIR780EP_GPIO_TX_PORT, &GPIO_InitStruct);

    GPIO_InitStruct.GPIO_Pin = AIR780EP_GPIO_RX_PIN;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(AIR780EP_GPIO_RX_PORT, &GPIO_InitStruct);

    /* 1.3 配置USART */
    USART_InitStruct.USART_BaudRate = 115200;
    USART_InitStruct.USART_WordLength = USART_WordLength_8b;
    USART_InitStruct.USART_StopBits = USART_StopBits_1;
    USART_InitStruct.USART_Parity = USART_Parity_No;
    USART_InitStruct.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStruct.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;
    USART_Init(AIR780EP_USART_UX, &USART_InitStruct);

    /* 1.4 配置中断 */
    USART_ITConfig(AIR780EP_USART_UX, USART_IT_RXNE, ENABLE);
    USART_ITConfig(AIR780EP_USART_UX, USART_IT_IDLE, ENABLE);
    
    NVIC_InitStruct.NVIC_IRQChannel = AIR780EP_USART_IRQn;
    NVIC_InitStruct.NVIC_IRQChannelPreemptionPriority = 0;  /* 注：抢占优先级需要设置为最高，防止USB中断打断数据接收 */
    NVIC_InitStruct.NVIC_IRQChannelSubPriority = 0;
    NVIC_InitStruct.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStruct);
    /* 1.5 使能USART */
    USART_Cmd(AIR780EP_USART_UX, ENABLE);
}
/**
 * @brief   AIR780EP模块初始化 连接结果通过USB发送到USB主机设备
 *  @note   1.初始化底层通信接口（USART1/2/3） 
 *          2.等待网络连接成功
 * @param   none
 * @retval  none
 */
void AIR780EP_Init(void)
{
    uint8_t Response = 0;
    /* 1.底层串口通信初始化 */
    AIR780EP_UARTInit();    
    /* 2.等待网络连接成功 */
    OLED_Clear();
    OLED_Printf(0,0,OLED_8X16,"network connect....");
    OLED_Update();
    while(!Response)
    {
        Response = AIR780EP_SendCommand("config,get,netstatus,1\r\n","ok,1",1,500);
    }
    OLED_Clear();
    OLED_Printf(0,0,OLED_8X16,"network connect ok");
    OLED_Update();
    delay_ms(500);
}
/**
 * @brief   AIR780EP中断回调函数 用于接收数据
 * @param   none
 * @retval  noen
 */
void AIR780EP_USART_IRQHandler(void)
{
    /* 处理接收中断 */
    if (USART_GetITStatus(AIR780EP_USART_UX, USART_IT_RXNE) != RESET)
    {
        /* 将接收到的数据存入AIR780EP数据接收缓冲区 */
        Air780ep_Handler.Rx_Buff[Air780ep_Handler.Rx_Length++] = USART_ReceiveData(AIR780EP_USART_UX);
        if(Air780ep_Handler.Rx_Length >= AIR780EP_USART_RXBUFF_MAX)
        {
            Air780ep_Handler.Rx_Length = 0;
        }
        if(Air780ep_Handler.Rx_Length >= 2 && (Air780ep_Handler.Rx_Buff[Air780ep_Handler.Rx_Length-2] == '\r' && Air780ep_Handler.Rx_Buff[Air780ep_Handler.Rx_Length-1] == '\n'))
        {
            
        }
    }
    /* 处理溢出错误 */
    if (USART_GetFlagStatus(AIR780EP_USART_UX, USART_FLAG_ORE) != RESET)
    {
        (void)USART_ReceiveData(AIR780EP_USART_UX);
    }
    /* 处理空闲中断 */
    if(USART_GetITStatus(AIR780EP_USART_UX, USART_IT_IDLE))
    {
        (void)AIR780EP_USART_UX->DR;        /* 清除空闲中断标志 */
        Air780ep_Handler.Rx_DataFlag = 1;   /* 标记数据接收完成 */
        
        /* 解析接收的ONENET控制指令 */
        if(AIR780EP_GetOnenetCommand() == AIR780EP_OK)
        {
            AIR780EP_ProcessOnenetCommand();    /* 响应Onenet 解析命令 */
            
            /* 发送Onenet命令响应 */
            Air780ep_Handler.Response_Flag = 1;
            Air780ep_Handler.Update_Property = 1;   /* 立即进行一次物模型数据更新 */
        }
        
        Air780ep_Handler.Rx_Length = 0;     /* 置位接收指针 */
    }
}
/**
 * @brief   清空AIR780EP接收数据缓冲区 置位接收长度
 * @param   none
 * @retval  none
 */
void AIR780EP_ClearRxBuffer(void)
{
    memset(Air780ep_Handler.Rx_Buff, 0, sizeof(Air780ep_Handler.Rx_Buff));
    Air780ep_Handler.Rx_Length = 0;
}
/**
 * @brief   向AIR780EP模块发送一字节
 * @param   byte    :    要发送的数据
 * @retval  none
 */
void AIR780EP_SendByte(uint8_t byte)
{
    USART_SendData(AIR780EP_USART_UX, byte);
    while(USART_GetFlagStatus(AIR780EP_USART_UX, USART_FLAG_TXE) == RESET); /* 等待数据发送完成 */
}
/**
 * @brief   向AIR780EP模块发送字符串
 * @param   str ：字符串数组
 * @retval  none
 */
void AIR780EP_SendString(char *str)
{
    while(*str != '\0')
    {
        AIR780EP_SendByte(*str++);
    }
}
/**
 * @brief   等待数据接收完成 本函数需要间隔2~10ms再次调用
 * @param   none
 * @retval  
 *  @note   AIR780EP_REV_WAIT    :   正在等待数据接收
 *          AIR780EP_REV_OK      :   数据接收完成
 */
uint8_t AIR780EP_WaitReceive(void)
{
    static uint32_t Rx_cntPre = 0;
    if(Air780ep_Handler.Rx_Length == 0)         /* 正在等待接收 */
        return AIR780EP_REV_WAIT;
    if(Air780ep_Handler.Rx_Length == Rx_cntPre) /* 本次值和上次值相同 数据接收完毕 */
    {
        Air780ep_Handler.Rx_Length = 0;
        return AIR780EP_REV_OK;
    }
    Rx_cntPre = Air780ep_Handler.Rx_Length;     /* 记录上次接收值 */
    return AIR780EP_REV_WAIT;
}
/**
 * @brief   检测是否收到Onenet下发下来的控制命令
 * @param   none
 * @retval  AIR780EP_OK : 收到控制命令 AIR780EP_FALSE : 没有收到控制命令
 */
uint8_t AIR780EP_GetOnenetCommand(void)
{
    if(strstr((char*)Air780ep_Handler.Rx_Buff, AIR780EP_ONENET_REVEIVE_SET_TOPIC) != NULL)
        return AIR780EP_OK;
    return AIR780EP_FALSE;
}

/**
 * @brief   收到Onenet下发的控制命令后回复
 * @param   none
 * @retval  none
 */
void AIR780EP_SendOnenetCommandResponse(uint32_t response_id, uint16_t response_code, char* response_mag)
{
    char Dtu_Command[128] = {0};
    sprintf(Dtu_Command, 
        "$sys/%s/%s/thing/property/set_reply,{\"id\":\"%d\",\"code\":%d,\"msg\":\"%s\"}\r\n",
        AIR780EP_ONENET_PRODUCT_ID, AIR780EP_IMEI, response_id, response_code, response_mag);
    AIR780EP_SendString(Dtu_Command);
}
/**
 * @brief   向4G模块发送指令
 * @param   command      :   指令字符串数组
 * @param   response     :   接收响应字符串
 * @param   retry        :   重试次数
 * @param   delay_xms    :   最小等待延时时间 最少需要等待该时间才能判断数据是否接收完成
 * @retval  AIR780EP_OK:接收到指定响应     AIR780EP_FALSE:没有接收到指定响应
 */
uint8_t AIR780EP_SendCommand(char* command, char *response, uint8_t retry, uint16_t delay_xms)
{
    uint16_t timeOut = 50;  /* 接收响应超时时间 */
    Air780ep_Handler.Rx_DataFlag= 0;
    while(retry--)
    {
        /* 1.发送指令 */
        AIR780EP_SendString(command);
        delay_ms(delay_xms);
        /* 2.等待响应 */
        while(timeOut--)
        {
            if(AIR780EP_GetOnenetCommand() == AIR780EP_OK) 
                return AIR780EP_FALSE;          /* 发送AT命令时接收到Onenet下发控制信息 终止本次命令接收 */
            if(AIR780EP_WaitReceive() == AIR780EP_REV_OK || Air780ep_Handler.Rx_DataFlag)  /* 等待数据接收完成 */
            {
                if(strstr((const char *)Air780ep_Handler.Rx_Buff, response) != NULL)        /* 查找响应数据 */
                {
                    AIR780EP_ClearRxBuffer();   /* 清空接收缓冲区 */
                    return AIR780EP_OK;         /* 指令发送成功 */
                }
            }
            if(timeOut == 0)
            {
                AIR780EP_ClearRxBuffer();
                timeOut = 50;  /* 重新等待 */
                break;          /* 进行下一次指令发送 */
            }
            delay_ms(10);
        }
    }
    return AIR780EP_FALSE;  /* 指令发送失败 */
}
void AIR780EP_Publish_Property(CallbackFunc Onenet_SetPacket)
{
    char Dtu_Command[128] = {0};
    sprintf(Dtu_Command, 
        "$sys/%s/%s/thing/property/post,",
        AIR780EP_ONENET_PRODUCT_ID, AIR780EP_IMEI);
    /* 1.封装数据 */
    Onenet_SetPacket((char*)Air780ep_Handler.Tx_Buff, AIR780EP_USART_TXBUFF_MAX);
    /* 2.发送数据 */
    AIR780EP_SendString(Dtu_Command);
    AIR780EP_SendString((char*)Air780ep_Handler.Tx_Buff);
}
/**
 * @brief   处理Onenet下发的控制命令
 *  @note   控制命令示例：+MQTTSUBRECV:0,"$sys/es7E8xqWSM/stm32/thing/property/set",53,
 *                          {"id":"3","version":"1.0","params":{"Led_Ctrl":true}}
 *          需要提取id（用于响应命令）和控制命令（执行动作）
 * @param   none
 * @retval  none
 */
void AIR780EP_ProcessOnenetCommand(void)
{
    char* jsonStart = strchr((char*)Air780ep_Handler.Rx_Buff, '{'); /* 查找JSON字符串 */
    if(jsonStart == NULL)
    {
        return;     /* 没有找到JSON字符串 */
    }
    cJSON* root = cJSON_Parse(jsonStart);   /* 解析JSON字符串 */
    if(root == NULL) 
    {
        return;     /* 解析JSON字符串失败：可能是栈空间过小/数据接收不完整 */
    }
    /* 提取id字段数据 */
    cJSON* item_id = cJSON_GetObjectItem(root, "id");
    if(cJSON_IsString(item_id) && (item_id->valuestring != NULL))
    {
        Air780ep_Handler.Response_Id = atoi(item_id->valuestring);    /* 获取id 转为整形 */
    }
    /* 提取params字段数据 提取控制指令 */
    cJSON* item_params = cJSON_GetObjectItem(root, "params");
    if(item_params)
    {
        /***************************开始处理接收到的信息******************************/
        /* 解析灯光控制命令 */
        cJSON* Led_State = cJSON_GetObjectItem(item_params, "Led_Ctrl");
        if(Led_State){
            
        }
        //此处添加新的需要解析的物模型数据..........
        /***************************结束处理接收到的信息******************************/
    }
    cJSON_Delete(root); /* 删除JSON对象 */
    
}
#endif

