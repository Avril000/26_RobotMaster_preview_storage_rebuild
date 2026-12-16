# GPIO
### 输出
1.Output Push Pull（推挽输出）
默认选择No pull-up and no pull-down，有无电阻对电平无影响  
2.Output Open Drain（开漏输出）
同样可以选择输出高低电平，  
但是输出1高电平时，无上下电阻会悬空，上拉会高电平
输出0低电平时，无上下电阻会低，上拉会高电平

### 输入
把 PA7 设成 GPIO_Input 后，可以把它想成芯片里接着一个只显示 0 或 1 的电压表。外面的按键、传感器或其他电路决定 PA7 上的电压，STM32 把这个电压判断成高或低，程序再读取结果。

1.按键驱动
| CubeMX 设置 | 按键松开 | 按下时接 **GND** | 按下时接 **VDD** |
|---|---|---|---|
| **无上下拉**（`No pull-up and no pull-down`） | 悬空，读数不确定 | `0` | `1` |
| **上拉**（`Pull-up`） | `1` | `0`，按下时读数变化 | `1`，读数不变 |
| **下拉**（`Pull-down`） | `0` | `0`，读数不变 | `1`，按下时读数变化 |

2.推挽输出驱动
对方输出高，PA7 就读到 1。对方输出低，PA7 就读到 0

>>点灯逻辑：按键对应的gpio口根据按键按下与否与是否含有上拉下拉电阻读取电平状态，在while循环中读取该电平状态，用if函数决定led灯的gpio口是高还是低

### 复用模式
>>必须开启serial wire


就是把一个引脚接给芯片内部的某个外设使用。 可以把引脚想成芯片的一个插座，芯片内部有个选择开关，决定这个插座连到普通 GPIO，还是连到 UART、I²C、定时器等硬件


复用模式可以是输入、输出，也可以是双向

# 中断
1. 把gpio设置成EXTI,即外部中断，就可以开启中断
2. 中断的gpio mode

| 截图中的选项 | 什么时候触发 | 触发后做什么 |
|---|---|---|
| **Interrupt + Rising edge** | `0 → 1`，上升沿 | 产生中断请求 |
| **Interrupt + Falling edge** | `1 → 0`，下降沿 | 产生中断请求 |
| **Interrupt + Rising/Falling edge** | `0 → 1` 或 `1 → 0`，双边沿 | 产生中断请求 |

# 串口
1. TTL串口；两根线，双向通信，异步通信  
2. 常用于和电脑通信  
3. USART  
>>全称是 Universal Synchronous/Asynchronous Receiver/Transmitter，中文叫通用同步／异步收发器  
异步（Asynchronous）：用 TX 发送、`RX` 接收，双方事先约好波特率。此时 USART 就按 UART 的方式工作。  
同步（Synchronous）：除了数据线，还使用 CK 时钟线，让对方跟着时钟节拍收发数据      

任选一个USART，选Asynchronous，就能自动配置好RX和TX  
4. 波特率  
相同才能通信

# 配置界面
###  SYS
无脑选：Se

Crystal/Ceramic Resonator（晶体或陶瓷谐振器）  **一般选这个**  rial Wire 。指的是 SWD（Serial Wire Debug，串行线调试）
### RCC（复位与时钟控制）
HSE：这里只显示外部时钟，外部选这个就行
Bypass Clock Source（外部时钟直入）：别的芯片或外设产生的时钟信号

### NVIC
中断管理器，全称 Nested Vectored Interrupt Controller，中文叫嵌套向量中断控制器
>>NVIC 负责管理这个请求什么时候交给 CPU 处理

可以更改Preemption Priority（抢占优先级）：
决定一个中断能否打断正在执行的另一个中断。数字越小，优先级越高


# 模式
轮询：把 PA7 配成 GPIO_Input，在主循环里反复读它。读到 0 表示按键当前处于按下状态。
中断：把 PA7 配成 GPIO_EXTI，选下降沿触发并启用对应的 NVIC 中断。PA7 从 1 变成 0 的那一刻会发出中断请求。