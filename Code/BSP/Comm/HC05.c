#include "HC05.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>

#if HC05_START_STATE
#include "Comm_Task.h"

// HC05蓝牙模块控制结构体
HC05_Handler Hc05_Handler;

/**
  * @brief  HC05蓝牙模块初始化
  * @note   配置USART和GPIO，启用中断
  * @param  None
  * @retval None
  */
void HC05_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct;
    USART_InitTypeDef USART_InitStruct;
    NVIC_InitTypeDef NVIC_InitStruct;

    // 1. 使能时钟
    RCC_APB2PeriphClockCmd(HC05_GPIO_RCC, ENABLE);
    if (HC05_USARTx == 1)
        RCC_APB2PeriphClockCmd(HC05_RCC_APBPeriph, ENABLE);
    else
        RCC_APB1PeriphClockCmd(HC05_RCC_APBPeriph, ENABLE);

    // 2. 配置GPIO
    GPIO_InitStruct.GPIO_Pin = HC05_GPIO_TX_PIN;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_AF_PP;  // 复用推挽输出
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(HC05_GPIO_TX_PORT, &GPIO_InitStruct);

    GPIO_InitStruct.GPIO_Pin = HC05_GPIO_RX_PIN;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_IN_FLOATING;  // 浮空输入
    GPIO_Init(HC05_GPIO_RX_PORT, &GPIO_InitStruct);

    // 3. 配置USART
    USART_InitStruct.USART_BaudRate = 9600;      // 波特率9600
    USART_InitStruct.USART_WordLength = USART_WordLength_8b;  // 8位数据位
    USART_InitStruct.USART_StopBits = USART_StopBits_1;      // 1位停止位
    USART_InitStruct.USART_Parity = USART_Parity_No;         // 无校验位
    USART_InitStruct.USART_HardwareFlowControl = USART_HardwareFlowControl_None;  // 无硬件流控
    USART_InitStruct.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;  // 启用收发模式
    USART_Init(HC05_USART_UX, &USART_InitStruct);

    // 4. 配置中断
    USART_ITConfig(HC05_USART_UX, USART_IT_RXNE, ENABLE);  // 启用接收中断
    USART_ITConfig(HC05_USART_UX, USART_IT_IDLE, ENABLE);  // 启用空闲中断
    
    NVIC_InitStruct.NVIC_IRQChannel = HC05_USART_IRQn;
    NVIC_InitStruct.NVIC_IRQChannelPreemptionPriority = 1;  // 抢占优先级1
    NVIC_InitStruct.NVIC_IRQChannelSubPriority = 1;        // 子优先级1
    NVIC_InitStruct.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStruct);

    USART_Cmd(HC05_USART_UX, ENABLE);  // 使能USART
}

/**
  * @brief  通过HC05发送单个字节
  * @param  data: 要发送的字节数据
  * @retval None
  */
void HC05_SendByte(uint8_t data)
{
    USART_SendData(HC05_USART_UX, data);       // 将数据写入发送寄存器
    while (USART_GetFlagStatus(HC05_USART_UX, USART_FLAG_TXE) == RESET);  // 等待发送完成
}

/**
  * @brief  通过HC05发送字符串
  * @param  String: 要发送的字符串指针
  * @retval None
  */
void HC05_SendString(char *String)
{
    uint8_t i;
    for (i = 0; String[i] != '\0'; i++)  // 遍历字符串直到结束符
    {
        HC05_SendByte(String[i]);  // 逐个字节发送
    }
}

/**
  * @brief  通过HC05发送格式化字符串（类似printf）
  * @param  format: 格式化字符串
  * @param  ...: 可变参数列表
  * @retval None
  */
void HC05_Printf(char *format, ...)
{
    char String[256];               // 存储格式化后的字符串
    va_list arg;                    // 定义可变参数列表
    va_start(arg, format);          // 初始化可变参数
    vsprintf(String, format, arg);  // 格式化字符串
    va_end(arg);                    // 结束可变参数
    HC05_SendString(String);       // 发送字符串
}

/**
  * @brief  从"key:value"格式字符串中解析键值对
  * @param  input: 输入字符串（如"Step_Length:50"）
  * @param  key: 输出参数，存储解析出的key
  * @param  value: 输出参数，存储解析出的value
  * @retval None
  */
void parse_key_value(const char *input, char *key, char *value) {
    const char *delimiter = strchr(input, ':');  // 查找冒号位置
    if (delimiter != NULL) {
        // 提取key（冒号前的内容）
        int key_len = delimiter - input;
        strncpy(key, input, key_len);
        key[key_len] = '\0';  // 确保字符串终止

        // 提取value（冒号后的内容）
        strcpy(value, delimiter + 1);
    }
}

/**
  * @brief  HC05接收数据分析处理
  * @note   解析格式如"XinLv_Limit_Up:120,Step_Length:51"的字符串
  * @param  None
  * @retval None
  */
void HC05_DataAnalysis(void)
{
#if HC05_ENABLE  ==  _enable_
    char *token;
    char temp[128];  // 临时存储接收数据
    char key[32], value[32];

    // 复制数据到临时缓冲区（避免修改原数据）
    strncpy(temp, (char*)Hc05_Handler.Rx_Buff, sizeof(temp) - 1);
    temp[sizeof(temp) - 1] = '\0';

    // 按逗号分割字符串
    token = strtok(temp, ",");
    while (token != NULL) {
        // 从token中提取key和value
        parse_key_value(token, key, value);

        // 根据key更新对应参数
        if (strcmp(key, "Led_State") == 0) {
            HC05_Ctrler.Led_State = atoi(value);  // 字符串转整数
            HC05_Ctrler.Led_State_Flag = 1;
        }
        
        token = strtok(NULL, ",");  // 继续处理下一个键值对
    }
    
    // 重置接收状态
    Hc05_Handler.Rx_Length = 0;
    memset(Hc05_Handler.Rx_Buff, 0, sizeof(Hc05_Handler.Rx_Buff));
    HC05_Ctrler.Update_Flag = 1;  // 设置数据更新标志
#endif
}

/**
  * @brief  HC05 USART中断服务函数
  * @note   处理接收中断和空闲中断
  * @param  None
  * @retval None
  */
void HC05_USART_IRQHandler(void)
{
    // 接收中断处理
    if(USART_GetITStatus(HC05_USART_UX, USART_IT_RXNE))
    {
        // 读取数据并存入缓冲区
        Hc05_Handler.Rx_Buff[Hc05_Handler.Rx_Length++] = USART_ReceiveData(HC05_USART_UX);
        USART_ClearITPendingBit(HC05_USART_UX, USART_IT_RXNE);
        if(Hc05_Handler.Rx_Length >= HC05_RXMAX)  // 防止缓冲区溢出
        {
            Hc05_Handler.Rx_Length = 0;
        }
    }
    
    // 空闲中断处理（一帧数据接收完成）
    if(USART_GetITStatus(HC05_USART_UX, USART_IT_IDLE))
    {
        (void)HC05_USART_UX->DR; // 清除空闲中断标志
        HC05_DataAnalysis();     // 解析接收到的数据
    }
}

#endif
