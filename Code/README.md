# STM32万能固件 V1.2 技术文档

> 面向新手学生的详细技术说明文档

## 目录

- [1. 项目概述](#1-项目概述)
- [2. 硬件平台](#2-硬件平台)
- [3. 软件架构](#3-软件架构)
- [4. 快速使用](#4-快速使用)
- [5. 核心机制详解](#5-核心机制详解)
- [6. 模块配置说明](#6-模块配置说明)
- [7. 数据流分析](#7-数据流分析)
- [8. 常见问题](#8-常见问题)

---

## 1. 项目概述

### 1.1 项目简介

本项目是一个基于STM32F103C8T6的**通用固件框架**，采用模块化设计，集成了60+传感器和13+执行器的驱动程序。学生可以通过简单的宏定义配置，快速实现各种嵌入式应用。

**版本信息**：
- 当前版本：V1.2
- 创建日期：2025-9-25
- 最后更新：2025-12-30
- 作者：SBZ

**适用场景**：
- 毕业设计快速开发
- 物联网系统原型
- 嵌入式系统学习
- 传感器/执行器测试

### 1.2 核心特性

| 特性 | 说明 |
|------|------|
| 模块化设计 | 传感器、执行器、通信模块独立封装 |
| 宏定义配置 | 通过`_enable_`/`_disable_`快速启用模块 |
| 任务调度 | 基于SysTick的协作式任务调度器 |
| 丰富驱动 | 60+传感器、13+执行器、6+通信模块 |
| 数据优化 | ADC采用DMA+100次均值滤波 |
| 显示支持 | OLED和LCD两种显示方案 |

---

## 2. 硬件平台

### 2.1 最小系统

| 硬件 | 型号/规格 | 说明 |
|------|----------|------|
| 主控芯片 | STM32F103C8T6 | 64KB Flash, 20KB RAM, 72MHz |
| 晶振 | 8MHz外部晶振 | 系统时钟倍频至72MHz |
| 调试接口 | SWD (SWDIO/SWCLK) | JTAG已禁用，释放引脚 |
| 复位电路 | 外部复位按钮 | 低电平复位 |

### 2.2 默认外设配置

| 外设 | 引脚 | 功能 |
|------|------|------|
| OLED (I2C) | PB8(SCL), PB9(SDA) | 默认显示设备 |
| 按键KEY1-4 | 见KEY.h | 多功能按键 |
| 串口1 (LOG) | PA9(TX), PA10(RX) | 调试日志输出 |
| ADC1 | PA0-PA7, PB0-PB1 | 模拟量采集 |

> **注意**：本固件已禁用JTAG功能，释放PA15、PB3、PB4作为普通IO使用。

---

## 3. 软件架构

### 3.1 分层架构

```
┌─────────────────────────────────────────────┐
│          User Layer (用户层)                 │
│              main.c                          │
└──────────────────┬──────────────────────────┘
                   │
┌──────────────────┴──────────────────────────┐
│       Application Layer (应用层)             │
│   ┌──────┬──────┬──────┬──────┬──────┐    │
│   │Sensor│Actua-│ Comm │Extern│Action│    │
│   │_Task │tor_  │_Task │_Task │_Task │    │
│   │      │Task  │      │      │      │    │
│   └──────┴──────┴──────┴──────┴──────┘    │
└──────────────────┬──────────────────────────┘
                   │
┌──────────────────┴──────────────────────────┐
│        System Layer (系统层)                 │
│   Task调度 | ADC | RTC | Store | Log       │
└──────────────────┬──────────────────────────┘
                   │
┌──────────────────┴──────────────────────────┐
│         BSP Layer (驱动抽象层)               │
│   Sensor驱动 | Actuator驱动 | Comm驱动      │
└──────────────────┬──────────────────────────┘
                   │
┌──────────────────┴──────────────────────────┐
│      Hardware Layer (硬件驱动层)             │
│        KEY | LED | OLED | LCD               │
└──────────────────┬──────────────────────────┘
                   │
┌──────────────────┴──────────────────────────┐
│    STM32 Standard Library (标准库)          │
│   GPIO | USART | I2C | SPI | ADC | TIM     │
└─────────────────────────────────────────────┘
```

### 3.2 任务调度器原理

#### 3.2.1 调度器数据结构

```c
// 事件结构体 (System/Task.h)
typedef struct {
    bool eventStatus;       // 事件状态标志
    uint32_t eventSpace;    // 执行周期(ms)
} Event;

// 任务调度器结构体
typedef struct {
    uint32_t time_cnt;      // 系统时间计数器
    Event Sensor_Task;      // 传感器任务
    Event Actuator_Task;    // 执行器任务
    Event Comm_Task;        // 通信任务
    Event Extern_Task;      // 扩展任务
    Event Action_Task;      // 动作任务
} TaskScheduler;
```

#### 3.2.2 调度流程

**初始化阶段** (`Task_Init()`)：
```c
void Task_Init(void)
{
    Task_HardwareInit();        // 初始化所有模块硬件
    taskScheduler.time_cnt = 0; // 时间计数器清零
    
    // 配置各任务的执行周期
    taskScheduler.Sensor_Task.eventSpace = 1;      // 1ms
    taskScheduler.Actuator_Task.eventSpace = 5;    // 5ms
    taskScheduler.Comm_Task.eventSpace = 100;      // 100ms
    taskScheduler.Extern_Task.eventSpace = 50;     // 50ms
    taskScheduler.Action_Task.eventSpace = 1;      // 1ms
    
    Sensor_Execute();  // 首次执行传感器采集
}
```

**中断调度** (`SysTick_Handler()` - 每1ms触发)：
```c
void SysTick_Handler(void)
{
    Key_Tick();  // 按键扫描
    taskScheduler.time_cnt++;  // 时间计数+1
    
    // 检查Sensor_Task是否到达执行时间
    if(taskScheduler.Sensor_Task.eventStatus == false && 
       taskScheduler.time_cnt % taskScheduler.Sensor_Task.eventSpace == 0)
    {
        taskScheduler.Sensor_Task.eventStatus = true;  // 设置事件标志
    }
    
    // 同理检查其他任务...
    
    taskScheduler.time_cnt %= 100000;  // 防止溢出，100秒循环
}
```

**主循环调度** (`Task_Scheduler()`)：
```c
void Task_Scheduler(void)
{
    RealTime_Task();  // 实时任务（每次都执行）
    
    // 检查Sensor_Task事件标志
    if(taskScheduler.Sensor_Task.eventStatus == true)
    {
        taskScheduler.Sensor_Task.eventStatus = false;  // 清除标志
        Sensor_Execute();  // 执行传感器采集
    }
    
    // 同理处理其他任务...
}
```

**调度时序图**：
```
时间轴(ms):  0   1   2   3   4   5   6   7   8   9   10  ...  100
           │   │   │   │   │   │   │   │   │   │   │        │
SysTick中断 ↓   ↓   ↓   ↓   ↓   ↓   ↓   ↓   ↓   ↓   ↓        ↓
           
Sensor_Task ●   ●   ●   ●   ●   ●   ●   ●   ●   ●   ●   ...  ●  (每1ms)
Actuator    ●       ●       ●       ●       ●       ●   ...  ●  (每5ms)
Action      ●   ●   ●   ●   ●   ●   ●   ●   ●   ●   ●   ...  ●  (每1ms)
Extern          ●                       ●               ...  ●  (每50ms)
Comm                                                    ...  ●  (每100ms)
```

### 3.3 五大任务详解

#### 3.3.1 Sensor_Task (传感器任务)

**文件位置**：`APP/Sensor_Task.c/h`

**执行周期**：1ms（可在`Task_Init()`中修改）

**主要功能**：
```c
void Sensor_Execute(void)
{
    Sensor_TimeCnt++;  // 任务时间计数器
    
    // 根据宏定义条件编译，只执行已使能的传感器
    #if DHT11_ENABLE == _enable_
        if(Sensor_TimeCnt % DHT11_RUN_SPACE == 0) {
            DHT11_GetData();  // 每1000ms读取一次DHT11
        }
    #endif
    
    #if BH1750_ENABLE == _enable_
        if(Sensor_TimeCnt % BH1750_RUN_SPACE == 0) {
            BH1750_GetData();  // 每50ms读取一次BH1750
        }
    #endif
    
    // 其他传感器同理...
}
```

**数据存储方式**：
- 每个传感器的数据定义为全局变量
- 在`Sensor_Task.c`中定义，在`Sensor_Task.h`中用`extern`声明
- 其他任务可直接访问

示例：
```c
// Sensor_Task.c中
#if DHT11_ENABLE == _enable_
    DHT11_Data_TypeDef DHT11_Data;  // 定义全局变量
#endif

// Sensor_Task.h中
#if DHT11_ENABLE == _enable_
    extern DHT11_Data_TypeDef DHT11_Data;  // 外部声明
#endif

// Action_Task.c中使用
if(DHT11_Data.temp_int > 30) {
    // 温度过高处理
}
```

#### 3.3.2 Actuator_Task (执行器任务)

**文件位置**：`APP/Actuator_Task.c/h`

**执行周期**：5ms

**主要功能**：
- 执行器状态更新
- 步进电机状态机
- PWM输出更新

**控制接口设计**：
采用函数指针结构体，提供统一的控制接口：

```c
// 继电器控制器 (Actuator_Task.h)
typedef struct {
    uint8_t (*RunState)(RELAY_Number);  // 查询状态
    void (*Stop)(RELAY_Number);         // 关闭
    void (*Start)(RELAY_Number);        // 开启
} Relay_Operations;

extern Relay_Operations Relay_Ctrler;

// 使用方法
Relay_Ctrler.Start(RELAY_1);           // 开启继电器1
uint8_t state = Relay_Ctrler.RunState(RELAY_1);  // 查询状态
Relay_Ctrler.Stop(RELAY_1);            // 关闭继电器1
```

#### 3.3.3 Comm_Task (通信任务)

**文件位置**：`APP/Comm_Task.c/h`

**执行周期**：100ms

**支持的通信方式**：
- WiFi (ESP01S)：串口通信，支持OneNET云平台
- 蓝牙 (HC05)：串口通信
- Zigbee：串口通信
- LoRa：串口通信
- NRF24L01：SPI通信
- 红外遥控：捕获中断

**WiFi数据处理**：
```c
typedef struct {
    __IO uint8_t Update_Flag;         // 接收到新数据标志
    __IO uint8_t Led_State;           // LED控制命令
    __IO uint8_t Led_State_Flag;      // LED状态更新标志
    // ...其他控制字段
} WIFI_Operations;

// 在Comm_Task中处理接收数据
if(WIFI_Ctrler.Update_Flag) {
    WIFI_Ctrler.Update_Flag = 0;
    // 解析命令，设置对应标志位
}

// 在Action_Task中响应
if(WIFI_Ctrler.Led_State_Flag) {
    WIFI_Ctrler.Led_State_Flag = 0;
    if(WIFI_Ctrler.Led_State) {
        LED_On();
    } else {
        LED_Off();
    }
}
```

#### 3.3.4 Extern_Task (扩展任务)

**文件位置**：`APP/Extern_Task.c/h`

**执行周期**：50ms

**支持的模块**：
- DS1302实时时钟
- JQ8900/JQ6500/JR6001语音播放模块
- ASRPRO语音识别模块

#### 3.3.5 Action_Task (动作任务)

**文件位置**：`APP/Action_Task.c/h`

**执行周期**：1ms

**核心功能**：
1. **按键处理** - 支持短按、长按、连按三种事件
2. **菜单管理** - OLED/LCD菜单切换
3. **控制逻辑** - 根据传感器数据控制执行器
4. **数据处理** - 数据计算和判断

**按键事件识别**：
```c
void Action_Execute(void)
{
    Action_Ctrl.Run_TimeStamp++;
    
    // 获取三种按键事件
    Action_Ctrl.Key_ShortValue = Key_Scan(SHORT_PRESS);    // 短按
    Action_Ctrl.Key_LongValue = Key_Scan(LONG_PRESS);      // 长按
    Action_Ctrl.Key_RepeatValue = Key_Scan(REPEAT_PRESS);  // 连按
    
    Action_Key_Process();  // 处理按键
    
    // 每100ms刷新一次OLED
    if(Action_Ctrl.Run_TimeStamp % MENU_UPDATE_SPACE == 0) {
        Action_OLED_Update();
    }
    
    // 延迟2秒后执行控制逻辑（避免初始化时误触发）
    if(Action_Ctrl.Limit_Flag) {
        Action_Limit_Press();  // 阈值控制逻辑
    }
    
    Action_Data_Press();  // 数据处理逻辑
}
```

**控制逻辑示例** (`Action_Limit_Press()`)：
```c
void Action_Limit_Press(void)
{
    // 示例：温度控制
    #if DHT11_ENABLE == _enable_ && RELAY_ENABLE == _enable_
        if(DHT11_Data.temp_int > 30) {
            Relay_Ctrler.Start(RELAY_1);  // 温度>30°C，开风扇
        } else if(DHT11_Data.temp_int < 25) {
            Relay_Ctrler.Stop(RELAY_1);   // 温度<25°C，关风扇
        }
    #endif
    
    // 示例：光照控制
    #if LDR_ENABLE == _enable_ && LED_MODULE_ENABLE == _enable_
        if(LDR_Lux < 500) {
            LEDM_Ctrler.Start();  // 光照<500，开灯
        } else {
            LEDM_Ctrler.Stop();   // 光照>=500，关灯
        }
    #endif
}
```

### 3.4 实时任务 (RealTime_Task)

**执行时机**：每次主循环都执行（不受任务调度控制）

**用途**：处理高实时性需求的任务

```c
void RealTime_Task(void)
{
    MyRTC_ReadTime();  // 每次都更新RTC时间
    
    #if USART_LOG_ENABLE == _enable_
        // 串口日志数据处理
        if(Usart_Log_Handler.Rx_DataFlag == 1) {
            // 立即处理接收数据
        }
    #endif
    
    #if WIFI_ENABLE == _enable_
        // WiFi数据解析
        if(WIFI_GetRxCompleteFlag() == WIFI_OK) {
            WIFI_ParseRxData();  // 立即解析
        }
    #endif
}
```

---

## 4. 快速使用

### 4.1 环境搭建

**必需软件**：
1. Keil MDK-ARM V5.x
   - 下载地址：https://www.keil.com/
   - 需要安装STM32F1系列的Device Pack

2. ST-Link驱动
   - 下载地址：https://www.st.com/

3. 串口调试工具（可选）
   - 推荐：SSCOM、PuTTY、Tera Term

**硬件连接**：
```
ST-Link    →  STM32F103C8
─────────────────────────
3.3V       →  3.3V
GND        →  GND
SWDIO      →  SWDIO (PA13)
SWCLK      →  SWCLK (PA14)
```

### 4.2 第一个程序：OLED显示

**目标**：在OLED上显示"Hello STM32"

**步骤1**：打开工程
- 双击 `project.uvprojx`

**步骤2**：编译
- 按 `F7` 或点击菜单 `Project -> Build Target`
- 确认编译成功：`0 Error(s), 0 Warning(s)`

**步骤3**：下载
- 按 `F8` 或点击菜单 `Flash -> Download`
- 等待提示 `Application running...`

**步骤4**：验证
- OLED屏幕应该显示菜单界面
- 按KEY1可以切换菜单页

### 4.3 添加DHT11温湿度传感器

**硬件连接**：
```
DHT11      →  STM32
─────────────────────
VCC        →  3.3V
GND        →  GND
DATA       →  参考 BSP/Sensor/dht11.h 中的定义
```

**软件配置**：

**步骤1**：使能DHT11模块
```c
// 打开文件: APP/Sensor_Task.h
// 找到第16行附近
#define DHT11_ENABLE    _enable_    // 改为 _enable_
```

**步骤2**：检查引脚配置（如需修改）
```c
// 打开文件: BSP/Sensor/dht11.h
#define DHT11_GPIO_PORT     GPIOA        // 端口
#define DHT11_GPIO_PIN      GPIO_Pin_0   // 引脚
```

**步骤3**：编译下载
- 按 `F7` 编译
- 按 `F8` 下载

**步骤4**：查看数据
- OLED会自动显示温湿度数据
- 数据每1秒更新一次（由`DHT11_RUN_SPACE`定义）

**步骤5**：在代码中使用数据
```c
// 在 APP/Action_Task.c 的 Action_Limit_Press() 函数中添加
#if DHT11_ENABLE == _enable_
    uint8_t temp = DHT11_Data.temp_int;     // 温度整数部分
    uint8_t humi = DHT11_Data.humi_int;     // 湿度整数部分
    
    // 温度显示在串口
    #if USART_LOG_ENABLE == _enable_
        USART_LOG_Printf("Temp: %d°C, Humi: %d%%\r\n", temp, humi);
    #endif
#endif
```

### 4.4 添加继电器控制

**硬件连接**：
```
继电器模块  →  STM32
─────────────────────
VCC        →  5V (或3.3V)
GND        →  GND
IN         →  参考 BSP/Actuator/relay.h
```

**软件配置**：

**步骤1**：使能继电器
```c
// 文件: APP/Actuator_Task.h
#define RELAY_ENABLE    _enable_
```

**步骤2**：检查引脚（如需修改）
```c
// 文件: BSP/Actuator/relay.h
// 查看并修改继电器引脚定义
```

**步骤3**：控制继电器
```c
// 在 APP/Action_Task.c 中
Relay_Ctrler.Start(RELAY_1);  // 开启继电器1
delay_ms(1000);
Relay_Ctrler.Stop(RELAY_1);   // 关闭继电器1
```

### 4.5 实现温控风扇

**组合使用DHT11和继电器**：

```c
// 在 APP/Action_Task.c 的 Action_Limit_Press() 函数中
void Action_Limit_Press(void)
{
    #if DHT11_ENABLE == _enable_ && RELAY_ENABLE == _enable_
        static uint8_t relay_state = 0;
        
        // 温度高于30度，开启风扇
        if(DHT11_Data.temp_int > 30 && relay_state == 0) {
            Relay_Ctrler.Start(RELAY_1);
            relay_state = 1;
        }
        // 温度低于25度，关闭风扇（滞回控制，防止频繁开关）
        else if(DHT11_Data.temp_int < 25 && relay_state == 1) {
            Relay_Ctrler.Stop(RELAY_1);
            relay_state = 0;
        }
    #endif
}
```

**工作原理**：
1. `Action_Task`每1ms执行一次
2. 每2秒后开始执行`Action_Limit_Press()`
3. 读取`DHT11_Data.temp_int`温度值
4. 根据温度控制继电器
5. 使用滞回控制避免在阈值附近频繁切换

---

## 5. 核心机制详解

### 5.1 宏定义配置机制

**原理**：使用C语言的条件编译特性

```c
// 在 User/main.h 中定义
#define _enable_    1
#define _disable_   0

// 在各Task.h中配置
#define DHT11_ENABLE    _disable_   // 默认关闭

// 条件编译
#if DHT11_ENABLE == _enable_
    // 这部分代码只有在使能时才会编译
    extern DHT11_Data_TypeDef DHT11_Data;
    void DHT11_Init(void);
#endif
```

**优点**：
- 未使能的模块不占用Flash和RAM
- 编译时确定，运行效率高
- 避免引脚冲突

**使用规范**：
1. 所有模块默认为`_disable_`
2. 需要使用时改为`_enable_`
3. 修改后需要重新编译

### 5.2 ADC采集优化

**技术方案**：DMA + 扫描模式 + 均值滤波

**配置参数** (`System/adcx.h`)：
```c
#define ADC_CH_NUM      10      // ADC通道数：CH0-CH9
#define ADC_SAMPLE_NUM  100     // 每通道采样次数
```

**数据存储**：
```c
uint16_t ADC_ConvertedValue[ADC_CH_NUM * ADC_SAMPLE_NUM];

// 数据排列方式：
// ADC_ConvertedValue[0]   = CH0第1次采样
// ADC_ConvertedValue[10]  = CH0第2次采样
// ADC_ConvertedValue[20]  = CH0第3次采样
// ...
// ADC_ConvertedValue[1]   = CH1第1次采样
// ADC_ConvertedValue[11]  = CH1第2次采样
```

**读取平均值示例**：
```c
// 读取通道0的平均值
uint32_t sum = 0;
for(int i = 0; i < ADC_SAMPLE_NUM; i++) {
    sum += ADC_ConvertedValue[i * ADC_CH_NUM + 0];
}
uint16_t average = sum / ADC_SAMPLE_NUM;

// 转换为电压 (3.3V参考)
float voltage = (average / 4096.0) * 3.3;
```

**工作流程**：
```
1. DMA自动从ADC_DR寄存器读取数据
2. 存储到ADC_ConvertedValue数组
3. 扫描10个通道，每个通道采样100次
4. CPU无需干预，减少中断次数
5. 软件读取时计算平均值
```

### 5.3 按键处理机制

**三种按键事件**：
- **SHORT_PRESS**：短按（按下后快速释放）
- **LONG_PRESS**：长按（按住超过一定时间）
- **REPEAT_PRESS**：连按（长按后持续触发）

**实现原理** (`HardWare/KEY.c`)：
```c
// 在SysTick中断中每1ms调用一次
void Key_Tick(void)
{
    // 读取按键物理状态
    // 状态机判断
    // 更新按键事件
}

// 在Action_Task中读取
uint8_t key = Key_Scan(SHORT_PRESS);
if(key == KEY1_PRESS) {
    // 处理KEY1短按事件
}
```

**消抖机制**：
- 软件消抖，连续多次读取相同状态才认为有效
- 时间基准：1ms（SysTick中断）

### 5.4 中断优先级配置

**NVIC优先级分组**：
```c
// System/sys.c
NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);
// 分组2：2位抢占优先级 + 2位响应优先级
```

**优先级分配**：

| 中断源 | 抢占优先级 | 响应优先级 | 说明 |
|--------|----------|----------|------|
| SysTick | 0 | 0 | 最高，系统心跳 |
| USART (WiFi) | 1 | 0 | 通信数据接收 |
| USART (Log) | 2 | 0 | 日志输出 |
| ADC_DMA | 2 | 1 | DMA传输完成 |
| TIMx (PWM) | 3 | 0 | PWM更新 |

**规则**：
- 数值越小，优先级越高
- 抢占优先级高的可以打断抢占优先级低的
- 响应优先级只影响挂起时的执行顺序

### 5.5 Flash存储机制

**用途**：保存配置参数，断电不丢失

**接口函数** (`System/Store.h`)：
```c
void Store_Init(void);                    // 初始化
void Store_Save(uint32_t addr, uint32_t data);  // 写入
uint32_t Store_Read(uint32_t addr);       // 读取
```

**使用示例**：
```c
// 保存温度阈值
Store_Save(0, 30);  // 地址0保存30

// 读取温度阈值
uint32_t threshold = Store_Read(0);

// 在系统初始化时恢复配置
void Task_Init(void) {
    Store_Init();
    uint32_t saved_value = Store_Read(0);
    if(saved_value != 0xFFFFFFFF) {  // 检查是否有效
        // 使用saved_value
    }
}
```

---

## 6. 模块配置说明

### 6.1 传感器模块配置

**配置文件**：`APP/Sensor_Task.h`

**完整列表**：

#### 数字IO传感器
```c
#define GATE_GUARD_ENABLE   _disable_   // MC38门磁
#define HW_ENABLE           _disable_   // TRCT5000循迹
#define BODY_HW_ENABLE      _disable_   // HC-SR505人体红外
#define SW420_ENABLE        _disable_   // SW420震动
#define COUNT_ENABLE        _disable_   // 计数传感器
```

#### 单总线传感器
```c
#define DHT11_ENABLE        _disable_   // 温湿度（需1个IO）
#define DS18B20_ENABLE      _disable_   // 温度（需1个IO）
```

#### ADC传感器
```c
#define LDR_ENABLE          _disable_   // 光敏
#define AUDIO_ENABLE        _disable_   // 声音
#define IR_ENABLE           _disable_   // 红外
#define BATTERY_ENABLE      _disable_   // 电池电量
#define TS_ENABLE           _disable_   // 土壤湿度
#define XINLV_ENABLE        _disable_   // 心率（需ADC2+TIM3）
#define MQ2_ENABLE          _disable_   // 烟雾浓度
#define MQ3_ENABLE          _disable_   // 酒精浓度
#define MQ4_ENABLE          _disable_   // 甲烷浓度
#define MQ7_ENABLE          _disable_   // 一氧化碳
#define MQ135_ENABLE        _disable_   // 空气质量
#define FSR402_ENABLE       _disable_   // 薄膜压力
#define PM25_ENABLE         _disable_   // 粉尘浓度（需ADC+1个IO）
#define WATER_ENABLE        _disable_   // 水位
#define RAIN_ENABLE         _disable_   // 雨滴
#define TDS_ENABLE          _disable_   // 水质
#define TS300B_ENABLE       _disable_   // 角度
#define PH_ENABLE           _disable_   // PH值
#define MS1100_ENABLE       _disable_   // 称重
```

#### I2C传感器
```c
#define BH1750_ENABLE       _disable_   // 光照强度（需2个IO）
#define ADXL345_ENABLE      _disable_   // 加速度（需2个IO）
#define MAX30102_ENABLE     _disable_   // 心率血氧（需2个IO+中断）
#define BMP280_ENABLE       _disable_   // 气压高度（需2个IO）
#define CCS811_ENABLE       _disable_   // 空气质量（需2个IO，WAK需低电平）
#define MPU6050_ENABLE      _disable_   // 六轴姿态（需2个IO）
#define MLX90614_ENABLE     _disable_   // 红外温度（需2个IO）
#define INA226_ENABLE       _disable_   // 电流电压（需2个IO）
#define SHT30_ENABLE        _disable_   // 温湿度（需2个IO）
#define SGP30_ENABLE        _disable_   // 空气质量（需2个IO）
#define ENCODER_ENABLE      _disable_   // EC11编码器（需2个IO）
```

#### 串口传感器
```c
#define JW01_ENABLE         _disable_   // 激光测距（USART3）
#define JW013_ENABLE        _disable_   // 激光粉尘（USART3）
#define AS608_ENABLE        _disable_   // 指纹识别（USART3+1个IO+TIM）
#define GPS_ENABLE          _disable_   // GPS定位（USART3）
#define D01_ENABLE          _disable_   // 粉尘浓度（USART3）
```

#### 其他传感器
```c
#define HX711_ENABLE        _disable_   // 称重（需2个IO）
#define SR04_ENABLE         _disable_   // 超声波测距（需1个IO+捕获通道）
#define MFRC522_ENABLE      _disable_   // RFID刷卡（SPI+RST，需4个IO）
#define BUTTON44_ENABLE     _disable_   // 4x4矩阵按键（需8个IO）
```

**配置示例**：
```c
// 同时使用多个传感器
#define DHT11_ENABLE        _enable_    // 温湿度
#define BH1750_ENABLE       _enable_    // 光照
#define SR04_ENABLE         _enable_    // 超声波
```

**注意事项**：
1. I2C传感器共用同一I2C总线（默认PB8/PB9）
2. 串口传感器默认使用USART3，可修改
3. ADC传感器注意通道分配，避免冲突
4. 检查引脚是否冲突

### 6.2 执行器模块配置

**配置文件**：`APP/Actuator_Task.h`

**完整列表**：
```c
#define RELAY_ENABLE            _disable_    // 继电器（1个IO/继电器）
#define BEEP_ENABLE             _disable_    // 蜂鸣器（1个IO）
#define FAN_ENABLE              _disable_    // 风扇（1个IO+继电器）
#define BUMP_ENABLE             _disable_    // 水泵（1个IO+继电器）
#define JSQ_ENABLE              _disable_    // 加湿器（1个IO+继电器）
#define PTC_ENABLE              _disable_    // PTC加热（1个IO+继电器）
#define TEC_ENABLE              _disable_    // TEC制冷（1个IO+继电器）
#define LED_ARRAY_ENABLE        _disable_    // LED灯阵（1个IO/LED）
#define LED_MODULE_ENABLE       _disable_    // LED模块（1个PWM）
#define SERVO_ENABLE            _disable_    // 舵机（1个PWM）
#define STEPMOTOR_ENABLE        _disable_    // 步进电机（4个IO+TIM1/2/3/4）
#define TB6612_ENABLE           _disable_    // 电机驱动（4个IO+2个PWM）
#define SHAKE_MOTOR_ENABLE      _disable_    // 震动电机（1个IO）
```

### 6.3 通信模块配置

**配置文件**：`APP/Comm_Task.h`

```c
#define IR_REMOTE_ENABLE        _disable_    // 红外遥控（1个IO+TIMx）
#define WIFI_ENABLE             _disable_    // ESP01S（USART1/2/3）
#define HC05_ENABLE             _disable_    // 蓝牙（USART1/2/3）
#define ZIGBEE_ENABLE           _disable_    // Zigbee（USART1/2/3）
#define LORA_ENABLE             _disable_    // LoRa（USART1/2/3）
#define NRF24L01_ENABLE         _disable_    // 2.4G无线（SPI+4个IO+1个CE）
```

### 6.4 扩展模块配置

**配置文件**：`APP/Extern_Task.h`

```c
#define DS1302_ENABLE       _disable_    // 实时时钟（需3个IO）
#define JQ8900_ENABLE       _disable_    // 语音播放（1个IO或串口）
#define JQ6500_ENABLE       _disable_    // 语音播放（USART1/2/3）
#define JR6001_ENABLE       _disable_    // 语音播放（USART1/2/3）
#define ASRPRO_ENABLE       _disable_    // 语音识别（USART1/2/3）
```

### 6.5 全局配置

**配置文件**：`User/main.h`

```c
#define _enable_    1       // 使能标志
#define _disable_   0       // 禁用标志

#define LCD_ENABLE          _disable_    // LCD显示（1.8寸）
#define USART_LOG_ENABLE    _disable_    // 串口日志
```

---

## 7. 数据流分析

### 7.1 数据采集流程

```
硬件传感器
    ↓ (物理信号)
GPIO/ADC/I2C/SPI/USART (外设读取)
    ↓
BSP驱动层 (dht11.c, bh1750.c...)
    ↓ (调用驱动API)
Sensor_Task (Sensor_Execute)
    ↓ (存储到全局变量)
全局数据变量 (DHT11_Data, Light_Value...)
    ↓ (其他任务访问)
Action_Task / Comm_Task (使用数据)
    ↓ (控制决策)
Actuator_Task (执行控制)
    ↓
硬件执行器
```

### 7.2 控制流程

**示例：温控风扇系统**

```
系统启动
  ↓
main() 初始化
  ├─ Task_Init()
  │   ├─ Sensor_Init() → DHT11_Init()
  │   └─ Actuator_Init() → Relay_Init()
  ↓
while(1) { Task_Scheduler() }
  ↓
SysTick中断 (每1ms)
  ├─ time_cnt++
  ├─ Sensor_Task.eventStatus = true (每1ms)
  └─ Actuator_Task.eventStatus = true (每5ms)
  ↓
Task_Scheduler()
  ├─ Sensor_Execute()
  │   └─ DHT11_GetData() (每1000ms)
  │       └─ DHT11_Data.temp_int = 32 (读取温度)
  ├─ Action_Execute()
  │   └─ Action_Limit_Press()
  │       └─ if(DHT11_Data.temp_int > 30)
  │           Relay_Ctrler.Start(RELAY_1) (开风扇)
  └─ Actuator_Execute()
      └─ 更新继电器状态
```

### 7.3 通信数据流

**WiFi上传数据流程**：
```
Sensor_Task采集数据 (DHT11_Data.temp_int = 28)
    ↓
Comm_Task (每100ms)
    ↓
WIFI_SendData()
    ↓
格式化数据: {"temp":28,"humi":65}
    ↓
USART发送到ESP01S
    ↓
ESP01S上传到OneNET云平台
```

**WiFi接收控制流程**：
```
OneNET云平台下发指令
    ↓
ESP01S通过USART接收
    ↓
USART中断接收数据
    ↓
RealTime_Task检测到完整帧
    ↓
WIFI_ParseRxData() 解析指令
    ↓
设置标志: WIFI_Ctrler.Led_State_Flag = 1
    ↓
Action_Task检测标志
    ↓
执行控制: LED_On() / LED_Off()
```

---

## 8. 常见问题

### Q1: 编译报错"undefined reference"

**原因**：缺少源文件或未正确添加到工程

**解决方法**：
1. 检查对应的`.c`文件是否已添加到Keil工程
2. 右键项目 → `Manage Project Items` → 确认文件在列表中
3. 检查头文件路径：`C/C++` → `Include Paths`

### Q2: 下载后程序不运行

**排查步骤**：
1. **检查电源**：LED是否亮？
2. **检查下载**：Keil是否提示"Application running"？
3. **复位芯片**：按一下RESET按钮
4. **检查BOOT引脚**：BOOT0应接GND
5. **重新下载**：擦除Flash后重新下载

### Q3: OLED不显示

**排查步骤**：
1. **检查接线**：
   - VCC → 3.3V (不是5V!)
   - GND → GND
   - SCL → PB8
   - SDA → PB9

2. **检查I2C地址**：
   ```c
   // OLED.h中检查I2C地址
   #define OLED_ADDRESS  0x78  // 或0x7A，根据模块而定
   ```

3. **检查是否使能LCD**：
   ```c
   // User/main.h中
   #define LCD_ENABLE  _disable_  // 应该是_disable_
   ```

### Q4: 传感器数据不更新或不准确

**DHT11不工作**：
1. 确认使能：`DHT11_ENABLE == _enable_`
2. 检查引脚配置：`BSP/Sensor/dht11.h`
3. 检查接线：DATA线需要上拉电阻（4.7K-10K）
4. 供电：VCC必须是稳定的3.3V或5V

**I2C传感器不工作**：
1. 检查I2C引脚是否冲突（多个I2C设备共用）
2. 使用I2C扫描程序检测设备地址
3. 确认上拉电阻（2.2K-4.7K）

**ADC数据跳动**：
1. ADC已使用100次均值滤波，仍跳动说明硬件问题
2. 检查模拟地是否良好
3. 增加硬件滤波电容（0.1uF）

### Q5: 如何添加自己的控制逻辑？

**推荐位置**：`APP/Action_Task.c` 中的 `Action_Limit_Press()` 函数

```c
void Action_Limit_Press(void)
{
    // 在这里添加你的控制逻辑
    
    // 示例1：温度阈值控制
    #if DHT11_ENABLE == _enable_
        if(DHT11_Data.temp_int > 30) {
            // 温度过高的处理
        }
    #endif
    
    // 示例2：多条件判断
    #if DHT11_ENABLE == _enable_ && LDR_ENABLE == _enable_
        if(DHT11_Data.temp_int > 30 && LDR_Lux < 500) {
            // 温度高且光线暗
        }
    #endif
}
```

### Q6: 串口日志如何使用？

**使能串口日志**：
```c
// User/main.h中
#define USART_LOG_ENABLE    _enable_
```

**硬件连接**：
```
USB转TTL    →  STM32
───────────────────────
TXD         →  PA10 (USART1_RX)
RXD         →  PA9  (USART1_TX)
GND         →  GND
```

**配置串口工具**：
- 波特率：115200
- 数据位：8
- 停止位：1
- 校验：无

**使用日志函数**：
```c
// 在任意位置调用
USART_LOG_Printf("Temperature: %d\r\n", DHT11_Data.temp_int);
USART_LOG_SendString("Hello World\r\n");
```

### Q7: 如何修改任务执行周期？

**位置**：`System/Task.c` 的 `Task_Init()` 函数

```c
void Task_Init(void)
{
    // ...
    
    // 修改传感器任务周期为100ms
    taskScheduler.Sensor_Task.eventSpace = 100;  // 原1ms
    
    // 修改执行器任务周期为10ms
    taskScheduler.Actuator_Task.eventSpace = 10;  // 原5ms
    
    // ...
}
```

**注意**：
- 周期单位：毫秒(ms)
- 不要设置过小（<1ms），会影响其他任务
- 传感器模块内部有自己的采集间隔（如`DHT11_RUN_SPACE`）

### Q8: 多个模块同时使用引脚冲突怎么办？

**解决方案**：

1. **查看引脚定义**：检查各模块的`.h`文件
2. **修改引脚**：在对应的`.h`文件中修改端口和引脚
3. **禁用JTAG**：本固件已禁用，释放PA15/PB3/PB4
4. **使用IO复用**：部分功能可共用引脚（如PWM通道）

**示例**：修改DHT11引脚避免冲突
```c
// BSP/Sensor/dht11.h
#define DHT11_GPIO_PORT     GPIOB       // 改为GPIOB
#define DHT11_GPIO_PIN      GPIO_Pin_10  // 改为PB10
```

### Q9: 如何保存数据到Flash？

**使用Store模块**：

```c
// 保存数据
Store_Save(0, 30);  // 地址0保存数据30

// 读取数据
uint32_t data = Store_Read(0);

// 检查数据有效性
if(data != 0xFFFFFFFF) {  // Flash擦除后默认0xFFFFFFFF
    // 数据有效
    uint8_t threshold = (uint8_t)data;
}
```

**注意事项**：
- Flash擦写次数有限（约10000次）
- 不要频繁写入，建议只在配置改变时写入
- 读取无限制

### Q10: 如何实现定时任务？

**方法1**：使用任务内部计数器
```c
// 在Sensor_Task.c中
void Sensor_Execute(void)
{
    static uint32_t timer = 0;
    timer++;
    
    if(timer >= 5000) {  // 5000 * 1ms = 5秒
        timer = 0;
        // 执行定时任务
    }
}
```

**方法2**：使用Action_Task时间戳
```c
// 在Action_Task.c中
void Action_Execute(void)
{
    if(Action_Ctrl.Run_TimeStamp % 5000 == 0) {  // 每5秒
        // 执行定时任务
    }
}
```

---

## 附录A：文件结构详解

```
工程根目录/
├── APP/                        # 应用层 - 任务逻辑
│   ├── Sensor_Task.c/h         # 传感器任务
│   ├── Actuator_Task.c/h       # 执行器任务
│   ├── Comm_Task.c/h           # 通信任务
│   ├── Extern_Task.c/h         # 扩展任务
│   └── Action_Task.c/h         # 动作任务
│
├── BSP/                        # 板级支持包 - 驱动层
│   ├── Sensor/                 # 传感器驱动（60+个.c/.h文件）
│   ├── Actuator/               # 执行器驱动（13+个.c/.h文件）
│   ├── Comm/                   # 通信驱动（6+个.c/.h文件）
│   └── Extern/                 # 扩展驱动（5+个.c/.h文件）
│
├── HardWare/                   # 硬件层 - 基础硬件
│   ├── KEY.c/h                 # 按键驱动
│   ├── LED.c/h                 # LED驱动
│   ├── OLED.c/h                # OLED驱动
│   └── lcd.c/h                 # LCD驱动
│
├── System/                     # 系统层 - 核心功能
│   ├── Task.c/h                # 任务调度器
│   ├── sys.c/h                 # 系统功能（延时、IO位操作）
│   ├── adcx.c/h                # ADC采集（DMA方式）
│   ├── MyRTC.c/h               # RTC实时时钟
│   ├── Store.c/h               # Flash存储
│   └── usart_log.c/h           # 串口日志
│
├── Library/                    # STM32标准外设库
│   ├── stm32f10x_gpio.c/h      # GPIO库
│   ├── stm32f10x_usart.c/h     # USART库
│   ├── stm32f10x_i2c.c/h       # I2C库
│   ├── stm32f10x_spi.c/h       # SPI库
│   ├── stm32f10x_adc.c/h       # ADC库
│   ├── stm32f10x_tim.c/h       # TIM库
│   └── misc.c/h                # NVIC、SysTick等
│
├── Start/                      # 启动文件
│   ├── core_cm3.c/h            # Cortex-M3核心
│   ├── startup_stm32f10x_md.s  # 启动汇编（中容量）
│   ├── stm32f10x.h             # 寄存器定义
│   └── system_stm32f10x.c/h    # 系统初始化
│
├── User/                       # 用户程序
│   ├── main.c                  # 主函数
│   └── main.h                  # 全局配置
│
├── Middlewares/                # 中间件
│   └── cJSON.c/h               # JSON解析库
│
├── Doc/                        # 文档
│   └── Note.txt                # 版本更新日志
│
└── project.uvprojx             # Keil工程文件
```

---

## 附录B：技术支持

**开发者联系方式**：
- **Bilibili**：科创电子 (https://space.bilibili.com/2104044659)
- **CSDN**：科创电子工作室 (https://blog.csdn.net/qq_67404238)
- **微信**：kcdz688
- **在线文档**：https://kity43r8u9s.feishu.cn/wiki/RY1vwHotPizq24kcHdzcxP0GnOf

**工作时间**：周一至周六 8:00-20:00

**技术服务**：
- 毕业设计指导
- 定制开发
- 疑难问题解答
- 代码调试支持

---

## 附录C：版本更新历史

### V1.2 (2025-12-30)
- ✅ 新增ADXL345加速度传感器驱动
- ✅ 实现倾斜检测和计步功能
- ✅ 新增震动电机驱动
- ✅ 新增LCD驱动（1.8寸彩屏）
- ✅ 新增电池电量读取模块

### V1.1
- ✅ 新增PulseSensor心率传感器
- ✅ 支持心率波形OLED实时显示

### V1.0
- ✅ MAX30102血氧传感器优化
  - 重新设计血氧算法
  - 增加中断标志
  - 优化任务执行效率
  - 减少内存占用
- ✅ ADC采集优化
  - 改用DMA传输方式
  - 扫描模式连续采集
  - 100次采样求平均值
- ✅ ESP01S WiFi模块优化
  - 简化模块配置
  - 优化使用方法
  - 添加文件分发功能

---

**文档版本**：V1.0  
**编写日期**：2026-1-9  
**适用固件版本**：V1.2

---

*本文档持续更新中，如有疑问请联系作者*
