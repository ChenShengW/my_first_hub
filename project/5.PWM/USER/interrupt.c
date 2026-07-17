#include "interrupt.h"

// 如果你要测量两个 555 定时器
PWM_Data pwm_R39; // 对应 PA15 (TIM2)
PWM_Data pwm_R40; // 对应 PB4 (TIM3)

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim){
	if (htim->Instance == TIM6){
		KEY_LOOP();
	}
}

void HAL_TIM_IC_CaptureCallback(TIM_HandleTypeDef *htim){
	PWM_Data *current_pwm = NULL;
	// 确定是哪个定时器触发的中断
	if (htim->Instance == TIM3) {
		current_pwm = &pwm_R39; // U8 信号
	} 
	// 如果匹配到了对应的结构体，则进行计算
	if (current_pwm != NULL){
		if (htim->Channel == HAL_TIM_ACTIVE_CHANNEL_1){
			// 捕获周期
			current_pwm->period_val = HAL_TIM_ReadCapturedValue(htim, TIM_CHANNEL_1);
			if (current_pwm->period_val > 0) {
				current_pwm->frequency = 1000000.0f / (current_pwm->period_val + 1);
			}
		} 
		else if (htim->Channel == HAL_TIM_ACTIVE_CHANNEL_2) 
		{
			// 捕获高电平时间
			current_pwm->duty_val = HAL_TIM_ReadCapturedValue(htim, TIM_CHANNEL_2);
			if (current_pwm->period_val > 0) {
				current_pwm->duty_cycle = (float)(current_pwm->duty_val + 1) * 100 / (current_pwm->period_val + 1);
			}
		}
	}
}

double GET_FREQ(PWM_Data *pwm){
	return pwm->frequency;
}
double GET_DUTY(PWM_Data *pwm){
	return pwm->duty_cycle;
}


