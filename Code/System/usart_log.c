#include "usart_log.h"
#include <string.h>
#include <stdio.h>
#include <stdarg.h>
#if USART_LOG_ENABLE == _enable_
USART_LOG_Handler Usart_Log_Handler = {0};    /* 定义USART_LOG控制器 */

/**
 * @brief   USART_LOG串口初始化
 * @param   none
 * @retval  none
 */
void USART_LOG_UARTInit(void)
{
    GPIO_InitTypeDef GPIO_InitStruct;
    USART_InitTypeDef USART_InitStruct;
    NVIC_InitTypeDef NVIC_InitStruct;
    /* 1.1 使能时钟 */
    RCC_APB2PeriphClockCmd(USART_LOG_GPIO_CLK, ENABLE);
    if (USART_LOG_USARTx == 1)
        RCC_APB2PeriphClockCmd(USART_LOG_USART_CLK, ENABLE);
    else
        RCC_APB1PeriphClockCmd(USART_LOG_USART_CLK, ENABLE);
    /* 1.2 配置GPIO */
    GPIO_InitStruct.GPIO_Pin = USART_LOG_GPIO_TX_PIN;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(USART_LOG_GPIO_TX_PORT, &GPIO_InitStruct);

    GPIO_InitStruct.GPIO_Pin = USART_LOG_GPIO_RX_PIN;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(USART_LOG_GPIO_RX_PORT, &GPIO_InitStruct);

    /* 1.3 配置USART */
    USART_InitStruct.USART_BaudRate = USART_LOG_BAUD;
    USART_InitStruct.USART_WordLength = USART_WordLength_8b;
    USART_InitStruct.USART_StopBits = USART_StopBits_1;
    USART_InitStruct.USART_Parity = USART_Parity_No;
    USART_InitStruct.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStruct.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;
    USART_Init(USART_LOG_USART_UX, &USART_InitStruct);

    /* 1.4 配置中断 */
    USART_ITConfig(USART_LOG_USART_UX, USART_IT_RXNE, ENABLE);
    USART_ITConfig(USART_LOG_USART_UX, USART_IT_IDLE, ENABLE);
    
    NVIC_InitStruct.NVIC_IRQChannel = USART_LOG_USART_IRQn;
    NVIC_InitStruct.NVIC_IRQChannelPreemptionPriority = 0;  /* 注：抢占优先级需要设置为最高，防止USB中断打断数据接收 */
    NVIC_InitStruct.NVIC_IRQChannelSubPriority = 0;
    NVIC_InitStruct.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStruct);
    /* 1.5 使能USART */
    USART_Cmd(USART_LOG_USART_UX, ENABLE);
}

/**
 * @brief   USART_LOG中断回调函数 用于接收数据
 * @param   none
 * @retval  noen
 */
void USART_LOG_USART_IRQHandler(void)
{
    /* 处理接收中断 */
    if (USART_GetITStatus(USART_LOG_USART_UX, USART_IT_RXNE) != RESET)
    {
        /* 将接收到的数据存入USART_LOG数据接收缓冲区 */
        Usart_Log_Handler.Rx_Buff[Usart_Log_Handler.Rx_Length++] = USART_ReceiveData(USART_LOG_USART_UX);
        if(Usart_Log_Handler.Rx_Length >= USART_LOG_USART_RXBUFF_MAX)
        {
            Usart_Log_Handler.Rx_Length = 0;
            Usart_Log_Handler.Rx_Buff_Overflow = 1;
        }
        
    }
    /* 处理溢出错误 */
    if (USART_GetFlagStatus(USART_LOG_USART_UX, USART_FLAG_ORE) != RESET)
    {
        (void)USART_ReceiveData(USART_LOG_USART_UX);
    }
    /* 处理空闲中断 */
    if(USART_GetITStatus(USART_LOG_USART_UX, USART_IT_IDLE))
    {
        (void)USART_LOG_USART_UX->DR;        /* 清除空闲中断标志 */
        Usart_Log_Handler.Rx_DataFlag = 1;   /* 标记数据接收完成 */
    }
}

/**
 * @brief   清空USART_LOG接收数据缓冲区 置位接收长度
 * @param   none
 * @retval  none
 */
void USART_LOG_ClearRxBuffer(void)
{
    memset(Usart_Log_Handler.Rx_Buff, 0, sizeof(Usart_Log_Handler.Rx_Buff));
    Usart_Log_Handler.Rx_Length = 0;
}
/**
 * @brief   向PC端发送一字节
 * @param   byte    :    要发送的数据
 * @retval  none
 */
void USART_LOG_SendByte(uint8_t byte)
{
    USART_SendData(USART_LOG_USART_UX, byte);
    while(USART_GetFlagStatus(USART_LOG_USART_UX, USART_FLAG_TXE) == RESET); /* 等待数据发送完成 */
}
/**
 * @brief   向PC端发送字符串
 * @param   str ：字符串数组
 * @retval  none
 */
void USART_LOG_SendString(char *str)
{
    while(*str != '\0')
    {
        USART_LOG_SendByte(*str++);
    }
}
/**
 * @brief   向PC端发送字符串
 * @param   str     ：字符串数组
 * @param   length  ：需要发送的数据长度
 * @retval  none
 */
void USART_LOG_SendStrLength(char *str,uint16_t length)
{
    if (str == NULL || length == 0) return;  // 安全检查
    
    for(uint16_t i = 0; i < length; i++)
    {
        USART_LOG_SendByte(*str++);
    }
}
/**
 * @brief   向PC端发送格式化字符串
 * @param   format  ：格式化字符串
 * @param   ...     ：可变的参数列表
 * @retval  none
 */
void USART_LOG_Printf(char *format, ...)
{
    memset((char*)Usart_Log_Handler.Tx_Buff, 0, sizeof(Usart_Log_Handler.Tx_Buff));//清空发送数据缓冲区
    va_list arg;                    //定义可变参数列表数据类型的变量arg
    va_start(arg, format);          //从format开始，接收参数列表到arg变量
    vsprintf((char*)Usart_Log_Handler.Tx_Buff, format, arg);  //使用vsprintf打印格式化字符串和参数列表到字符数组中
    va_end(arg);                    //结束变量arg
    USART_LOG_SendString((char*)Usart_Log_Handler.Tx_Buff);   //串口发送字符数组（字符串）
}
#endif
