#include "ina226.h"
//delay
static void delay_nns(uint16_t D)  //30纳秒ns  根据手册要用到IIC的HS高速模式
{
    while(--D);
}

void delay_nms(uint16_t ms)  //毫秒
{
    uint16_t i;
    uint32_t M = 0;//720W
    for(i = 0;i < ms; i++)
    for(M=12000;M > 0;M--);
}

void delay_nus(uint16_t us)//微秒
{
    uint16_t i;
    uint16_t M = 0;//720W
    for(i = 0;i < us; i++)
    for(M=72;M > 0;M--);
}

//IIC

/****************IIC***************************/
void INA226_IIC_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    RCC_APB2PeriphClockCmd(INA_SCL_RCC|INA_SDA_RCC, ENABLE);    /* 打开GPIO时钟 */
    
    GPIO_InitStructure.GPIO_Pin=INA_SCL_PIN;
        GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
        GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_OD;  
    GPIO_Init(INA_SCL_GPIO_PORT, &GPIO_InitStructure);
    
      GPIO_InitStructure.GPIO_Pin=INA_SDA_PIN;
        GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
        GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_OD;  
    GPIO_Init(INA_SDA_GPIO_PORT, &GPIO_InitStructure);
    
    INA_SCL=1;
    INA_SDA=1;  
    delay_nms(5);
}
    
void INA226_IIC_Start(void)
{
    INA_SCL=1;
    INA_SDA=1;
    delay_nns(5);
     INA_SDA=0;//START:when CLK is high,DATA change form high to low 
    delay_nns(5);
    INA_SCL=0;;//钳住I2C总线，准备发送或接收数据 
    delay_nns(5);
}    

void INA226_IIC_Stop(void)
{
    INA_SDA=0;//STOP:when CLK is high DATA change form low to high
     delay_nns(5);
    INA_SCL=1; 
     delay_nns(5);
    INA_SDA=1;//发送I2C总线结束信号
    delay_nns(5);                                   
}

void INA226_IIC_Ack(void)
{
    INA_SDA=0;
    delay_nns(5);
    INA_SCL=1;
    delay_nns(5);
    INA_SCL=0;;
    delay_nns(5);
    INA_SDA=1;
}

void INA226_IIC_NAck(void)
{
    INA_SDA=1;
    delay_nns(5);
    INA_SCL=1;
delay_nns(5);
    INA_SCL=0;;
    delay_nns(5);
    INA_SDA=0;
}        

uint8_t INA226_IIC_Wait_Ack(void)
{
    uint8_t ucErrTime=0;
   
    INA_SDA=1;
    delay_nns(5);       
    INA_SCL=1;
    delay_nns(5);          
    
    while(READ_SDA)
    {
        ucErrTime++;
        if(ucErrTime>250)
        {
            INA226_IIC_Stop();
            return 1;
        }
    }
    INA_SCL=0;//时钟输出0        
    return 0;  
}

void INA226_IIC_Send_Byte(uint8_t txd)
{                              
   INA_SCL=0;;//拉低时钟开始数据传输
   for(uint8_t i = 0;i < 8;i++)
    {              
        if(txd&0x80)
                    INA_SDA=1;
                else
                    INA_SDA=0;                
        txd<<=1;       
                
        INA_SCL=1;
        delay_nns(5);
        INA_SCL=0;
        delay_nns(5);
    }            
} 

uint8_t INA226_IIC_Read_Byte(unsigned char ack)
{
      uint8_t TData=0,i;
    for(i=0;i<8;i++)
    {
        INA_SCL=1;
        delay_nns(5);
        TData=TData<<1;
            if(READ_SDA)
        {
            TData|=0x01;
        }
        INA_SCL=0;;
        delay_nns(5);
    }
        if(!ack)
            INA226_IIC_NAck();
        else
            INA226_IIC_Ack();
    return TData;
}

/**********************IIC_END*************************/

