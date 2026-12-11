#ifndef __USART_LOG_H
#define __USART_LOG_H

/* ***************************头文件引入 开始******************************* */
#include "main.h"
/* ***************************头文件引入 结束******************************* */
#if USART_LOG_ENABLE == _enable_
/* ***************************宏定义 开始*********************************** */
/* **用户配置区 开始** */
#define USART_LOG_BAUD      115200  /* 波特率：9600/115200/... */
#define USART_LOG_USARTx    2       /* 可选：USART1, USART2, USART3 */

#if USART_LOG_USARTx == 1
    #define USART_LOG_USART_UX           USART1
    #define USART_LOG_USART_IRQn         USART1_IRQn
    #define USART_LOG_USART_IRQHandler   USART1_IRQHandler
    #define USART_LOG_USART_CLK          RCC_APB2Periph_USART1
    #define USART_LOG_GPIO_TX_PORT       GPIOA
    #define USART_LOG_GPIO_TX_PIN        GPIO_Pin_9
    #define USART_LOG_GPIO_RX_PORT       GPIOA
    #define USART_LOG_GPIO_RX_PIN        GPIO_Pin_10
    #define USART_LOG_GPIO_CLK           RCC_APB2Periph_GPIOA
#elif USART_LOG_USARTx == 2
    #define USART_LOG_USART_UX           USART2
    #define USART_LOG_USART_IRQn         USART2_IRQn
    #define USART_LOG_USART_IRQHandler   USART2_IRQHandler
    #define USART_LOG_GPIO_TX_PORT       GPIOA
    #define USART_LOG_GPIO_TX_PIN        GPIO_Pin_2
    #define USART_LOG_GPIO_RX_PORT       GPIOA
    #define USART_LOG_GPIO_RX_PIN        GPIO_Pin_3
    #define USART_LOG_USART_CLK          RCC_APB1Periph_USART2
    #define USART_LOG_GPIO_CLK           RCC_APB2Periph_GPIOA
#elif USART_LOG_USARTx == 3
    #define USART_LOG_USART_UX           USART3
    #define USART_LOG_USART_IRQn         USART3_IRQn
    #define USART_LOG_USART_IRQHandler   USART3_IRQHandler
    #define USART_LOG_GPIO_TX_PORT       GPIOB
    #define USART_LOG_GPIO_TX_PIN        GPIO_Pin_10
    #define USART_LOG_GPIO_RX_PORT       GPIOB
    #define USART_LOG_GPIO_RX_PIN        GPIO_Pin_11
    #define USART_LOG_USART_CLK          RCC_APB1Periph_USART3
    #define USART_LOG_GPIO_CLK           RCC_APB2Periph_GPIOB
#else
    #error "Unsupported USART port! Please choose USART1/2/3."
#endif
#define USART_LOG_USART_RXBUFF_MAX   512     /* 接收数据最大缓冲区 */
#define USART_LOG_USART_TXBUFF_MAX   512     /* 发送数据最大缓冲区 */

/* ***************************宏定义 结束*********************************** */

/* ***************************枚举类型定义 开始***************************** */

/* ***************************枚举类型定义 结束***************************** */

/* ***************************共用体类型定义 开始*************************** */

/* ***************************共用体类型定义 结束*************************** */

/* ***************************结构体类型定义 开始*************************** */
typedef struct{
    uint32_t    Rx_Length;
    uint8_t     Rx_Buff[USART_LOG_USART_RXBUFF_MAX];
    uint32_t    Tx_Length;
    uint8_t     Tx_Buff[USART_LOG_USART_TXBUFF_MAX];
    
    uint8_t     Rx_DataFlag;        /* 接收数据完成标志位 */
    uint8_t     Rx_Buff_Overflow;   /* 接收数据缓冲区溢出标志 */
}USART_LOG_Handler;  /* WIFI模块控制器 */
/* ***************************结构体类型定义 结束*************************** */

/* ***************************外部变量声明 开始***************************** */
extern USART_LOG_Handler Usart_Log_Handler;
/* ***************************外部变量声明 结束***************************** */

/* ***************************函数接口声明 开始***************************** */
void USART_LOG_UARTInit(void);
void USART_LOG_ClearRxBuffer(void);
void USART_LOG_SendByte(uint8_t byte);
void USART_LOG_SendString(char *str);
void USART_LOG_SendStrLength(char *str,uint16_t length);
void USART_LOG_Printf(char *format, ...);
/* ***************************函数接口声明 结束***************************** */
#endif
#endif
