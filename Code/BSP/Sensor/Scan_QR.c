#include "Scan_QR.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>

#if SCAN_QR_START_STATE
#include "Comm_Task.h"

// SCAN_QR蓝牙模块控制结构体
SCAN_QR_Handler Scan_QR_Handler;

/**
  * @brief  SCAN_QR蓝牙模块初始化
  * @note   配置USART和GPIO，启用中断
  * @param  None
  * @retval None
  */
void SCAN_QR_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct;
    USART_InitTypeDef USART_InitStruct;
    NVIC_InitTypeDef NVIC_InitStruct;

    // 1. 使能时钟
    RCC_APB2PeriphClockCmd(SCAN_QR_GPIO_RCC, ENABLE);
    if (SCAN_QR_USARTx == 1)
        RCC_APB2PeriphClockCmd(SCAN_QR_RCC_APBPeriph, ENABLE);
    else
        RCC_APB1PeriphClockCmd(SCAN_QR_RCC_APBPeriph, ENABLE);

    // 2. 配置GPIO
    GPIO_InitStruct.GPIO_Pin = SCAN_QR_GPIO_TX_PIN;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_AF_PP;  // 复用推挽输出
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(SCAN_QR_GPIO_TX_PORT, &GPIO_InitStruct);

    GPIO_InitStruct.GPIO_Pin = SCAN_QR_GPIO_RX_PIN;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_IN_FLOATING;  // 浮空输入
    GPIO_Init(SCAN_QR_GPIO_RX_PORT, &GPIO_InitStruct);

    // 3. 配置USART
    USART_InitStruct.USART_BaudRate = 9600;      // 波特率9600
    USART_InitStruct.USART_WordLength = USART_WordLength_8b;  // 8位数据位
    USART_InitStruct.USART_StopBits = USART_StopBits_1;      // 1位停止位
    USART_InitStruct.USART_Parity = USART_Parity_No;         // 无校验位
    USART_InitStruct.USART_HardwareFlowControl = USART_HardwareFlowControl_None;  // 无硬件流控
    USART_InitStruct.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;  // 启用收发模式
    USART_Init(SCAN_QR_USART_UX, &USART_InitStruct);

    // 4. 配置中断
    USART_ITConfig(SCAN_QR_USART_UX, USART_IT_RXNE, ENABLE);  // 启用接收中断
    USART_ITConfig(SCAN_QR_USART_UX, USART_IT_IDLE, ENABLE);  // 启用空闲中断
    
    NVIC_InitStruct.NVIC_IRQChannel = SCAN_QR_USART_IRQn;
    NVIC_InitStruct.NVIC_IRQChannelPreemptionPriority = 1;  // 抢占优先级1
    NVIC_InitStruct.NVIC_IRQChannelSubPriority = 1;        // 子优先级1
    NVIC_InitStruct.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStruct);

    USART_Cmd(SCAN_QR_USART_UX, ENABLE);  // 使能USART
}

/**
  * @brief  通过SCAN_QR发送单个字节
  * @param  data: 要发送的字节数据
  * @retval None
  */
void SCAN_QR_SendByte(uint8_t data)
{
    USART_SendData(SCAN_QR_USART_UX, data);       // 将数据写入发送寄存器
    while (USART_GetFlagStatus(SCAN_QR_USART_UX, USART_FLAG_TXE) == RESET);  // 等待发送完成
}

/**
  * @brief  通过SCAN_QR发送字符串
  * @param  String: 要发送的字符串指针
  * @retval None
  */
void SCAN_QR_SendString(char *String)
{
    uint8_t i;
    for (i = 0; String[i] != '\0'; i++)  // 遍历字符串直到结束符
    {
        SCAN_QR_SendByte(String[i]);  // 逐个字节发送
    }
}

/**
  * @brief  通过SCAN_QR发送格式化字符串（类似printf）
  * @param  format: 格式化字符串
  * @param  ...: 可变参数列表
  * @retval None
  */
void SCAN_QR_Printf(char *format, ...)
{
    char String[100];               // 存储格式化后的字符串
    va_list arg;                    // 定义可变参数列表
    va_start(arg, format);          // 初始化可变参数
    vsprintf(String, format, arg);  // 格式化字符串
    va_end(arg);                    // 结束可变参数
    SCAN_QR_SendString(String);       // 发送字符串
}
void SCAN_QR_ClearRxBuffer(void)
{
    memset(Scan_QR_Handler.Rx_Buff, 0, sizeof(Scan_QR_Handler.Rx_Buff));
    Scan_QR_Handler.Rx_Length = 0;
}

/**
  * @brief  SCAN_QR接收数据分析处理
  * @note   解析扫码得到的字符串
  * @param  None
  * @retval None
  */
void SCAN_QR_DataAnalysis(void)
{
    if(Scan_QR_Handler.Rx_Length > 0)
    {
        memcpy(Scan_QR_Handler.Scan_Buff, Scan_QR_Handler.Rx_Buff, Scan_QR_Handler.Rx_Length);
        Scan_QR_Handler.Scan_Buff[Scan_QR_Handler.Rx_Length] = '\0';    /* 追加结束符 */
        Scan_QR_Handler.Scan_Length = Scan_QR_Handler.Rx_Length;
        Scan_QR_Handler.Scan_Flag = 1;
    }
    SCAN_QR_ClearRxBuffer();
}
/**
  * @brief  获取二维码扫描结果
  * @param  None
  * @retval None
  */
uint8_t SCAN_QR_GetValue(uint8_t* Scan_Buff, uint16_t* QR_Length)
{
    if(Scan_QR_Handler.Scan_Flag == 1)
    {
        Scan_QR_Handler.Scan_Flag = 0;
        memcpy(Scan_Buff, Scan_QR_Handler.Scan_Buff, Scan_QR_Handler.Scan_Length);
        Scan_Buff[Scan_QR_Handler.Scan_Length] = '\0';    /* 追加结束符 */
        *QR_Length = Scan_QR_Handler.Scan_Length;
        return 1;
    }
    return 0;
}
/**
  * @brief  SCAN_QR USART中断服务函数
  * @note   处理接收中断和空闲中断
  * @param  None
  * @retval None
  */
void SCAN_QR_USART_IRQHandler(void)
{
    // 接收中断处理
    if(USART_GetITStatus(SCAN_QR_USART_UX, USART_IT_RXNE))
    {
        // 读取数据并存入缓冲区
        Scan_QR_Handler.Rx_Buff[Scan_QR_Handler.Rx_Length++] = USART_ReceiveData(SCAN_QR_USART_UX);
        USART_ClearITPendingBit(SCAN_QR_USART_UX, USART_IT_RXNE);
        if(Scan_QR_Handler.Rx_Length >= SCAN_QR_RXMAX)  // 防止缓冲区溢出
        {
            Scan_QR_Handler.Rx_Length = 0;
        }
    }
    
    // 空闲中断处理（一帧数据接收完成）
    if(USART_GetITStatus(SCAN_QR_USART_UX, USART_IT_IDLE))
    {
        (void)SCAN_QR_USART_UX->DR; // 清除空闲中断标志
        SCAN_QR_DataAnalysis();     // 解析接收到的数据
    }
}

#endif
