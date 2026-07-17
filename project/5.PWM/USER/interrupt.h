#ifndef __INTERRUPT_H
#define __INTERRUPT_H

#include "hfile.h"

typedef struct {
    uint32_t period_val;   // 周期计数值
    uint32_t duty_val;     // 高电平计数值
    float frequency;       // 频率 (Hz)
    float duty_cycle;      // 占空比 (%)
} PWM_Data;

// 如果你要测量两个 555 定时器
extern PWM_Data pwm_R40; // 对应 PA15 (TIM2)
extern PWM_Data pwm_R39; // 对应 PB4 (TIM3)

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim);
double GET_FREQ(PWM_Data *pwm);
double GET_DUTY(PWM_Data *pwm);


#endif 