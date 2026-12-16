# serial & servo · 串口与舵机工程

STM32F103 串口通信 + 舵机（PWM）控制工程，对应中期考核 **E2（串口调试输出）** 与 **E3（云台动力设备角度控制）**。

| 路径 | 内容 |
|---|---|
| `PWM and duoji(test12.1).ioc` | STM32CubeMX 配置（定时器 PWM 通道、串口） |
| `Core/` | 自动生成的用户代码 |
| `Drivers/` | CMSIS 与 STM32F1xx HAL 库（勿手改） |
| `MDK-ARM/` | Keil µVision 工程 |
| `EWARM/` | IAR Embedded Workbench 工程 |

> 工程目录名含 `&`，在脚本/命令行中请加引号。


---

> 📌 本 README 仅说明**本目录**中的内容，不展开子目录；子目录详情请见其各自的 `README.md`。
