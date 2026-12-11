#include "sht30.h"

#define POLYNOMIAL 0x31 // X^8 + X^5 + X^4 + 1

void SHT30_Init(void)    
{
    GPIO_InitTypeDef GPIO_InitStructure;  

    RCC_APB2PeriphClockCmd(SHT30_IIC_CLK, ENABLE);
    
    // 初始化时钟线
    GPIO_InitStructure.GPIO_Pin = SHT30_IIC_SCL_PIN;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_Init(SHT30_IIC_PORT, &GPIO_InitStructure);
    
    // 初始化数据线
    GPIO_InitStructure.GPIO_Pin = SHT30_IIC_SDA_PIN;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_OD; // 开漏输出
    GPIO_Init(SHT30_IIC_PORT, &GPIO_InitStructure);
    
    SHT30_IIC_SDA_H; // 释放SDA
    SHT30_IIC_SCL_H; // 释放SCL
    delay_us(10);
}

// SDA输出方向配置
void SHT30_IIC_SDA_OUT(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;    
    
    GPIO_InitStructure.GPIO_Pin = SHT30_IIC_SDA_PIN;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_OD; // 开漏输出
    GPIO_Init(SHT30_IIC_PORT, &GPIO_InitStructure);
}

// SDA输入方向配置
void SHT30_IIC_SDA_IN(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;    
    
    GPIO_InitStructure.GPIO_Pin = SHT30_IIC_SDA_PIN;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU; // 上拉输入
    GPIO_Init(SHT30_IIC_PORT, &GPIO_InitStructure);
}

/****************************************************************
通讯起始信号：当 SCL 线是高电平时 SDA 线从高电平向低电平切换
*****************************************************************/
void SHT30_IIC_start(void)  
{
    SHT30_IIC_SDA_OUT();
    SHT30_IIC_SDA_H;    // 拉高SDA
    SHT30_IIC_SCL_H;    // 拉高SCL
    delay_us(5);
    SHT30_IIC_SDA_L;    // SDA从高变低
    delay_us(5);
    SHT30_IIC_SCL_L;    // 拉低SCL
    delay_us(5);
}

/****************************************************************
通讯停止信号：当 SCL 是高电平时 SDA线由低电平向高电平切换
*****************************************************************/
void SHT30_IIC_stop(void) 
{
    SHT30_IIC_SDA_OUT();
    SHT30_IIC_SDA_L;    // 拉低SDA
    delay_us(5);
    SHT30_IIC_SCL_H;    // 拉高SCL
    delay_us(5);
    SHT30_IIC_SDA_H;    // SDA从低变高
    delay_us(5);
}

/****************************************************************
接收应答信号函数
返回0: 收到ACK
返回1: 收到NACK或超时
*****************************************************************/
uint8_t SHT30_IIC_Get_ack(void)
{
    uint8_t ack = 0;
    
    SHT30_IIC_SDA_IN();        // 设置SDA为输入
    SHT30_IIC_SCL_L;        // 确保时钟线为低
    delay_us(2);
    SHT30_IIC_SCL_H;        // 拉高时钟线
    delay_us(2);
    
    // 在时钟高电平期间检查SDA
    if(SHT30_READ_SDA == 0)    // SDA=0表示有ACK
    {
        ack = 0;            // 收到ACK
    }
    else                    // SDA=1表示NACK
    {
        ack = 1;            // 无ACK
    }
    
    SHT30_IIC_SCL_L;        // 拉低时钟线
    delay_us(2);
    SHT30_IIC_SDA_OUT();    // 恢复SDA为输出
    
    return ack;
}

/****************************************************************
发送ACK信号
*****************************************************************/
void SHT30_IIC_ACK(void)    
{ 
    SHT30_IIC_SDA_OUT();
    SHT30_IIC_SCL_L;        // 确保时钟线为低
    SHT30_IIC_SDA_L;        // 拉低SDA，表示ACK
    delay_us(2);
    SHT30_IIC_SCL_H;        // 产生第9个时钟脉冲
    delay_us(2);
    SHT30_IIC_SCL_L;        // 拉低时钟线
    delay_us(2);
    SHT30_IIC_SDA_H;        // 释放SDA
}

