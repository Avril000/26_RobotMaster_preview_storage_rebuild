# 初始化
![alt text](image.png)
此为初始化代码


# 模式1：定时中断模式
1. MX中完成配置
2. 启动定时中断  
找到main主函数，在 `MX_TIM2_Init();`之后加上`HAL_TIM_Base_Start_IT(&htim2);`
注意：函数	作用
HAL_TIM_Base_Init()	初始化定时器
HAL_TIM_Base_Start()	启动定时器，但不启用更新中断
HAL_TIM_Base_Start_IT()	启动定时器，并启用更新中断
3. 编写中断回调函数  
写在哪？主函数main外面：  
```
/* USER CODE BEGIN 4 */
// 在这里编写定时器回调函数
/* USER CODE END 4 */ 
```
```
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == TIM2)
    {
        // TIM2发生更新中断时，执行这里的代码
    }
}
```


# 模式二：PWM模式
1. 定时器如何生成PWM的？  
TIM 的 PWM 模式，本质上是利用定时器的计数值 CNT 和比较寄存器 CCR 的数值进行比较，自动控制引脚输出高电平还是低电平。
2. 计算方波的频率和占空比
![alt text](image-1.png)

3. 如何配置  （以TIM2为例）
Clock Source：Internal Clock
Channel1：PWM Generation CH1
更改PSC,ARR,CCR
Channel 1 Mode:PWM mode 1
4. 如何使用
先启动PWM输出：(写在USER CODE BEGIN 2 里面即可，不用进死循环)
`HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_1);`

5. 常用的hal库代码  

  1. 更改比较寄存器的值，改变占空比，从而改变舵机角度 
  `__HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_1, 1400);`  
`HAL_Delay(1000);`


# 模式三：输入捕获模式   
1. 原理
>> 用来知道高水平电平持续了多久。上升沿记下CNT的值，记为CCR1(脉宽)；下降沿记下CNT的值，记为CCR2（周期）。
>>重要前提：上升沿触发复位（从模式）




# 中断回调函数（Callback Function）
它就是你提前编写好的函数。当定时器发生中断时，STM32 HAL 库会调用它，让你执行指定任务。