void INA226_Init(void)
{
    INA226_IIC_Init();
    delay_nms(10);

    INA226_SendData(WRITE_ADDR,Config_Reg,0x4727);//初始化结果采用64次平均值，全功能，连续模式
    //INA226_SendData(WRITE_ADDR,Calib_Reg,0x200);//（当单位为mA时：0.002R=0xA00;0.01R=0x200）;(上限8A)
    //INA226_SendData(WRITE_ADDR,Config_Reg, 0x4527);//0100_010_100_100_111 //16次平均,1.1ms,1.1ms,连续测量分流电压和总线电压
    INA226_SendData(WRITE_ADDR,Calib_Reg, 0x0A00);
}

void INA226_SendData(uint8_t addr,uint8_t reg,uint16_t data)
{
    uint8_t temp = 0;
    INA226_IIC_Start();
    INA226_IIC_Send_Byte(addr);
    INA226_IIC_Wait_Ack();
 
    INA226_IIC_Send_Byte(reg);
    INA226_IIC_Wait_Ack();
    
    temp = (uint8_t)(data>>8);
    INA226_IIC_Send_Byte(temp);
    INA226_IIC_Wait_Ack();
 
    temp = (uint8_t)(data&0x00FF);
    INA226_IIC_Send_Byte(temp);
    INA226_IIC_Wait_Ack();
    
    INA226_IIC_Stop();
}


void INA226_SetRegPointer(uint8_t addr,uint8_t reg)
{
    INA226_IIC_Start();
 
    INA226_IIC_Send_Byte(addr);
    INA226_IIC_Wait_Ack();
 
    INA226_IIC_Send_Byte(reg);
    INA226_IIC_Wait_Ack();
 
    INA226_IIC_Stop();
}


uint16_t INA226_ReadData(uint8_t addr)
{
    uint16_t temp=0;
    INA226_IIC_Start();
 
    INA226_IIC_Send_Byte(addr+1);
    INA226_IIC_Wait_Ack();
    
    temp = INA226_IIC_Read_Byte(1);
    temp<<=8;    
    temp |= INA226_IIC_Read_Byte(0);
    
    INA226_IIC_Stop();
    return temp;
}

//获取 id
uint16_t  INA226_Get_ID(void)
{
    uint16_t temp=0;
    INA226_SetRegPointer(WRITE_ADDR,ID_Reg);
    temp = INA226_ReadData(WRITE_ADDR);
    return (uint16_t)temp;
}
 
//获取校准值
uint16_t INA226_GET_CAL_REG(uint8_t addr)
{    
    uint16_t temp=0;
    INA226_SetRegPointer(addr,Calib_Reg);
    temp = INA226_ReadData(addr);
    return temp;
}
uint16_t INA226_GetShuntCurrent(void)
{
    uint16_t temp=0;    
    INA226_SetRegPointer(WRITE_ADDR,Current_Reg);
    temp = INA226_ReadData(WRITE_ADDR);
//   if(temp&0x8000)    temp = ~(temp - 1);//保留符号留给读数函数处理
        return temp;
}
//1.25mV/bit
uint16_t INA226_GetVoltage(void)
{
    uint16_t temp=0;
    INA226_SetRegPointer(WRITE_ADDR,Bus_V_Reg);
    temp = INA226_ReadData(WRITE_ADDR);
    return temp;    
}

//2.5uV/bit
uint16_t INA226_GetShuntVoltage(void)
{
    uint16_t temp=0;
    INA226_SetRegPointer(WRITE_ADDR,Shunt_V_Reg);
    temp = INA226_ReadData(WRITE_ADDR);
    //if(temp&0x8000)    temp = ~(temp - 1);    
    return temp;
}

//2.5mW/bit
uint16_t INA226_Get_Power(void)
{
    uint16_t temp=0;
    INA226_SetRegPointer(WRITE_ADDR,Power_Reg);
    temp = INA226_ReadData(WRITE_ADDR);
    return temp;
}
