#include "gps.h"
#include <math.h>
#if GPS_START_STATE 
// 全局变量定义
char GPS_RX_BUF[GPS_USART_REC_LEN]; 
uint16_t GPS_RX_PTR = 0;
GPS_SaveData GPS_Data = {0};
void GPS_CLR_Buf(void);
#if EN_GPS_RX

void GPS_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    USART_InitTypeDef USART_InitStructure;
    NVIC_InitTypeDef NVIC_InitStructure;
    
    // 使能USART和GPIO时钟
    #if GPS_USARTx == 1
        RCC_APB2PeriphClockCmd(GPS_RCC_APBPeriph | GPS_GPIO_RCC, ENABLE);
    #else
        RCC_APB1PeriphClockCmd(GPS_RCC_APBPeriph, ENABLE);
        RCC_APB2PeriphClockCmd(GPS_GPIO_RCC, ENABLE);
    #endif

    // 配置TX引脚为复用推挽输出
    GPIO_InitStructure.GPIO_Pin = GPS_GPIO_TX_PIN;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_Init(GPS_GPIO_TX_PORT, &GPIO_InitStructure);

    // 配置RX引脚为浮空输入
    GPIO_InitStructure.GPIO_Pin = GPS_GPIO_RX_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(GPS_GPIO_RX_PORT, &GPIO_InitStructure);

    // USART初始化设置
    USART_InitStructure.USART_BaudRate = 9600;
    USART_InitStructure.USART_WordLength = USART_WordLength_8b;
    USART_InitStructure.USART_StopBits = USART_StopBits_1;
    USART_InitStructure.USART_Parity = USART_Parity_No;
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;
    
    USART_Init(GPS_USART_UX, &USART_InitStructure);
    
    // NVIC配置
    NVIC_InitStructure.NVIC_IRQChannel = GPS_USART_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);
    
    // 使能串口接收中断
    USART_ITConfig(GPS_USART_UX, USART_IT_RXNE, ENABLE);
    USART_Cmd(GPS_USART_UX, ENABLE);
    
    GPS_CLR_Buf(); // 清空缓存
}

// 串口中断服务函数
void GPS_USART_IRQHandler(void)
{
    if(USART_GetITStatus(GPS_USART_UX, USART_IT_RXNE) != RESET)
    {
        char Res = USART_ReceiveData(GPS_USART_UX);
        
        // 检测帧起始符
        if(Res == '$') {
            GPS_RX_PTR = 0;
        }
        
        // 存储接收到的数据
        if(GPS_RX_PTR < GPS_USART_REC_LEN) {
            GPS_RX_BUF[GPS_RX_PTR++] = Res;
        }
        
        // 检测完整帧
        if(GPS_RX_BUF[0] == '$' && GPS_RX_BUF[4] == 'M' && GPS_RX_BUF[5] == 'C')
        {
            if(Res == '\n') 
            {
                // 保存有效数据
                memcpy(GPS_Data.GPS_Buffer, GPS_RX_BUF, GPS_RX_PTR);
                GPS_Data.isGetData = true;
                
                // 重置接收状态
                GPS_CLR_Buf();
            }
        }
    }
    USART_ClearITPendingBit(GPS_USART_UX, USART_IT_RXNE);
}

// 命令识别函数
uint8_t GPS_Hand(char *a)
{
    return (strstr(GPS_RX_BUF, a) != NULL) ? 1 : 0;
}

// 清空接收缓冲区
void GPS_CLR_Buf(void)
{
    memset(GPS_RX_BUF, 0, GPS_USART_REC_LEN);
    GPS_RX_PTR = 0;
}

// 重置数据结构
void GPS_clrStruct(void)
{
    GPS_Data.isGetData = false;
    GPS_Data.isParseData = false;
    GPS_Data.isUsefull = false;
    
    memset(GPS_Data.GPS_Buffer, 0, GPS_Buffer_Length);
    memset(GPS_Data.UTCTime, 0, UTCTime_Length);
    memset(GPS_Data.latitude, 0, latitude_Length);
    memset(GPS_Data.N_S, 0, N_S_Length);
    memset(GPS_Data.longitude, 0, longitude_Length);
    memset(GPS_Data.E_W, 0, E_W_Length);
}
void GPS_GetValue(void)
{
    char *subString;
    char *subStringNext;
    char i = 0;
    if (GPS_Data.isGetData)
    {
        GPS_Data.isGetData = false;
        
        for (i = 0 ; i <= 6 ; i++)
        {
            if (i == 0)
            {
                if ((subString = strstr(GPS_Data.GPS_Buffer, ",")) == NULL)
                {
                    //解析错误
                    return ;
                }    
            }
            else
            {
                subString++;
                if ((subStringNext = strstr(subString, ",")) != NULL)
                {
                    char usefullBuffer[2]; 
                    switch(i)
                    {
                        case 1:memcpy(GPS_Data.UTCTime, subString, subStringNext - subString);break;        //获取UTC时间
                        case 2:memcpy(usefullBuffer, subString, subStringNext - subString);break;           //获取数据是否有效
                        case 3:memcpy(GPS_Data.latitude, subString, subStringNext - subString);break;       //获取纬度信息
                        case 4:memcpy(GPS_Data.N_S, subString, subStringNext - subString);break;            //获取N/S
                        case 5:memcpy(GPS_Data.longitude, subString, subStringNext - subString);break;      //获取经度信息
                        case 6:memcpy(GPS_Data.E_W, subString, subStringNext - subString);break;            //获取E/W

                        default:break;
                    }

                    subString = subStringNext;
                    GPS_Data.isParseData = true;
                    if(usefullBuffer[0] == 'A')
                        GPS_Data.isUsefull = true;
                    else if(usefullBuffer[0] == 'V')
                        GPS_Data.isUsefull = false;
                }
                else
                {
                    //解析错误
                }
            }
        }
    }
}
/**
  * 函    数：ddmm.mmmm″ to dd.dddddd  经纬度格式转换函数
  * 参    数：longitude：纬度
  * 参    数：latitude ：经度
  * 返 回 值：无
  */
