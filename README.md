# STM32F407 OTA 升级系统

## 项目概述

本项目是一个基于STM32F407微控制器的在线OTA（Over-The-Air）升级系统，由两个主要部分组成：

1. **OAT_BOOT** - 引导加载程序(Bootloader)，负责接收、验证和更新固件
2. **DTA_APP** - 主应用程序，用户正常运行的应用程序固件

## 系统架构

### 内存布局

系统采用双固件分区设计，利用STM32F407的512KB闪存：

- **Bootloader区域**：0x0800 0000 - 0x0800 4000 (32KB)
- **应用程序区域**：0x0800 4000 - 0x0808 0000 (496KB)

### 工作流程

1. **启动流程**：
   - 上电后，系统首先运行Bootloader (OAT_BOOT)
   - Bootloader检查更新标志(update_flag)
   - 如果更新标志为0xA5，则进入升级模式
   - 否则，跳转到应用程序(DTA_APP)执行

2. **升级流程**：
   - Bootloader通过UART接收新的固件
   - 使用自定义协议进行数据包传输和校验
   - 接收完成后，将新固件写入应用程序区域
   - 验证完成后，更新更新标志并重启系统

## 关键模块

### 1. Bootloader (OAT_BOOT)

#### 核心功能
- 固件接收与验证
- Flash擦除与编程
- 应用程序跳转
- 错误处理与恢复

#### 主要组件
- **UART通信模块** (`bsp_uart.c/h`)：实现自定义通信协议，支持DMA传输
- **队列管理** (`queue.c/h`)：环形队列实现，用于数据包缓冲
- **Flash操作** (`bsp_flash.c/h`)：提供Flash擦除、写入和校验功能
- **应用程序跳转**：通过修改栈指针和程序计数器跳转到应用程序

#### 通信协议
数据包格式：
```
[包头(0xAA)][数据长度][数据内容][校验和][包尾(0x55)]
```

### 2. 应用程序 (DTA_APP)

#### 功能
- 正常业务逻辑执行
- 触发升级流程
- 系统状态监控

#### 升级触发机制
- 应用程序运行超过10秒后，设置更新标志(update_flag = 0xA5)
- 系统复位后，Bootloader检测到更新标志，进入升级模式

## 开发环境

- **MCU**: STM32F407VETx
- **开发工具**: STM32CubeIDE
- **构建系统**: CMake
- **编程语言**: C

## 目录结构

```
OTA/
├── DTA_APP/           # 应用程序
│   ├── Core/          # 核心源码
│   ├── Drivers/       # STM32 HAL驱动
│   └── cmake/         # 构建配置
├── OAT_BOOT/          # Bootloader
│   ├── Core/          # 核心源码
│   │   ├── lib/       # 自定义库
│   │   │   ├── uart/ # UART通信
│   │   │   ├── queue/ # 队列实现
│   │   │   └── flash/ # Flash操作
│   ├── Drivers/       # STM32 HAL驱动
│   └── cmake/         # 构建配置
└── README.md          # 项目说明文档
```

## 编译与烧录

### 编译项目

1. 确保已安装CMake和ARM GCC工具链
2. 使用以下命令编译项目：

```bash
# 编译Bootloader
cd OAT_BOOT
mkdir build && cd build
cmake .. -G "Unix Makefiles"
make

# 编译应用程序
cd ../../DTA_APP
mkdir build && cd build
cmake .. -G "Unix Makefiles"
make
```

### 烧录固件

1. 首先烧录Bootloader到0x0800 0000地址
2. 然后烧录应用程序到0x0800 4000地址

## 使用说明

### 固件升级流程

1. 准备升级固件（DTA_APP生成的hex或bin文件）
2. 通过UART连接STM32开发板
3. 使用串口工具发送升级命令和数据
4. Bootloader接收并验证固件
5. 验证通过后，系统自动重启并运行新固件

### 串口参数

- 波特率：根据bsp_uart.c中的配置
- 数据位：8
- 停止位：1
- 校验位：无
- 流控制：无

## 注意事项

1. 升级过程中请勿断电，否则可能导致系统变砖
2. Bootloader区域(前32KB)不应随意修改，以免影响系统升级功能
3. 应用程序应避免使用0x0800 0000-0x0800 4000地址范围的Flash
4. 升级标志(update_flag)存储在.noinit段，系统复位后不会自动清零

## 作者信息

- 作者：qwqb233
- 邮箱：qwqb.zhang@gmail.com

## 许可证

本项目基于STM32CubeMX生成的项目许可证。