/**
  ******************************************************************************
  * @file    app.h
  * @brief   按键控制 LED 灯效（常亮 / 闪烁 / 呼吸）应用层接口
  * @note    目标：STM32F407ZET6 + STM32F4 HAL
  *
  *          K1   -> PE0  上拉输入，按下为低电平，下降沿外部中断(EXTI0)
  *          L7   -> PF6  TIM10_CH1，AF3 复用，PWM 输出，低电平点亮
  *          TIM6 -> 1 ms 应用节拍   (输入 84 MHz, PSC=83, ARR=999)
  *          TIM10-> 10 kHz PWM      (输入 168 MHz, PSC=20, ARR=799)
  *
  *          CCR1 有效低电平占空比 = CCR1 / (ARR + 1) = CCR1 / 800
  *          CCR1 = 0   -> 0%   -> LED 全灭
  *          CCR1 = 800 -> 100% -> LED 全亮
  ******************************************************************************
  */
#ifndef __APP_H__
#define __APP_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"

/* ======================= 可调参数 =======================
 * 呼吸灯完整周期 = 2 * (800 / BREATHE_STEP) * BREATHE_STEP_MS
 *   5 ms / 步长 4  -> 2 * 200 * 5  = 2000 ms  (基础 2 s 版本)
 *   5 ms / 步长 2  -> 2 * 400 * 5  = 4000 ms  (任务4 的 4 s 版本)
 * ======================================================= */
#define BREATHE_STEP_MS     5U      /* 呼吸灯更新间隔 (ms)  */
#define BREATHE_STEP        4       /* 每次更新 CCR1 的增量 */

/* 灯效枚举，顺序即按键切换顺序：常亮 -> 闪烁 -> 呼吸 -> 常亮 */
typedef enum
{
    LED_MODE_STEADY = 0,
    LED_MODE_BLINK,
    LED_MODE_BREATHE,
    LED_MODE_COUNT
} led_mode_t;

void App_Init(void);        /* 初始化，放在 main() 的 USER CODE BEGIN 2 */
void App_Loop(void);        /* 主循环调用，内部按 1 ms 节拍推进        */
void App_Tick_Inc(void);    /* TIM6 更新中断里调用                     */
void App_Key_Isr(void);     /* EXTI0 中断里调用                        */

#ifdef __cplusplus
}
#endif

#endif /* __APP_H__ */
