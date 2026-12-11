#ifndef __STORE_H
#define __STORE_H
#include "stm32f10x.h"                  // Device header
#include "MyFLASH.h"
/* 是否使能存储数据 0：不使用存储 1：使用存储 */
#define STORE_ENABLE    1

/* 需要存放在Flash中的数据需要放在此结构体中 */
typedef __packed struct {
    uint16_t Store_Flag;    /* 是否已经存储过数据 0xA5A5：已经存放过数据 可以读数据使用 其他值：未存储过数据 */
    uint32_t Run_Steps;     /* 运动步数 */
    //.....需要存放其他数据，请在此处添加
    uint32_t Reserve;       /* 保留位 */
}Store_DataStruct;
extern Store_DataStruct Store_DataInfo; /* 存放数据结构体 供外界使用 */

void Store_Init(void);
void Store_Save(void);
void Store_Clear(void);

#endif
