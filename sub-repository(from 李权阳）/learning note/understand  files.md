## 文件名.ioc
这是cubeMX的图形配置文件，打开就可以进入图形配置页面
## main.c
主程序入口文件，90%的代码写在此处\
代码写在 /* USER CODE BEGIN ... */ 和 /* USER CODE END ... */ 之间\
>>main.h相当于目录，一般不用看 \
>>一般在core目录下\

**主循环 while(1) 里写业务逻辑**

## stm32f1xx_it.c
中断服务函数（Interrupt Handler）集合：SysTick_Handler、EXTI0_IRQHandler、USART1_IRQHandler 等\

需要写**中断处理**时改，回调也要放在 USER CODE 区

# [startup_stm32f103xb.s]	
汇编启动文件



>
>



# Application/User/Core应用与工程配置代码
可以理解为：“这个项目要做什么，以及怎样配置硬件。”
1. [stm32f1xx_it.c]
中断和异常处理文件，
包含故障异常处理、系统滴答中断、USART2 中断入口
2. [stm32f1xx_hal_msp.c]
	MSP 是 MCU Support Package，负责 HAL 所需的底层硬件资源配置	  
    开启相关时钟、配置 PA2/PA3 串口引脚、开启 USART2 中断；还关闭 JTAG 并保留 SWD 调试
    >一般不需要手动修改，通常由 CubeMX 根据你的配置自动生成

# Drivers/STM32F1xx_HAL_Driver：ST 提供的硬件驱动库
可以理解为：“提供操作 STM32 外设的通用工具。”
1. stm32f1xx_hal_gpio.c	提供 GPIO 初始化、读写、翻转等函数
2. stm32f1xx_hal_uart.c	提供串口初始化、发送、接收等函数
3. stm32f1xx_hal_rcc.c	提供时钟配置函数
4. stm32f1xx_hal_dma.c	提供 DMA 数据传输控制函数
……………………
HAL 是 Hardware Abstraction Layer，硬件抽象层。它把复杂的寄存器操作封装成函数，
> 一般直接调用，通常不需要修改库本身

# CMSIS 
全称是 Cortex Microcontroller Software Interface Standard，中文通常叫“Cortex 微控制器软件接口标准”，由 ARM 制定。
> 一般都不需要你手动修改
1. system_stm32f1xx.c
它提供程序启动早期需要的系统接口，以及 CPU 时钟频率信息。  
提供底层系统支持，通常不需要手动修改。

![alt text](image.png)