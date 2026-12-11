#include "Zigbee.h"
#include "cJSON.h"
#include <string.h>
#include <stdio.h>
#include <stdarg.h>
#include <ctype.h>
#include <stdlib.h>
#if ZIGBEE_START_STATE

#include "Comm_Task.h"
ZIGBEE_Handler Zigbee_Handler;
//底层串口初始化
void ZIGBEE_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct;
    USART_InitTypeDef USART_InitStruct;
    NVIC_InitTypeDef NVIC_InitStruct;

    // 1. 使能时钟
    RCC_APB2PeriphClockCmd(ZIGBEE_GPIO_RCC, ENABLE);
    if (ZIGBEE_USARTx == 1)
        RCC_APB2PeriphClockCmd(ZIGBEE_RCC_APBPeriph, ENABLE);
    else
        RCC_APB1PeriphClockCmd(ZIGBEE_RCC_APBPeriph, ENABLE);

    // 2. 配置GPIO
    GPIO_InitStruct.GPIO_Pin = ZIGBEE_GPIO_TX_PIN;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(ZIGBEE_GPIO_TX_PORT, &GPIO_InitStruct);

    GPIO_InitStruct.GPIO_Pin = ZIGBEE_GPIO_RX_PIN;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(ZIGBEE_GPIO_RX_PORT, &GPIO_InitStruct);

    // 3. 配置USART
    USART_InitStruct.USART_BaudRate = 115200;
    USART_InitStruct.USART_WordLength = USART_WordLength_8b;
    USART_InitStruct.USART_StopBits = USART_StopBits_1;
    USART_InitStruct.USART_Parity = USART_Parity_No;
    USART_InitStruct.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStruct.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;
    USART_Init(ZIGBEE_USART_UX, &USART_InitStruct);

    // 4. 配置中断
    USART_ITConfig(ZIGBEE_USART_UX, USART_IT_RXNE, ENABLE);
    USART_ITConfig(ZIGBEE_USART_UX, USART_IT_IDLE, ENABLE);
    
    NVIC_InitStruct.NVIC_IRQChannel = ZIGBEE_USART_IRQn;
    NVIC_InitStruct.NVIC_IRQChannelPreemptionPriority = 1;
    NVIC_InitStruct.NVIC_IRQChannelSubPriority = 1;
    NVIC_InitStruct.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStruct);

    USART_Cmd(ZIGBEE_USART_UX, ENABLE);
}
// 发送一个字节数据
void ZIGBEE_SendByte(uint8_t data)
{
    USART_SendData(ZIGBEE_USART_UX, data);       //将字节数据写入数据寄存器，写入后USART自动生成时序波形
    while (USART_GetFlagStatus(ZIGBEE_USART_UX, USART_FLAG_TXE) == RESET);   //等待发送完成
}
void ZIGBEE_SendString(char *String)
{
    uint8_t i;
    for (i = 0; String[i] != '\0'; i ++)//遍历字符数组（字符串），遇到字符串结束标志位后停止
    {
        ZIGBEE_SendByte(String[i]);       //依次调用Serial_SendByte发送每个字节数据
    }
}
void ZIGBEE_Printf(char *format, ...)
{
    char String[100];               //定义字符数组
    va_list arg;                    //定义可变参数列表数据类型的变量arg
    va_start(arg, format);          //从format开始，接收参数列表到arg变量
    vsprintf(String, format, arg);  //使用vsprintf打印格式化字符串和参数列表到字符数组中
    va_end(arg);                    //结束变量arg
    ZIGBEE_SendString(String);        //串口发送字符数组（字符串）
}
void ZIGBEE_DataAnalysis(void)
{
#if ZIGBEE_ENABLE  ==  _enable_
    char* jsonStart = strchr((char*)Zigbee_Handler.rxbuff, '{'); /* 查找JSON字符串 */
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
    cJSON* Identify_Label = cJSON_GetObjectItem(root, "Identify_Label");
    if(Identify_Label)
    {
        if(Identify_Label->valueint == 0x0000)
        {
            cJSON* Work_Mode = cJSON_GetObjectItem(root, "Work_Mode");
            if(Work_Mode)
            {
                
            }
            
        }
        
    }
    cJSON_Delete(root); /* 删除JSON对象 */
    //........
    Zigbee_Handler.rxcount = 0;
    memset(Zigbee_Handler.rxbuff, 0, Zigbee_Handler.rxcount);
    ZIGBEE_Ctrler.Update_Flag = 1;
#endif
}
void ZIGBEE_USART_IRQHandler(void)
{
    if(USART_GetITStatus(ZIGBEE_USART_UX, USART_IT_RXNE))
    {
        Zigbee_Handler.rxbuff[Zigbee_Handler.rxcount++] = USART_ReceiveData(ZIGBEE_USART_UX);
        if(Zigbee_Handler.rxcount >= ZIGBEE_RXMAX)
        {
            Zigbee_Handler.rxcount = 0;
        }
        USART_ClearITPendingBit(ZIGBEE_USART_UX, USART_IT_RXNE);
    }
    if(USART_GetITStatus(ZIGBEE_USART_UX, USART_IT_IDLE))
    {
        (void)ZIGBEE_USART_UX->DR; // 清除空闲中断标志
        
        ZIGBEE_DataAnalysis();
    }
    
}
#endif

