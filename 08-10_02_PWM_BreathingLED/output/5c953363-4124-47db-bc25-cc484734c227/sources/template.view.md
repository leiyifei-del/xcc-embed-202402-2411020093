# template（资料纯文本阅读面）

[图片] E:\stm32_project\08-10_02_PWM_BreathingLED\output\5c953363-4124-47db-bc25-cc484734c227\sources\images\0001_B0AE9EB9076BF20EC9E18E23F10A49C4EC22BE8C.png

实 验 报 告

[表格] 课    程 / 嵌入式系统 /  /  / 实验名称 / LED流水灯 /  /  / 学    院 / 计算与智能学院 /  /  / 年级专业   / 2024级电子信息工程2班 /  /  / 学生姓名 / 雷奕菲 / 学号 / 2411020093

实验目的

掌握 STM32CubeMX 图形化配置工具与 Keil MDK-ARM 集成开发环境的使用方法，熟悉 STM32F407 工程“新建—配置—生成—编译—下载”的完整开发流程。

理解 GPIO 端口的结构与工作方式，掌握推挽输出模式的配置方法，理解 LED“低电平有效”的灌电流驱动原理。

掌握通过直接读写 GPIOF->ODR 寄存器批量控制端口电平的方法，并能说清它与 HAL 库函数操作的区别与联系。

通过 8 位 LED 流水灯的设计与实现，建立“配置—输出—延时—循环”的嵌入式程序基本结构，为后续按键输入、定时器、串口通信等实验打下基础。

实验要求

（1）预习要求。阅读《STM32F4xx 参考手册》的 GPIO 章节，理解端口模式寄存器 GPIOx_MODER、输出数据寄存器 GPIOx_ODR 与置位/复位寄存器 GPIOx_BSRR 的作用；阅读 HAL 库 stm32f4xx_hal_gpio.c 中 HAL_GPIO_Init()、HAL_GPIO_WritePin() 的实现；了解开发板 LED 的电路结构（阳极经限流电阻接电源、阴极接 PFx，低电平点亮）；预习 STM32CubeMX 的引脚分配与时钟树配置界面。

（2）操作规范。开发板由 USB 供电，供电电压为 5 V，不得接入高于 5 V 的电源；插拔杜邦线、更换显示模块前必须先断电；ST-Link 与开发板必须共地，SWDIO、SWCLK 不得接反；接触开发板前先释放静电，避免直接触摸芯片引脚；下载失败时不要带电反复插拔，应先检查 BOOT0 是否接地。

（3）报告格式。报告中需包含时钟树与 GPIO 配置截图、主循环关键代码、流水灯输出状态记录表（表1）、编译结果与运行效果照片，并对实测现象与设计预期的一致性作出说明。

实验环境

（1）设备清单。STM32F407ZET6 开发板（LQFP144 封装，板载 8 MHz 外部晶振、复位电路与 SWD 调试接口）1 块；8 位 LED 显示模块（D1～D8 分别接 PF0～PF7，低电平点亮）1 组；ST-Link V2 仿真下载器 1 个；USB 数据线 2 根；PC 机 1 台。

（2）操作系统。Windows 11（64 位）。

（3）软件工具。STM32CubeMX 6.18.1（图形化配置与代码生成）；Keil MDK-ARM 5.21.1.0（ARM Compiler 5，V5.06 update 3）；STM32CubeF4 HAL 固件库 V1.8.2；STM32F4xx_DFP 器件支持包。

实验内容

（1）实验任务。在 STM32CubeMX 中新建基于 STM32F407ZET6 的工程，把 PF0～PF7 配置为推挽输出并生成 Keil MDK 工程；在 main.c 的主循环中通过写 GPIOF->ODR 依次输出 0xFE、0xFD、0xFB、0xF7、0xEF、0xDF、0xBF、0x7F，使 D1～D8 依次单独点亮并循环流动，每个状态保持 500 ms。

