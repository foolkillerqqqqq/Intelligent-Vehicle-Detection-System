#ifndef __AIR780EP_H
#define __AIR780EP_H
#define AIR780EP_NETWORK_START_STATE     0   /* 0：禁用文件 1：使能文件 */
#if AIR780EP_NETWORK_START_STATE
/* ***************************头文件引入 开始******************************* */
#include "sys.h"
/* ***************************头文件引入 结束******************************* */

/* ***************************宏定义 开始*********************************** */
#define AIR780EP_ONENET_PRODUCT_ID  "xnaJZNA804"        /* ONENET平台产品ID */
#define AIR780EP_IMEI               "864865083073776"   /* 设备IMEI码 不需要修改 */
/* **用户配置区 开始** */
#define AIR780EP_USARTx   3      /* 可选：USART1, USART2, USART3 */

#if AIR780EP_USARTx == 1
    #define AIR780EP_USART_UX           USART1
    #define AIR780EP_USART_IRQn         USART1_IRQn
    #define AIR780EP_USART_IRQHandler   USART1_IRQHandler
    #define AIR780EP_USART_CLK          RCC_APB2Periph_USART1
    #define AIR780EP_GPIO_TX_PORT       GPIOA
    #define AIR780EP_GPIO_TX_PIN        GPIO_Pin_9
    #define AIR780EP_GPIO_RX_PORT       GPIOA
    #define AIR780EP_GPIO_RX_PIN        GPIO_Pin_10
    #define AIR780EP_GPIO_CLK           RCC_APB2Periph_GPIOA
#elif AIR780EP_USARTx == 2
    #define AIR780EP_USART_UX           USART2
    #define AIR780EP_USART_IRQn         USART2_IRQn
    #define AIR780EP_USART_IRQHandler   USART2_IRQHandler
    #define AIR780EP_GPIO_TX_PORT       GPIOA
    #define AIR780EP_GPIO_TX_PIN        GPIO_Pin_2
    #define AIR780EP_GPIO_RX_PORT       GPIOA
    #define AIR780EP_GPIO_RX_PIN        GPIO_Pin_3
    #define AIR780EP_USART_CLK          RCC_APB1Periph_USART2
    #define AIR780EP_GPIO_CLK           RCC_APB2Periph_GPIOA
#elif AIR780EP_USARTx == 3
    #define AIR780EP_USART_UX           USART3
    #define AIR780EP_USART_IRQn         USART3_IRQn
    #define AIR780EP_USART_IRQHandler   USART3_IRQHandler
    #define AIR780EP_GPIO_TX_PORT       GPIOB
    #define AIR780EP_GPIO_TX_PIN        GPIO_Pin_10
    #define AIR780EP_GPIO_RX_PORT       GPIOB
    #define AIR780EP_GPIO_RX_PIN        GPIO_Pin_11
    #define AIR780EP_USART_CLK          RCC_APB1Periph_USART3
    #define AIR780EP_GPIO_CLK           RCC_APB2Periph_GPIOB
#else
    #error "Unsupported USART port! Please choose USART1/2/3."
#endif
#define AIR780EP_USART_RXBUFF_MAX   512     /* 接收数据最大缓冲区 */
#define AIR780EP_USART_TXBUFF_MAX   512     /* 发送数据最大缓冲区 */

#define AIR780EP_FALSE              0
#define AIR780EP_OK                 1

#define AIR780EP_REV_WAIT           0
#define AIR780EP_REV_OK             1

#define AIR780EP_ONENET_REVEIVE_SET_TOPIC           "$sys/" AIR780EP_ONENET_PRODUCT_ID "/" AIR780EP_IMEI "/thing/property/set"        /* 接收到ONENET云平台下发设置命令 */
/* ***************************宏定义 结束*********************************** */

/* ***************************枚举类型定义 开始***************************** */

/* ***************************枚举类型定义 结束***************************** */

/* ***************************共用体类型定义 开始*************************** */

/* ***************************共用体类型定义 结束*************************** */

/* ***************************结构体类型定义 开始*************************** */
typedef uint8_t (*CallbackFunc)(char* , uint16_t);

typedef struct{
    uint32_t    Rx_Length;
    uint8_t     Rx_Buff[AIR780EP_USART_RXBUFF_MAX];
    uint32_t    Tx_Length;
    uint8_t     Tx_Buff[AIR780EP_USART_TXBUFF_MAX];
    
    uint8_t     Rx_DataFlag;    /* 接收数据完成标志位 */
    uint8_t     Update_Property;/* 更新物模型标志 */
    uint32_t    Response_Id;    /* 接收Onenet控制命令后的响应数据ID */
    uint8_t     Response_Flag;  /* 需要发送响应数据 */
    
}AIR780EP_Handler;  /* AIR780EP模块控制器 */
/* ***************************结构体类型定义 结束*************************** */

/* ***************************外部变量声明 开始***************************** */
extern AIR780EP_Handler Air780ep_Handler;   /* 提供给外部使用 */
/* ***************************外部变量声明 结束***************************** */

/* ***************************函数接口声明 开始***************************** */
/* 初始化与配置 */
void AIR780EP_Init(void);
void AIR780EP_Publish_Property(CallbackFunc Onenet_SetPacket);
uint8_t AIR780EP_GetOnenetCommand(void);
void AIR780EP_ProcessOnenetCommand(void);
uint8_t AIR780EP_SendCommand(char* command, char *response, uint8_t retry, uint16_t delay_xms);
void AIR780EP_SendOnenetCommandResponse(uint32_t response_id, uint16_t response_code, char* response_msg);

/* ***************************函数接口声明 结束***************************** */

#endif

#endif
