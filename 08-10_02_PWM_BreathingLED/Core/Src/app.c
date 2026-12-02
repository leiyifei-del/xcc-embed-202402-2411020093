/**
  ******************************************************************************
  * @file    app.c
  * @brief   按键控制 LED 灯效：常亮 / 闪烁 / 呼吸，K1 循环切换
  *
  * 分工（与实验指导"六、程序结构要求"一致）：
  *   EXTI0 中断 + 用户回调 : 只记录 PE0 的候选下降沿，不做任何延时
  *   TIM6 周期回调         : 只把应用时间计数 +1
  *   主循环                : 取走事件 -> 20 ms 消抖 -> 切换模式 -> 按时间更新 CCR1
  *   TIM10 硬件            : 按设定参数持续输出 PWM，CPU 不参与
  ******************************************************************************
  */

#include "app.h"
#include "tim.h"
#include "gpio.h"

/* ============================== 私有宏 ============================== */
#define LED_TIM             htim10
#define LED_CHANNEL         TIM_CHANNEL_1
#define LED_CCR_MAX         800U            /* ARR + 1，占空比 100% 对应值 */
#define BREATHE_CCR_MIN     0
#define BREATHE_CCR_MAX     ((int32_t)LED_CCR_MAX)

#define KEY_DEBOUNCE_MS     20U             /* 消抖确认时间 */
#define BLINK_HALF_MS       500U            /* 闪烁翻转间隔，完整周期约 1 s */

/* CubeMX 中若已把 PE0 的 User Label 设为 KEY1，则 main.h 里已生成这两个宏；
 * 未设标签时用下面的兜底定义，保证编译通过。 */
#ifndef KEY1_Pin
#define KEY1_Pin            GPIO_PIN_0
#define KEY1_GPIO_Port      GPIOE
#endif

/* ============================== 私有类型 ============================== */
typedef enum
{
    KEY_STATE_IDLE = 0,     /* 空闲：等待候选边沿        */
    KEY_STATE_PRESS_DEB,    /* 按下消抖（连续 20 ms 低） */
    KEY_STATE_PRESSED,      /* 已确认按下，等待释放      */
    KEY_STATE_RELEASE_DEB   /* 释放消抖（连续 20 ms 高） */
} key_state_t;

/* ==================== 中断与主循环共享的变量 ==================== */
static volatile uint32_t s_tick_ms;         /* 1 ms 应用节拍计数         */
static volatile uint16_t s_key_evt_cnt;     /* EXTI 记录的候选边沿次数   */

/* ==================== 仅主循环访问的变量 ==================== */
static key_state_t  s_key_state;
static uint32_t     s_key_ms;               /* 消抖计时基准 */
static uint8_t      s_key_evt_flag;         /* 有未被处理的候选事件 */

static led_mode_t   s_led_mode;
static uint32_t     s_led_ms;               /* 灯效计时基准 */
static int32_t      s_led_ccr;              /* 当前 CCR1   */
static int32_t      s_led_dir;              /* 呼吸方向 +1 / -1 */
static uint8_t      s_blink_on;             /* 闪烁当前亮/灭 */

/* ============================== 灯效部分 ============================== */
static void Led_Apply(int32_t ccr)
{
    if (ccr < BREATHE_CCR_MIN) { ccr = BREATHE_CCR_MIN; }
    if (ccr > BREATHE_CCR_MAX) { ccr = BREATHE_CCR_MAX; }

    /* PF6 已经是 TIM10_CH1 的复用输出，只能改比较值，不能再用 GPIO 翻转 */
    __HAL_TIM_SET_COMPARE(&LED_TIM, LED_CHANNEL, (uint32_t)ccr);
}

static void Led_SetMode(led_mode_t mode)
{
    s_led_mode = mode;
    s_led_ms   = s_tick_ms;     /* 重置时间基准，避免带上一次模式的余量 */
    s_led_dir  = 1;
    s_blink_on = 0U;

    switch (mode)
    {
    case LED_MODE_STEADY:
        s_led_ccr = (int32_t)LED_CCR_MAX;
        break;

    case LED_MODE_BLINK:
        s_led_ccr  = (int32_t)LED_CCR_MAX;   /* 从"亮"开始 */
        s_blink_on = 1U;
        break;

    case LED_MODE_BREATHE:
    default:
        s_led_ccr = BREATHE_CCR_MIN;         /* 从最暗开始，先变亮 */
        s_led_dir = 1;
        break;
    }

    Led_Apply(s_led_ccr);
}

