# 资料摘要

## 1. 实验报告模板（主参考资料）

- 来源：`E:/stm32_project/Github/xcc-embed-202402-2411020093/0501_LEDWater/实验报告_LED流水灯.docx`
- 章节骨架：封面（大标题“实 验 报 告” + 课程/实验名称/学院/年级专业/学生姓名/学号信息表）→ 实验目的 → 实验要求 → 实验环境 → 实验内容 → 实验总结。
- 封面信息（沿用模板）：课程=嵌入式系统；学院=计算与智能学院；年级专业=2024级电子信息工程2班；学生姓名=雷奕菲；学号=2411020093。
- 模板图位：时钟树配置截图、Keil 编译结果截图、运行效果实拍，均带“图N + 图注”样式。
- 模板中“实验要求”分预习要求 / 操作规范 / 报告格式三类；“实验环境”分设备清单 / 操作系统 / 软件工具；“实验内容”含任务、原理、软件设计、步骤、参数汇总；“实验总结”含实验结果、错误分析、优化建议。

## 2. 用户提供的实验任务图片（来源：本轮对话截图）

- 标题：实验3 PWM调光与按键控制呼吸灯；工程名：08-10_02_PWM_BreathingLED。
- 实验任务：使用 STM32F407ZET6 开发板，通过 HAL 库实现一个按键控制的 LED 灯效程序，支持常亮、闪烁、呼吸三种模式，通过 K1 按键循环切换；在实验3的按键中断与定时节拍程序基础上完成；课堂完成基本功能，课后进一步计算、测试和解释程序行为。
- 实验目标（5条）：①根据定时器输入时钟计算 PWM 频率、有效占空比和灯效变化周期；②使用 TIM10_CH1 输出 PWM，通过改变 CCR1 控制 LED 亮度；③使用外部中断记录按键候选事件，在主循环中完成消抖和模式切换；④说明 EXTI、TIM6、主循环、TIM10 硬件各自承担的工作；⑤对程序修改先作预测，再通过实际现象或仪器测量验证。
- 硬件连接表（原文）：主控芯片=STM32F407ZET6；下载与调试=板载 CMSIS-DAP 模块，SWD 接口；开发工具=STM32CubeMX、Keil MDK、STM32F4 HAL库；按键=K1，信号端连接 PE0，上拉，按下低电平；按键行连接=P8 的 2、3 脚短接，使 K1 所在行接地；LED=L7，连接 PF6，低电平点亮。

## 3. 工程源码（来源：根目录工程 08-10_02_PWM_BreathingLED）

### 3.1 时钟（Core/Src/main.c，SystemClock_Config）
- HSE 8 MHz，PLLM=4、PLLN=168、PLLP=DIV2、PLLQ=4 → SYSCLK=168 MHz。
- AHB=/1 → HCLK=168 MHz；APB1=/4 → PCLK1=42 MHz；APB2=/2 → PCLK2=84 MHz；Flash Latency=5 WS。
- STM32F4 规律：APB 预分频非 1 时，通用/高级定时器时钟为对应 PCLK 的 2 倍 → TIM6 输入 84 MHz，TIM10 输入 168 MHz（app.h 注释明确写出）。

### 3.2 TIM6（Core/Src/tim.c、Core/Inc/app.h）
- PSC=83、ARR=999、向上计数、自动重载预装载使能；84 MHz/(83+1)/1000 = 1 kHz → 1 ms 应用节拍。
- NVIC：TIM6_DAC_IRQn 优先级 (0,0)；中断回调 HAL_TIM_PeriodElapsedCallback 中仅调用 App_Tick_Inc() 使 s_tick_ms++。

### 3.3 TIM10（Core/Src/tim.c、Core/Inc/app.h）
- PSC=20、ARR=799、PWM1 模式、OC polarity LOW、Pulse 初始 0；PF6 复用 AF3（TIM10_CH1），复用推挽输出，无上下拉，低速。
- 168 MHz/(20+1)=8 MHz 计数时钟；f_PWM=8 MHz/(799+1)=10 kHz，PWM 周期 100 µs。
- 有效低电平占空比 = CCR1/(ARR+1)=CCR1/800；CCR1=0 → 0%（灯灭），CCR1=800 → 100%（灯全亮）；低电平点亮 + OC 低极性使亮度随 CCR1 增大而增大。

### 3.4 应用逻辑（Core/Src/app.c、Core/Inc/app.h）
- 灯效枚举顺序：LED_MODE_STEADY(0) → LED_MODE_BLINK(1) → LED_MODE_BREATHE(2) → 回到 0；切换式 `(s_led_mode+1)%LED_MODE_COUNT`。
- 常亮：CCR1=800 保持；闪烁：每 500 ms 在 800/0 间翻转（完整周期约 1 s）；呼吸：每 BREATHE_STEP_MS=5 ms 改变 BREATHE_STEP=4，0→800→0，完整周期 = 2×(800/4)×5 ms = 2000 ms（app.h 注释：步长改为 2 时周期 4 s）。
- 按键：PE0 上拉、 falling-edge EXTI0，NVIC 优先级 (1,0)；HAL_GPIO_EXTI_Callback 仅调用 App_Key_Isr() 令 s_key_evt_cnt++，中断内不延时。
- 主循环 App_Loop() 按 1 ms 新节拍执行：Key_TakeEvents() 用 PRIMASK 关中断短临界区原子取走事件计数；Key_Task() 以 1 ms 采样 PE0 电平，四状态机 IDLE→PRESS_DEB→PRESSED→RELEASE_DEB→IDLE，连续 20 ms 稳定电平确认按下/释放，确认按下后切换模式；Led_Task() 按时间条件更新 CCR1。
- 分工注释（app.c 文件头）：EXTI0 中断+回调只记录候选下降沿；TIM6 周期回调只把应用时间计数+1；主循环取事件→20 ms 消抖→切换模式→按时间更新 CCR1；TIM10 硬件持续输出 PWM，CPU 不参与。
- main.c 启动顺序：MX_GPIO_Init → MX_TIM6_Init → MX_TIM10_Init → App_Init → HAL_TIM_Base_Start_IT(&htim6) → HAL_TIM_PWM_Start(&htim10, TIM_CHANNEL_1) → while(1) 中 App_Loop()。

## 4. 写作口径
- 写作模式：organize（资料整理）。报告章节沿用模板，事实取自用户图片与工程源码。
- 未提供的实测数据不编造：表格中“实测结果”留空待用户填写；用理论计算值和“待实测”占位。
- 用户要求“图片位置预留”：正文以居中占位文字标出图位（图1～图6），不插入实际图片。
- 目标字数：约 3000～4000 字（非短文）。