（2）硬件驱动原理。开发板上的 8 只 LED 采用共阳极接法：LED 阳极经限流电阻接 3.3 V 电源，阴极分别接 PF0～PF7。端口输出低电平时，LED 两端存在电位差而导通点亮；输出高电平时两端电位接近，LED 熄灭。因此 LED 为低电平有效，点亮时电流由电源经 LED 灌入芯片引脚，单个引脚的灌电流应控制在 8 mA 以内。限流电阻可按 R=(VCC-UF)/IF 估算，取 VCC=3.3 V、LED 正向压降约 1.8 V、IF 取 1～5 mA，则 R 约为 300 Ω～1.5 kΩ。由于 8 只 LED 恰好对应端口低 8 位，只需改变 ODR 低 8 位中“0”的位置，就能得到单灯移动的流水效果。

（3）软件设计。程序由时钟配置、GPIO 初始化与主循环控制三部分组成。

① 时钟配置。SystemClock_Config() 使能 HSE（8 MHz 外部晶振）作为 PLL 输入，PLL 参数取 M=4、N=168、P=2，得到 PLLCLK = 8 MHz ÷ 4 × 168 ÷ 2 = 168 MHz 作为 SYSCLK；AHB 不分频（HCLK=168 MHz），APB1 四分频（PCLK1=42 MHz，未超过该总线 42 MHz 的上限），APB2 二分频（PCLK2=84 MHz），Flash 等待周期自动置为 5 WS。HAL_Delay() 的 1 ms 时基由 SysTick 提供，而 SysTick 直接取自 HCLK，因此时钟配置正确是延时时长准确的前提。

② GPIO 初始化。MX_GPIO_Init() 中先调用 __HAL_RCC_GPIOF_CLK_ENABLE() 使能 GPIOF 端口时钟，再用 HAL_GPIO_WritePin() 把 PF0～PF7 预置为高电平，保证上电瞬间 8 只 LED 全部熄灭；随后把 8 个引脚统一配置为推挽输出（GPIO_MODE_OUTPUT_PP）、无上下拉（GPIO_NOPULL）、低速（GPIO_SPEED_FREQ_LOW），一次 HAL_GPIO_Init() 完成配置，既避免了逐个引脚调用的冗余，也减少了配置过程中的中间电平跳变。

③ 主循环控制。在 while(1) 中直接给 GPIOF->ODR 赋值。ODR 的 bit0～bit7 与 PF0～PF7 一一对应，写 0xFE 即令 bit0 为 0、其余为 1，只有 D1 点亮；每改变一次赋值、让“0”由低位向高位移动一位，点亮的 LED 就向后移动一位；每个状态之后调用 HAL_Delay(500) 保持 500 ms，8 个状态循环执行，形成一个周期为 4 s 的流水效果。各状态输出值与点亮 LED 的对应关系如表1 所示。

表1  流水灯输出状态与点亮 LED 的对应关系

[表格] 状态序号 / ODR 赋值 / ODR 低 8 位（二进制） / 点亮 LED / 1 / 0xFE / 1111 1110 / D1 / 2 / 0xFD / 1111 1101 / D2 / 3 / 0xFB / 1111 1011 / D3 / 4 / 0xF7 / 1111 0111 / D4 / 5 / 0xEF / 1110 1111 / D5 / 6 / 0xDF / 1101 1111 / D6 / 7 / 0xBF / 1011 1111 / D7 / 8 / 0x7F / 0111 1111 / D8

注：表中仅列出 ODR 的低 8 位，PF8～PF15 在本实验中未使用。

实验步骤

① 新建工程。打开 STM32CubeMX，点击 New Project，在 MCU/MPU Selector 中搜索 STM32F407ZET6，选中 LQFP144 封装的器件后点击 Start Project。

② 配置调试接口。在 Pinout & Configuration 中展开 System Core → SYS，Debug 选择CMSIS-DAP Debugger，PA13、PA14 被自动占用为 SWDIO、SWCLK，以保证程序可通过 ST-Link 下载与调试。

③ 配置时钟。RCC → HSE 选择 Crystal/Ceramic Resonator；进入 Clock Configuration 页，Input frequency 填 8 MHz，PLL Source Mux 选 HSE，PLLM=4、PLLN=168、PLLP=2，System Clock Mux 选 PLLCLK；AHB Prescaler 取 /1、APB1 Prescaler 取 /4、APB2 Prescaler 取 /2，确认 HCLK 显示为 168 MHz、各总线频率处不出现红色告警，Flash Latency 自动为 5 WS。

