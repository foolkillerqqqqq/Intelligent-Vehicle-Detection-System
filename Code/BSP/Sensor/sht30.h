#ifndef __SHT30_H
#define __SHT30_H
#include "stm32f10x.h"
#include "sys.h"

/***************根据自己需求更改****************/
// SHT30 GPIO宏定义
#define SHT30_IIC_CLK           RCC_APB2Periph_GPIOA
#define SHT30_IIC_PORT          GPIOA
#define SHT30_IIC_SDA_PIN       GPIO_Pin_1    
#define SHT30_IIC_SCL_PIN       GPIO_Pin_2    

// IO操作函数     
#define SHT30_IIC_SDA_H         GPIO_SetBits(SHT30_IIC_PORT, SHT30_IIC_SDA_PIN)
#define SHT30_IIC_SDA_L         GPIO_ResetBits(SHT30_IIC_PORT, SHT30_IIC_SDA_PIN)
#define SHT30_IIC_SCL_H         GPIO_SetBits(SHT30_IIC_PORT, SHT30_IIC_SCL_PIN)
#define SHT30_IIC_SCL_L         GPIO_ResetBits(SHT30_IIC_PORT, SHT30_IIC_SCL_PIN)
#define SHT30_READ_SDA          GPIO_ReadInputDataBit(SHT30_IIC_PORT, SHT30_IIC_SDA_PIN)

/*********************END**********************/

// SHT30 I2C地址定义
#define SHT30_ADDR_WRITE        0x88    // 写地址 (0x44 << 1)
#define SHT30_ADDR_READ         0x89    // 读地址 (0x44 << 1) | 0x01
#define SHT30_ADDR              0x44    // 7位地址

// SHT30命令定义
#define SHT30_READ_HUMITURE     0x2C06    // 高重复性测量命令
#define SHT30_SOFT_RESET        0x0006    // 软件复位命令
#define SHT30_CLEAR_STATUS      0x3041    // 清除状态寄存器
#define SHT30_HEATER_ENABLE     0x306D    // 使能加热器
#define SHT30_HEATER_DISABLE    0x3066    // 禁用加热器

// CRC多项式定义
#define POLYNOMIAL            0x31    // X^8 + X^5 + X^4 + 1

/********************函数声明********************/
void SHT30_Init(void);
void SHT30_IIC_SDA_IN(void);
void SHT30_IIC_SDA_OUT(void);
void SHT30_IIC_start(void);
void SHT30_IIC_stop(void);
uint8_t SHT30_IIC_Get_ack(void);
void SHT30_IIC_ACK(void);
void SHT30_IIC_NACK(void);
uint8_t SHT30_IIC_write_byte(uint8_t Data);
uint8_t SHT30_IIC_read_byte(uint8_t ack);
uint8_t SHT3X_CRC(uint8_t *data, uint8_t len);
uint8_t SHT30_CMD(uint16_t cmd);
uint8_t SHT30_Read_Humiture(float *temp, float *humi);
uint8_t SHT30_Reset(void);

#endif