/****************************************************************
发送NACK信号
*****************************************************************/
void SHT30_IIC_NACK(void)
{ 
    SHT30_IIC_SDA_OUT();
    SHT30_IIC_SCL_L;        // 确保时钟线为低
    SHT30_IIC_SDA_H;        // 拉高SDA，表示NACK
    delay_us(2);
    SHT30_IIC_SCL_H;        // 产生第9个时钟脉冲
    delay_us(2);
    SHT30_IIC_SCL_L;        // 拉低时钟线
    delay_us(2);
}

/****************************************************************
向IIC总线写入一个字节的数据
返回0: 写入成功并收到ACK
返回1: 写入失败（收到NACK）
*****************************************************************/
uint8_t SHT30_IIC_write_byte(uint8_t Data)
{
    uint8_t i;
    
    SHT30_IIC_SDA_OUT();
    
    for(i = 0; i < 8; i++)    // 发送8位数据
    {
        SHT30_IIC_SCL_L;    // 确保时钟线为低
        delay_us(2);
        
        if(Data & 0x80)        // 发送最高位
        {
            SHT30_IIC_SDA_H;
        }
        else
        {
            SHT30_IIC_SDA_L;
        }
        
        delay_us(2);
        SHT30_IIC_SCL_H;    // 拉高时钟线，数据有效
        delay_us(2);
        
        Data <<= 1;            // 左移一位，准备发送下一位
    }
    
    // 等待从机应答
    SHT30_IIC_SCL_L;        // 拉低时钟线
    delay_us(2);
    
    return SHT30_IIC_Get_ack();    // 返回ACK状态
}

/****************************************************************
从IIC总线读取一个字节的数据
参数ack: 是否发送ACK应答
    0: 读取后发送NACK
    1: 读取后发送ACK
*****************************************************************/
uint8_t SHT30_IIC_read_byte(uint8_t ack)
{
    uint8_t i;
    uint8_t Data = 0;
    
    SHT30_IIC_SDA_IN();        // 设置SDA为输入
    SHT30_IIC_SCL_L;        // 确保时钟线为低
    
    for(i = 0; i < 8; i++)
    {
        Data <<= 1;            // 左移一位
        SHT30_IIC_SCL_H;    // 拉高时钟线
        delay_us(2);
        
        if(SHT30_READ_SDA)    // 读取SDA状态
        {
            Data |= 0x01;    // 置最低位为1
        }
        
        SHT30_IIC_SCL_L;    // 拉低时钟线
        delay_us(2);
    }
    
    // 发送ACK或NACK
    SHT30_IIC_SDA_OUT();
    if(ack)
    {
        SHT30_IIC_ACK();    // 发送ACK
    }
    else
    {
        SHT30_IIC_NACK();    // 发送NACK
    }
    
    return Data;
}

/****************************************************************
SHT3X CRC校验
参数: data - 数据指针
      len  - 数据长度
返回: CRC校验值
*****************************************************************/
uint8_t SHT3X_CRC(uint8_t *data, uint8_t len)
{
    uint8_t crc = 0xFF;
    uint8_t i, j;
    
    for(i = 0; i < len; i++)
    {
        crc ^= data[i];
        for(j = 0; j < 8; j++)
        {
            if(crc & 0x80)
            {
                crc = (crc << 1) ^ POLYNOMIAL;
            }
            else
            {
                crc <<= 1;
            }
        }
    }
    return crc;
}