void GPS_ddmmtoddd(double *latitude, double *longitude) {
    int deg_lng, deg_lat;
    double dec_lng, dec_lat;
    
    // 处理经度
    deg_lng = (int)(*longitude / 100);             // 提取度数
    dec_lng = (*longitude - deg_lng * 100) / 60;   // 计算小数部分的度
    
    // 处理纬度
    deg_lat = (int)(*latitude / 100);             // 提取度数
    dec_lat = (*latitude - deg_lat * 100) / 60;   // 计算小数部分的度
    
    // 将经度和纬度转换为 dd.dddddd 格式
    *longitude = deg_lng + dec_lng;     // 存储经度
    *latitude = deg_lat + dec_lat;      // 存储纬度
}


#define X_PI 3.14159265358979324 * 3000.0 / 180.0
#define PI 3.1415926535897932384626
#define A 6378245.0
#define EE 0.00669342162296594323

// 判断是否在中国范围内
static int out_of_china(double lng, double lat) {
    return !(lng > 73.66 && lng < 135.05 && lat > 3.86 && lat < 53.55);
}

// 纬度转换
static double transform_lat(double lng, double lat) {
    double ret = -100.0 + 2.0 * lng + 3.0 * lat + 0.2 * lat * lat +
                 0.1 * lng * lat + 0.2 * sqrt(fabs(lng));
    ret += (20.0 * sin(6.0 * lng * PI) + 20.0 * sin(2.0 * lng * PI)) * 2.0 / 3.0;
    ret += (20.0 * sin(lat * PI) + 40.0 * sin(lat / 3.0 * PI)) * 2.0 / 3.0;
    ret += (160.0 * sin(lat / 12.0 * PI) + 320 * sin(lat * PI / 30.0)) * 2.0 / 3.0;
    return ret;
}

// 经度转换
static double transform_lng(double lng, double lat) {
    double ret = 300.0 + lng + 2.0 * lat + 0.1 * lng * lng +
                 0.1 * lng * lat + 0.1 * sqrt(fabs(lng));
    ret += (20.0 * sin(6.0 * lng * PI) + 20.0 * sin(2.0 * lng * PI)) * 2.0 / 3.0;
    ret += (20.0 * sin(lng * PI) + 40.0 * sin(lng / 3.0 * PI)) * 2.0 / 3.0;
    ret += (150.0 * sin(lng / 12.0 * PI) + 300.0 * sin(lng / 30.0 * PI)) * 2.0 / 3.0;
    return ret;
}

// WGS84 转 GCJ02
static void wgs84_to_gcj02(double lng, double lat, double *gcj_lng, double *gcj_lat) {
    if (out_of_china(lng, lat)) {
        *gcj_lng = lng;
        *gcj_lat = lat;
        return;
    }
    
    double dlat = transform_lat(lng - 105.0, lat - 35.0);
    double dlng = transform_lng(lng - 105.0, lat - 35.0);
    double radlat = lat / 180.0 * PI;
    double magic = sin(radlat);
    magic = 1 - EE * magic * magic;
    double sqrtmagic = sqrt(magic);
    dlat = (dlat * 180.0) / ((A * (1 - EE)) / (magic * sqrtmagic) * PI);
    dlng = (dlng * 180.0) / (A / sqrtmagic * cos(radlat) * PI);
    
    *gcj_lat = lat + dlat;
    *gcj_lng = lng + dlng;
}

// GCJ02 转 BD09
static void gcj02_to_bd09(double lng, double lat, double *bd_lng, double *bd_lat) {
    double z = sqrt(lng * lng + lat * lat) + 0.00002 * sin(lat * X_PI);
    double theta = atan2(lat, lng) + 0.000003 * cos(lng * X_PI);
    *bd_lng = z * cos(theta) + 0.0065;
    *bd_lat = z * sin(theta) + 0.006;
}

// 主函数：WGS84 转 BD09
void wgs84_to_bd09(double *latitude, double *longitude) {
    double lat = *latitude;
    double lng = *longitude;
    
    double gcj_lng, gcj_lat;
    wgs84_to_gcj02(lng, lat, &gcj_lng, &gcj_lat);
    gcj02_to_bd09(gcj_lng, gcj_lat, &lng, &lat);
    
    *latitude = lat;
    *longitude = lng;
}
/**
 * @brief   获取经度和纬度
 * @param   latitude：纬度
 * @param   longitude：经度
 * @retval  none
 */
void GPS_GetPosition(double* utc,double * latitude, double *longitude)
{
    GPS_GetValue();
    if (GPS_Data.isParseData)
    {
        GPS_Data.isParseData = false;
        
        if(GPS_Data.isUsefull)
        {
            GPS_Data.isUsefull = false;
            *utc = atof(GPS_Data.UTCTime);          //获取UTC时间
            *latitude = atof(GPS_Data.latitude);    //获取纬度
            *longitude = atof(GPS_Data.longitude);  //获取经度
            GPS_ddmmtoddd(latitude,longitude);      //正式使用需要纠偏 当前为WGS-84坐标系
            wgs84_to_bd09(latitude,longitude);      //纠偏，转换为百度地图坐标系BD09
        }
    }
}
//latitude:3446.14722  longitude:11323.0879
//WGS-84 34.769120 113.384798 
//BD09 34.77460 113.397722 
#endif

#endif
