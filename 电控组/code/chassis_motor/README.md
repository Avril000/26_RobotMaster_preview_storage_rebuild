# chassis_motor · 底盘电机控制工程

STM32F103 底盘电机控制工程，对应中期考核 **E4（底盘动力设备速度控制）**：PWM 调速 + 正反转。

| 路径 | 内容 |
|---|---|
| `.mxproject`、`.ioc`（若有） | STM32CubeMX 工程配置 |
| `Core/` | 自动生成的用户代码：`Src/main.c`、`Inc/main.h`、中断文件等 |
| `Drivers/` | CMSIS 与 STM32F1xx HAL 库（自动生成，勿手改） |

硬件配套结论见 `../../docs/白星的电硬学习笔记/02_选电机与底盘.md` 与 `07_电机驱动与整车联调.md`。


---

> 📌 本 README 仅说明**本目录**中的内容，不展开子目录；子目录详情请见其各自的 `README.md`。
