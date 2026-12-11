#include "Store.h"
#include "string.h"
/**
*   STM32F103C8T6
*   FLASH:64K Page_Size:1K 只能将1写为0 不能将0写为1
*   SRAM:20K
*/
#define STORE_START_ADDRESS        0x0800FC00        //存储的起始地址
Store_DataStruct Store_DataInfo = {0};
uint32_t Store_Size = 0;    /* 存储数据大小 */
/**
  * 函    数：参数存储模块初始化
  * 参    数：无
  * 返 回 值：无
  */
void Store_Init(void)
{
    #if STORE_ENABLE
    /*判断是不是第一次使用*/
    Store_DataInfo.Store_Flag = MyFLASH_ReadHalfWord(STORE_START_ADDRESS);
    Store_Size = sizeof(Store_DataInfo);
    if(Store_DataInfo.Store_Flag != 0xA5A5)    //读取第一个半字的标志位，if成立，则执行第一次使用的初始化
    {
        MyFLASH_ErasePage(STORE_START_ADDRESS);                     //擦除指定页
        MyFLASH_ProgramHalfWord(STORE_START_ADDRESS, 0xA5A5);       //在第一个半字写入自己规定的标志位，用于判断是不是第一次使用
        
        for (uint16_t i = 1; i < (Store_Size - 2)/2; i ++)                 //循环STORE_COUNT次，除了第一个标志位
        {
            MyFLASH_ProgramHalfWord(STORE_START_ADDRESS + i * 2, 0x0000);        //除了标志位的有效数据全部清0
        }
    }
    uint8_t* Store_Point = (uint8_t*)&Store_DataInfo;
    /*上电时，将闪存数据加载回SRAM数组，实现SRAM数组的掉电不丢失*/
    for (uint16_t i = 0; i < Store_Size; i ++)                    //循环STORE_COUNT次，包括第一个标志位
    {
        *Store_Point = MyFLASH_ReadByte(STORE_START_ADDRESS + i);        //将闪存的数据加载回SRAM数组
        Store_Point++;
    }
    #endif
}

/**
  * 函    数：参数存储模块保存数据到闪存
  * 参    数：无
  * 返 回 值：无
  */
void Store_Save(void)
{
    #if STORE_ENABLE
    uint16_t* Store_Point = (uint16_t*)&Store_DataInfo;
    MyFLASH_ErasePage(STORE_START_ADDRESS);                //擦除指定页
    for (uint16_t i = 0; i < Store_Size/2; i ++)            //循环STORE_COUNT次，包括第一个标志位
    {
        MyFLASH_ProgramHalfWord(STORE_START_ADDRESS + i * 2, *Store_Point);    //将SRAM数组的数据备份保存到闪存
        Store_Point++;
    }
    #endif
}

/**
  * 函    数：参数存储模块将所有有效数据清0
  * 参    数：无
  * 返 回 值：无
  */
void Store_Clear(void)
{
    #if STORE_ENABLE
    memset((uint8_t*)&Store_DataInfo,0,sizeof(Store_DataInfo));
    Store_DataInfo.Store_Flag = 0xA5A5;
    Store_Save();                                        //保存数据到闪存
    #endif
}