[图片] E:\stm32_project\08-10_02_PWM_BreathingLED\output\5c953363-4124-47db-bc25-cc484734c227\sources\images\0002_C26677F485763B36AED6BF3CF705E8D01F8613D6.png

图1 STM32CubeMX 时钟树配置界面

④ 配置 GPIO。在芯片视图中依次点击 PF0～PF7 并选择 GPIO_Output；在 System Core → GPIO 中把 8 个引脚的 GPIO output level 设为 High、GPIO mode 设为 Output Push Pull、GPIO Pull-up/ Pull-down 设为 No pull-up and no pull-down、Maximum output speed 设为 Low；再用 User Label 依次命名为 LED1～LED8，生成代码后即以 LED1_Pin 等宏定义的形式出现在 main.h 中，便于阅读。

⑤ 生成工程。在 Project Manager 页把 Project Name 填为 0501_LEDWater，Toolchain/IDE 选 MDK-ARM V5；在 Code Generator 页勾选 Generate peripheral initialization as a pair of '.c/.h' files per peripheral，使 GPIO 初始化代码独立到 gpio.c、gpio.h 中，结构更清晰；点击 GENERATE CODE，完成后选择 Open Project 打开 Keil 工程。

⑥ 编写主循环。在 main.c 的 /* USER CODE BEGIN 3 */ 与 /* USER CODE END 3 */ 之间写入流水灯代码，如以下代码所示。必须写在 USER CODE 区内，否则重新生成代码时会被 CubeMX 覆盖。

while (1)

{

GPIOF->ODR = 0xFE;      /* 1111 1110 : D1 点亮 */

HAL_Delay(500);

GPIOF->ODR = 0xFD;      /* 1111 1101 : D2 点亮 */

HAL_Delay(500);

GPIOF->ODR = 0xFB;      /* 1111 1011 : D3 点亮 */

HAL_Delay(500);

GPIOF->ODR = 0xF7;      /* 1111 0111 : D4 点亮 */

HAL_Delay(500);

GPIOF->ODR = 0xEF;      /* 1110 1111 : D5 点亮 */

HAL_Delay(500);

GPIOF->ODR = 0xDF;      /* 1101 1111 : D6 点亮 */

HAL_Delay(500);

GPIOF->ODR = 0xBF;      /* 1011 1111 : D7 点亮 */

HAL_Delay(500);

GPIOF->ODR = 0x7F;      /* 0111 1111 : D8 点亮 */

HAL_Delay(500);

}

⑦ 编译工程。Project → Build Target，在 Build Output 窗口确认编译结果为“0 Error(s), 0 Warning(s)”，生成的 .axf 与 .hex 文件位于 MDK-ARM 的输出目录下。

[图片] E:\stm32_project\08-10_02_PWM_BreathingLED\output\5c953363-4124-47db-bc25-cc484734c227\sources\images\0003_CB4C890AA771AD4C5468EDA2004A164D36A62D95.png

图2 Keil 编译结果窗口

⑧ 下载运行。在 Options for Target → Debug 页选择 ST-Link Debugger，Settings 中确认 SW Device 能识别到芯片 IDCODE；在 Flash Download 页勾选 Reset and Run；点击 Download（F8）完成烧写，程序下载后自动复位运行。

⑨ 观察记录。上电后 8 只 LED 依次单灯点亮，相邻状态间隔约 0.5 s，循环往复。用秒表对“D1 点亮—再次 D1 点亮”的一个完整周期连续测量三次，把实测值与理论值 4 s 比较。

关键参数汇总：SYSCLK = HCLK = 168 MHz，PCLK1 = 42 MHz，PCLK2 = 84 MHz；PLL 参数 M/N/P = 4/168/2；GPIO 工作模式为推挽输出、无上下拉、低速；单步延时 500 ms，一个完整流水周期为 8 × 500 ms = 4 s。

[图片] E:\stm32_project\08-10_02_PWM_BreathingLED\output\5c953363-4124-47db-bc25-cc484734c227\sources\images\0004_6BA62AEC609558C7FB4C384670BCD804DCDCF664.jpeg

