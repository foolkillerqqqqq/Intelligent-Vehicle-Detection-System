#ifndef __SCAN_QR_H
#define __SCAN_QR_H
#define SCAN_QR_START_STATE     0  /* 0：禁用文件 1：使能文件 */
#if SCAN_QR_START_STATE
#include "sys.h"

#define SCAN_QR_USARTx   2  // 可选：USART1, USART2, USART3

// 根据宏定义自动选择对应的GPIO和中断
#if SCAN_QR_USARTx == 1
    #define SCAN_QR_USART_UX           USART1
    #define SCAN_QR_USART_IRQn         USART1_IRQn
    #define SCAN_QR_USART_IRQHandler   USART1_IRQHandler
    #define SCAN_QR_GPIO_TX_PORT       GPIOA
    #define SCAN_QR_GPIO_TX_PIN        GPIO_Pin_9
    #define SCAN_QR_GPIO_RX_PORT       GPIOA
    #define SCAN_QR_GPIO_RX_PIN        GPIO_Pin_10
    #define SCAN_QR_RCC_APBPeriph      RCC_APB2Periph_USART1
    #define SCAN_QR_GPIO_RCC           RCC_APB2Periph_GPIOA
#elif SCAN_QR_USARTx == 2
    #define SCAN_QR_USART_UX           USART2
    #define SCAN_QR_USART_IRQn         USART2_IRQn
    #define SCAN_QR_USART_IRQHandler   USART2_IRQHandler
    #define SCAN_QR_GPIO_TX_PORT       GPIOA
    #define SCAN_QR_GPIO_TX_PIN        GPIO_Pin_2
    #define SCAN_QR_GPIO_RX_PORT       GPIOA
    #define SCAN_QR_GPIO_RX_PIN        GPIO_Pin_3
    #define SCAN_QR_RCC_APBPeriph      RCC_APB1Periph_USART2
    #define SCAN_QR_GPIO_RCC           RCC_APB2Periph_GPIOA
#elif SCAN_QR_USARTx == 3
    #define SCAN_QR_USART_UX           USART3
    #define SCAN_QR_USART_IRQn         USART3_IRQn
    #define SCAN_QR_USART_IRQHandler   USART3_IRQHandler
    #define SCAN_QR_GPIO_TX_PORT       GPIOB
    #define SCAN_QR_GPIO_TX_PIN        GPIO_Pin_10
    #define SCAN_QR_GPIO_RX_PORT       GPIOB
    #define SCAN_QR_GPIO_RX_PIN        GPIO_Pin_11
    #define SCAN_QR_RCC_APBPeriph      RCC_APB1Periph_USART3
    #define SCAN_QR_GPIO_RCC           RCC_APB2Periph_GPIOB
#else
    #error "Unsupported USART port! Please choose USART1/2/3."
#endif

#define SCAN_QR_RXMAX  256

typedef struct{
    uint8_t Rx_Buff[SCAN_QR_RXMAX];     //接收数据缓存
    uint16_t Rx_Length;                 //接收的数量
    
    uint8_t Scan_Flag;              /* 扫描到二维码标志 */
    uint8_t Scan_Buff[100];         /* 扫描二维码的信息 */
    uint16_t Scan_Length;           /* 扫描得到数据的长度 */
}SCAN_QR_Handler;
extern SCAN_QR_Handler Scan_QR_Handler;

void SCAN_QR_Init(void);
void SCAN_QR_Printf(char *format, ...);
uint8_t SCAN_QR_GetValue(uint8_t* Scan_Buff, uint16_t* QR_Length);
#endif

#endif