/****************************************************************
发送SHT30命令
参数: cmd - 16位命令
返回: 0-成功, 1-失败
*****************************************************************/
uint8_t SHT30_CMD(uint16_t cmd)
{
    uint8_t ret = 0;
    
    SHT30_IIC_start();                            // 起始信号
    
    // 发送设备地址+写
    ret = SHT30_IIC_write_byte(SHT30_ADDR_WRITE);
    if(ret)    // 如果没有收到ACK
    {
        SHT30_IIC_stop();
        return 1;
    }
    
    // 发送命令高字节
    ret = SHT30_IIC_write_byte((cmd >> 8) & 0xFF);
    if(ret)
    {
        SHT30_IIC_stop();
        return 1;
    }
    
    // 发送命令低字节
    ret = SHT30_IIC_write_byte(cmd & 0xFF);
    if(ret)
    {
        SHT30_IIC_stop();
        return 1;
    }
    
    SHT30_IIC_stop();                            // 停止信号
    delay_ms(20);                                // 等待测量完成（根据SHT30手册）
    
    return 0;
}

/****************************************************************
读取SHT30测量数据
参数: temp - 温度指针（单位：0.1℃，例如25.0℃ = 250）
      humi - 湿度指针（单位：0.1%，例如50.0% = 500）
返回: 0-成功, 1-失败
*****************************************************************/
uint8_t SHT30_Read_Humiture(float *temp, float *humi)
{
    uint8_t buff[6];
    uint8_t i, ret = 0;
    uint16_t raw_temp, raw_humi;
    
    // 1. 发送测量命令
    ret = SHT30_CMD(SHT30_READ_HUMITURE);
    if(ret)
    {
        return 1;    // 发送命令失败
    }
    
    // 2. 重新启动I2C总线，读取数据
    SHT30_IIC_start();
    
    // 发送设备地址+读
    ret = SHT30_IIC_write_byte(SHT30_ADDR_READ);
    if(ret)
    {
        SHT30_IIC_stop();
        return 1;
    }
    
    // 读取6个字节数据
    for(i = 0; i < 6; i++)
    {
        if(i < 5)
        {
            buff[i] = SHT30_IIC_read_byte(1);    // 前5个字节发送ACK
        }
        else
        {
            buff[i] = SHT30_IIC_read_byte(0);    // 最后一个字节发送NACK
        }
    }
    
    SHT30_IIC_stop();    // 停止信号
    
    // 3. CRC校验
    if(SHT3X_CRC(&buff[0], 2) != buff[2] || 
       SHT3X_CRC(&buff[3], 2) != buff[5])
    {
        return 1;    // CRC校验失败
    }
    
    // 4. 数据转换
    // 温度数据
    raw_temp = (buff[0] << 8) | buff[1];
    // 温度转换公式: T = -45 + 175 * (raw_temp / 65535)
    // 结果放大10倍，保留1位小数
    *temp = (-450 + (1750 * raw_temp) / 65535) / 10.0;
    
    // 湿度数据
    raw_humi = (buff[3] << 8) | buff[4];
    // 湿度转换公式: RH = 100 * (raw_humi / 65535)
    // 结果放大10倍，保留1位小数
    *humi = ((1000 * raw_humi) / 65535) / 10.0;
    
    return 0;    // 读取成功
}

/****************************************************************
软件复位SHT30
返回: 0-成功, 1-失败
*****************************************************************/
uint8_t SHT30_Reset(void)
{
    uint8_t ret = 0;
    
    SHT30_IIC_start();                            // 起始信号
    
    // 发送设备地址+写
    ret = SHT30_IIC_write_byte(SHT30_ADDR_WRITE);
    if(ret)
    {
        SHT30_IIC_stop();
        return 1;
    }
    
    // 发送软件复位命令
    ret = SHT30_IIC_write_byte(0x00);    // 命令高字节
    if(ret)
    {
        SHT30_IIC_stop();
        return 1;
    }
    
    ret = SHT30_IIC_write_byte(0x06);    // 命令低字节
    if(ret)
    {
        SHT30_IIC_stop();
        return 1;
    }
    
    SHT30_IIC_stop();                            // 停止信号
    delay_ms(20);                                // 等待复位完成
    
    return 0;
}
