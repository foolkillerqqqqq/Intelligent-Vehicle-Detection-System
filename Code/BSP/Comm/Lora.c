#include "LORA.h"
#include "cJSON.h"
#include <string.h>
#include <stdio.h>
#include <stdarg.h>
#include <ctype.h>
#include <stdlib.h>
#if LORA_START_STATE

LORA_Handler Lora_Handler;
//底层串口初始化
void LORA_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct;
    USART_InitTypeDef USART_InitStruct;
    NVIC_InitTypeDef NVIC_InitStruct;

    // 1. 使能时钟
    RCC_APB2PeriphClockCmd(LORA_GPIO_RCC, ENABLE);
    if (LORA_USARTx == 1)
        RCC_APB2PeriphClockCmd(LORA_RCC_APBPeriph, ENABLE);
    else
        RCC_APB1PeriphClockCmd(LORA_RCC_APBPeriph, ENABLE);

    // 2. 配置GPIO
    GPIO_InitStruct.GPIO_Pin = LORA_GPIO_TX_PIN;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(LORA_GPIO_TX_PORT, &GPIO_InitStruct);

    GPIO_InitStruct.GPIO_Pin = LORA_GPIO_RX_PIN;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(LORA_GPIO_RX_PORT, &GPIO_InitStruct);

    // 3. 配置USART
    USART_InitStruct.USART_BaudRate = 115200;
    USART_InitStruct.USART_WordLength = USART_WordLength_8b;
    USART_InitStruct.USART_StopBits = USART_StopBits_1;
    USART_InitStruct.USART_Parity = USART_Parity_No;
    USART_InitStruct.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStruct.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;
    USART_Init(LORA_USART_UX, &USART_InitStruct);

    // 4. 配置中断
    USART_ITConfig(LORA_USART_UX, USART_IT_RXNE, ENABLE);
    USART_ITConfig(LORA_USART_UX, USART_IT_IDLE, ENABLE);
    
    NVIC_InitStruct.NVIC_IRQChannel = LORA_USART_IRQn;
    NVIC_InitStruct.NVIC_IRQChannelPreemptionPriority = 1;
    NVIC_InitStruct.NVIC_IRQChannelSubPriority = 1;
    NVIC_InitStruct.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStruct);

    USART_Cmd(LORA_USART_UX, ENABLE);
}
// 发送一个字节数据
void LORA_SendByte(uint8_t data)
{
    USART_SendData(LORA_USART_UX, data);       //将字节数据写入数据寄存器，写入后USART自动生成时序波形
    while (USART_GetFlagStatus(LORA_USART_UX, USART_FLAG_TXE) == RESET);   //等待发送完成
}
void LORA_SendString(char *String)
{
    uint8_t i;
    for (i = 0; String[i] != '\0'; i ++)//遍历字符数组（字符串），遇到字符串结束标志位后停止
    {
        LORA_SendByte(String[i]);       //依次调用Serial_SendByte发送每个字节数据
    }
}
void LORA_Printf(char *format, ...)
{
    char String[100];               //定义字符数组
    va_list arg;                    //定义可变参数列表数据类型的变量arg
    va_start(arg, format);          //从format开始，接收参数列表到arg变量
    vsprintf(String, format, arg);  //使用vsprintf打印格式化字符串和参数列表到字符数组中
    va_end(arg);                    //结束变量arg
    LORA_SendString(String);        //串口发送字符数组（字符串）
}
void LORA_DataAnalysis(void)
{
#if LORA_ENABLE  ==  _enable_
    char* jsonStart = strchr((char*)Lora_Handler.rxbuff, '{'); /* 查找JSON字符串 */
    if(jsonStart == NULL)
    {
        Lora_Handler.rxcount = 0;
        memset(Lora_Handler.rxbuff, 0, Lora_Handler.rxcount);
        return;     /* 没有找到JSON字符串 */
    }
    cJSON* root = cJSON_Parse(jsonStart);   /* 解析JSON字符串 */
    if(root == NULL) 
    {
        Lora_Handler.rxcount = 0;
        memset(Lora_Handler.rxbuff, 0, Lora_Handler.rxcount);
        return;     /* 解析JSON字符串失败：可能是栈空间过小/数据接收不完整 */
    }
    /* 提取id字段数据 */
    cJSON* Identify_Label = cJSON_GetObjectItem(root, "Identify_Label");
    if(Identify_Label)
    {
        if(Identify_Label->valueint == 0x0001)
        {
            cJSON* Work_Mode = cJSON_GetObjectItem(root, "Work_Mode");
            if(Work_Mode)
            {
                
            }
            
        }
        
    }
    cJSON_Delete(root); /* 删除JSON对象 */
    //........
    Lora_Handler.rxcount = 0;
    memset(Lora_Handler.rxbuff, 0, Lora_Handler.rxcount);
#endif
}
void LORA_USART_IRQHandler(void)
{
    if(USART_GetITStatus(LORA_USART_UX, USART_IT_RXNE))
    {
        Lora_Handler.rxbuff[Lora_Handler.rxcount++] = USART_ReceiveData(LORA_USART_UX);
        if(Lora_Handler.rxcount >= LORA_RXMAX)
        {
            Lora_Handler.rxcount = 0;
        }
        if(Lora_Handler.rxcount >= 2 && (Lora_Handler.rxbuff[Lora_Handler.rxcount-2] == '\r' && Lora_Handler.rxbuff[Lora_Handler.rxcount-1] == '\n'))
        {
            LORA_DataAnalysis();
        }
        USART_ClearITPendingBit(LORA_USART_UX, USART_IT_RXNE);
    }
    if(USART_GetITStatus(LORA_USART_UX, USART_IT_IDLE))
    {
        (void)LORA_USART_UX->DR; // 清除空闲中断标志
        
        //LORA_DataAnalysis();
    }
    
}
#endif

