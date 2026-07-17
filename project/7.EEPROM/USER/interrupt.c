#include "interrupt.h"

// 如果你要测量两个 555 定时器
PWM_Data pwm_R39; // 对应 PA15 (TIM2)
PWM_Data pwm_R40; // 对应 PB4 (TIM3)

extern UART_HandleTypeDef huart1;
extern uint8_t rx_data;
char rx_buffer[20];   // 接收缓冲区
uint8_t rx_index = 0; // 当前缓冲区的索引位置
uint8_t rx_flag = 0;  // 1表示接收完，进行判断
uint8_t rx_timer = 0; // 倒计时

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim){
	if (htim->Instance == TIM6){
		if (rx_timer > 0){
			rx_timer--;
			if (rx_timer == 0){
				rx_flag = 1;
			}
		}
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

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart){
	if(huart->Instance == USART1) // 确认是串口1触发的
	{
		LED_Control(1,1);
		if(rx_index < 19) // 防止缓冲区溢出
		{
			if(rx_data != '\r') // 忽略回车符，只存有效字符
			{
				rx_buffer[rx_index++] = rx_data;
				rx_flag = 0;
				rx_timer = 2;   // 中断10ms，倒计时20ms
			}
		}
		else
		{
				rx_index = 0; // 溢出处理
		}
		// HAL 库的机制是：每次接收完成都会自动关闭中断，必须手动再次开启
		HAL_UART_Receive_IT(&huart1, &rx_data, 1);
	}
}

double GET_FREQ(PWM_Data *pwm){
	return pwm->frequency;
}
double GET_DUTY(PWM_Data *pwm){
	return pwm->duty_cycle;
}


