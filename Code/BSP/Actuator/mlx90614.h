#ifndef __MLX90614_H
#define __MLX90614_H

#include "sys.h"

/************************************根据需求修改********************************************/
#define         MLX90614_IIC_SCL_CLK            RCC_APB2Periph_GPIOA
#define         MLX90614_IIC_SCL_PORT           GPIOA
#define         MLX90614_IIC_SCL_PIN            GPIO_Pin_1

#define         MLX90614_IIC_SDA_CLK            RCC_APB2Periph_GPIOA
#define         MLX90614_IIC_SDA_PORT           GPIOA
#define         MLX90614_IIC_SDA_PIN            GPIO_Pin_2

#define         MLX90614_SDA_IN                 PAin(2)
#define         MLX90614_SDA_OUT                PAout(2)

#define         MLX90614_SCL                    PAout(1)
/************************************* end *************************************************/
void  MLX90614_Init(void);
float MLX90614_GetTemperature(void);
#endif