static void Led_Task(void)
{
    switch (s_led_mode)
    {
    case LED_MODE_STEADY:
        /* CCR1 保持 800，不随时间变化 */
        break;

    case LED_MODE_BLINK:
        if ((uint32_t)(s_tick_ms - s_led_ms) >= BLINK_HALF_MS)
        {
            s_led_ms  += BLINK_HALF_MS;                  /* 累加基准，避免周期漂移 */
            s_blink_on = (uint8_t)(s_blink_on ^ 1U);
            s_led_ccr  = (s_blink_on != 0U) ? (int32_t)LED_CCR_MAX : 0;
            Led_Apply(s_led_ccr);
        }
        break;

    case LED_MODE_BREATHE:
        if ((uint32_t)(s_tick_ms - s_led_ms) >= BREATHE_STEP_MS)
        {
            s_led_ms += BREATHE_STEP_MS;
            s_led_ccr += (s_led_dir * BREATHE_STEP);

            if (s_led_ccr >= BREATHE_CCR_MAX)           /* 到达最亮，转向变暗 */
            {
                s_led_ccr = BREATHE_CCR_MAX;
                s_led_dir = -1;
            }
            else if (s_led_ccr <= BREATHE_CCR_MIN)      /* 到达最暗，转向变亮 */
            {
                s_led_ccr = BREATHE_CCR_MIN;
                s_led_dir = 1;
            }

            Led_Apply(s_led_ccr);
        }
        break;

    default:
        break;
    }
}

/* ============================== 按键部分 ============================== */

/* 短临界区：取走并清零候选事件计数，避免"读出-清零"被中断打断而丢事件。
 * volatile 只能保证每次都从内存读，不能保证多步操作的原子性，
 * 所以这里必须关中断；用 PRIMASK 保存/恢复，保证不在中断里调用时也安全。 */
static uint16_t Key_TakeEvents(void)
{
    uint16_t n;
    uint32_t primask = __get_PRIMASK();

    __disable_irq();
    n = s_key_evt_cnt;
    s_key_evt_cnt = 0U;
    __set_PRIMASK(primask);     /* 恢复调用前的中断状态 */

    return n;
}

static void Key_Task(void)
{
    uint8_t down;

    /* 1. 取走候选事件（不做任何延时） */
    if (Key_TakeEvents() > 0U)
    {
        s_key_evt_flag = 1U;
    }

    /* 2. 以 1 ms 节拍采样一次电平 */
    down = (HAL_GPIO_ReadPin(KEY1_GPIO_Port, KEY1_Pin) == GPIO_PIN_RESET) ? 1U : 0U;

    switch (s_key_state)
    {
    case KEY_STATE_IDLE:
        if ((down != 0U) && (s_key_evt_flag != 0U))
        {
            s_key_state = KEY_STATE_PRESS_DEB;
            s_key_ms    = s_tick_ms;
        }
        break;

    case KEY_STATE_PRESS_DEB:
        if (down == 0U)                             /* 出现高电平，判为抖动 */
        {
            s_key_state    = KEY_STATE_IDLE;
            s_key_evt_flag = 0U;
        }
        else if ((uint32_t)(s_tick_ms - s_key_ms) >= KEY_DEBOUNCE_MS)
        {
            /* 连续约 20 ms 低电平，确认一次有效按下 */
            s_key_evt_flag = 0U;
            s_key_state    = KEY_STATE_PRESSED;

            Led_SetMode((led_mode_t)((s_led_mode + 1U) % LED_MODE_COUNT));
        }
        break;

    case KEY_STATE_PRESSED:
        if (down == 0U)                             /* 开始释放 */
        {
            s_key_state = KEY_STATE_RELEASE_DEB;
            s_key_ms    = s_tick_ms;
        }
        break;

    case KEY_STATE_RELEASE_DEB:
        if (down != 0U)                             /* 又按住了，仍算按住不放 */
        {
            s_key_state = KEY_STATE_PRESSED;
        }
        else if ((uint32_t)(s_tick_ms - s_key_ms) >= KEY_DEBOUNCE_MS)
        {
            s_key_state = KEY_STATE_IDLE;           /* 释放稳定，允许下一次按下 */
        }
        break;

    default:
        s_key_state = KEY_STATE_IDLE;
        break;
    }
}

/* ============================== 对外接口 ============================== */
void App_Init(void)
{
    s_tick_ms      = 0U;
    s_key_evt_cnt  = 0U;
    s_key_evt_flag = 0U;
    s_key_state    = KEY_STATE_IDLE;
    s_key_ms       = 0U;

    Led_SetMode(LED_MODE_STEADY);       /* 上电默认常亮 */
    Led_Apply((int32_t)LED_CCR_MAX);
}

void App_Loop(void)
{
    static uint32_t last_ms = 0xFFFFFFFFU;
    uint32_t now = s_tick_ms;

    if (now == last_ms) {               /* 未到下一个 1 ms，直接返回，不忙等 */
        return;
    }
    last_ms = now;

    Key_Task();                         /* 取事件 + 消抖 + 切换模式 */
    Led_Task();                         /* 按时间条件更新 CCR1     */
}

void App_Tick_Inc(void)
{
    s_tick_ms++;                        /* 32 位计数，回绕由差值比较自动处理 */
}

void App_Key_Isr(void)
{
    if (s_key_evt_cnt < 0xFFFFU)        /* 只记录"有候选事件"，不做消抖 */
    {
        s_key_evt_cnt++;
    }
}

/* ====================== HAL 回调（全工程仅此一份） ====================== */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == TIM6)
    {
        App_Tick_Inc();
    }
}

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    if (GPIO_Pin == KEY1_Pin)
    {
        App_Key_Isr();
    }
}