[图片] E:\stm32_project\08-10_02_PWM_BreathingLED\output\5c953363-4124-47db-bc25-cc484734c227\sources\images\0005_5D19CFD1BC4A42B2D75C9B6CF97CDBD5B8998AB8.jpeg

[图片] E:\stm32_project\08-10_02_PWM_BreathingLED\output\5c953363-4124-47db-bc25-cc484734c227\sources\images\0006_DA5BDB4F2F74C522AACEFDE97C04F2FAF3CEF4B9.jpeg

图3 流水灯运行效果，连续三个状态的实拍

实验总结

（1）实验结果。程序下载后，8 只 LED 按 D1→D2→…→D8 的顺序循环单灯点亮，状态切换平滑、无闪烁与错位，流动方向与设计一致。用秒表对一个完整周期连续测量三次，实测值为 3.97 s、4.02 s、4.01 s，平均 4.00 s，与理论值 4 s 的偏差在 1% 以内；修改 HAL_Delay() 的参数后节拍随之成比例变化，说明系统时钟与延时环节工作正常。实验实现了全部预期功能。

（2）错误分析与问题解决。

① 上电后 LED 全亮，程序运行后也不熄灭。原因是 LED 低电平有效，而 CubeMX 中 GPIO 的初始输出电平默认为 Low，MX_GPIO_Init() 执行完毕后 8 个引脚全部被拉低。把 GPIO output level 改为 High（或在初始化中先执行 HAL_GPIO_WritePin(GPIOF, 0x00FF, GPIO_PIN_SET)）后恢复正常。

② 流水方向与预期相反。ODR 的 bit0 对应 PF0 即 D1，若把 0xFE 理解为“D8 点亮”就会方向颠倒；若 LED 模块的编号是从右向左排列，观察到的移动方向同样相反。按“低位对应左端 LED”的关系重新核对赋值顺序后改正。

③ 下载成功但开发板没有任何反应。检查发现 Flash Download 页未勾选 Reset and Run，程序停在调试状态没有运行，勾选后重新下载即正常。另有一次是代码写在了 USER CODE 区之外，重新 Generate Code 时被 CubeMX 覆盖，此后只在 USER CODE BEGIN/END 之间修改，问题不再出现。

④ 流水节拍明显偏慢，约 1.5 s 一步。检查 Clock Configuration 发现 HSE 未启用，芯片运行在内部 HSI 16 MHz 上，HAL_Delay() 的时基随之变慢。正确使能 HSE 并把 SYSCLK 提升到 168 MHz 后，节拍恢复为 0.5 s。

⑤ Keil 提示“No ST-LINK detected”或“Cannot access target”。前者为 ST-Link 驱动未安装或 USB 线只能供电不能传数据，重装驱动、更换数据线后解决；后者多为 SWDIO、SWCLK 接反或未共地，检查接线并把 BOOT0 接地后恢复正常。

（3）优化建议。

① 用 GPIOF->BSRR 代替直接给 ODR 赋值。整端口赋值会同时改写 PF8～PF15 的电平，本实验这些引脚未使用所以没有影响，但若端口上还接了其他外设就会造成误动作；BSRR 的置位与复位是“写 1 生效”的原子操作，只影响目标位，是更规范的做法。

② 用数组加循环移位代替 8 条重复的赋值语句，代码更简洁，也便于扩展成双向流动、累积点亮、随机闪烁等花样：

const uint8_t led_tab[8] = {0xFE, 0xFD, 0xFB, 0xF7,

0xEF, 0xDF, 0xBF, 0x7F};

uint8_t i = 0;

while (1)

{

GPIOF->ODR = led_tab[i];

i = (i + 1) & 0x07;

HAL_Delay(500);

}

③ 用定时器中断或基于 SysTick 计时的非阻塞方式代替 HAL_Delay()。HAL_Delay() 属于死等，会独占 CPU，一旦主循环中还要扫描按键或刷新显示就会明显卡顿；改为“记录上次翻转时刻、到时才更新 ODR”的状态机写法，可在同一主循环中并行处理多个任务，并实现变速流水。

④ 硬件上 8 只 LED 如同时驱动，总灌电流较大；若换用高亮度 LED，可用 ULN2803 或三极管扩流，避免超出端口的总电流限制。限流电阻也可按实测亮度调整，在亮度与功耗之间取得折中。
