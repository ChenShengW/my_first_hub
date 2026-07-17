#include "fun.h"

//define
#define KEY_CHECK 0
#define KEY_SHORT 1
#define KEY_LONG  2
#define KEY_HOLD  3

#define DELAY_DEB  2
#define DELAY_LONG 200

//uint
uint8_t ledbuf = 0xFF;
uint8_t event[4], line_slt = 0, wait_flag = 0;
uint8_t page = 1, current_page = 0;
uint32_t lcd_tick = 0, current_tick = 0;
uint32_t cc1_val = 0, cc2_val = 0; // 周期计数值  高电平计数值
uint8_t rx_flag = 0;            // 接收完成标志位
uint16_t rx_len = 0;             // 接收到的数据长度

uint8_t ST = 1, B = 10, Mode = 1, Mode_change = 0;
uint16_t X_next = 0, Y_next = 0, RN = 0, X_last, Y_last;
uint16_t Max_num = 0;
uint16_t ARR1 = 999, ARR2 = 999;
uint32_t last_tick = 0;

//char
char rx_buffer[RX_BUF_SIZE] = "1"; // DMA 接收原始物理缓冲区
char rx_text[30] = "1";
char rx_packet[RX_BUF_SIZE] = "1";
char text[21];

//double
double v = 0.0, X_now = 0.0, Y_now = 0.0, R = 1.0, TS = 0.0, TT = 0.0;
float freq = 0;       // 频率
float duty = 0;       // 占空比

//struct
key_t keys[4] = {
	{GPIOB, GPIO_PIN_0},
	{GPIOB, GPIO_PIN_1},
	{GPIOB, GPIO_PIN_2},
	{GPIOA, GPIO_PIN_0}		
};
Position_list nodes[110];
Position_list nodes_temp[110];
//other


void LED_CONTROL(uint8_t led, uint8_t state){
	if(state){
		ledbuf &= ~(1 << (led - 1));
	}
	else{
		ledbuf |= (1 << (led - 1));
	}
	GPIOC->ODR = (GPIOC->ODR & 0x00FF)|(ledbuf << 8);
	HAL_GPIO_WritePin(GPIOD, GPIO_PIN_2, GPIO_PIN_SET);
	HAL_GPIO_WritePin(GPIOD, GPIO_PIN_2, GPIO_PIN_RESET);
}

void LED_CHANGE(uint8_t led){
	ledbuf ^= (1 << (led - 1));
	GPIOC->ODR = (GPIOC->ODR & 0x00FF)|(ledbuf << 8);
	HAL_GPIO_WritePin(GPIOD, GPIO_PIN_2, GPIO_PIN_SET);
	HAL_GPIO_WritePin(GPIOD, GPIO_PIN_2, GPIO_PIN_RESET);
}

uint8_t KEY_SCAN(key_t *key){
	uint8_t key_val = HAL_GPIO_ReadPin(key->GPIO, key->pin);
	
	if(key_val == 0){
		key->cnt++;
		if(key->cnt >= DELAY_LONG && key->long_flag == 0){
			key->long_flag = 1;
			return KEY_LONG;
		}
		if(key->cnt > DELAY_DEB){
			return KEY_HOLD;
		}
		return KEY_CHECK;
	}
	else{
		if(key->cnt <= DELAY_DEB){			
			return KEY_CHECK;
		}
		else if(key->cnt > DELAY_DEB && key->cnt <= DELAY_LONG){
			key->cnt = 0;
			key->long_flag = 0;
			return KEY_SHORT;
		}
		key->cnt = 0;
		key->long_flag = 0;
		return KEY_CHECK;
	}
	return KEY_CHECK;
}

void KEY_LOOP(){ 
	for(int i = 0; i < 4; i++){
		event[i] = KEY_SCAN(&keys[i]);
	}
	
	if (event[1] == KEY_SHORT){
		LED_CONTROL(1,1);
		if(page >= 3){
			page = 0;
		}
		line_slt = 0;
		page++;
	}
	
	switch(page){
		case 1:
			wait_flag = 0;
			if (event[0] == KEY_SHORT){
				if(ST == 1 && Max_num > 0){
					ST = 2;
				}
				else if (ST == 2){
					ST = 3;
				}
				else if (ST == 3){
					ST = 2; 
				}
			}
		break;
		case 2:
			wait_flag = 0;
			if (event[2] == KEY_SHORT){
				line_slt ^= 0x01;
			}
			if (event[3] == KEY_SHORT){
				switch (line_slt){
					case 0:
						if (R >= 2.0){
							R = 0.9;
						}
						R += 0.1;
					break;
					case 1:
						if (B >= 100){
							B = 0;
						}
						B += 10;
					break;
				}
			}
		break;
		case 3:
			if (ST == 1){  
				if (wait_flag == 0){
					if (event[2] == KEY_HOLD){
						LED_CONTROL(2,1);
						wait_flag = 0x32;
					}
					else if(event[3] == KEY_HOLD){
						LED_CONTROL(3,1);
						wait_flag = 0x23;
					}
				}
				else if (wait_flag != 0){
					if (event[wait_flag&0x0F] == KEY_CHECK && wait_flag != 0xFF){
						LED_CONTROL(wait_flag&0x0F, 0);
						wait_flag = 0;
					}
					else if (event[(wait_flag&0xF0) >> 4] == KEY_LONG && wait_flag != 0xFF){
						LED_CONTROL(wait_flag&0x0F, 0);
						wait_flag = 0xFF;
					}
					else if (wait_flag == 0xFF && (event[2] == KEY_CHECK && event[3] == KEY_CHECK)){
						wait_flag = 0;
						TT = 0;
						TS = 0.0;
					}
				}
			}
			else{
				wait_flag = 0;
			}
		break;		
	}
	
}

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim){
	if (htim->Instance == TIM6){
		KEY_LOOP();
		
	}
}

void LCD_REFRESH(){
	if (current_tick - lcd_tick < 200){
		return;
	}
	lcd_tick = current_tick;
	
	char text[21];
	if (page != current_page){
		current_page = page;
		switch (page){
			case 1:
				LCD_Clear(Black);
				sprintf(text, "        DATA        ");
				
				LCD_DisplayStringLine(Line1, (uint8_t *)text);
			break;
			
			case 2:
				LCD_Clear(Black);
				sprintf(text, "        PARA        ");
				LCD_DisplayStringLine(Line1, (uint8_t *)text);
			break;
			
			case 3:
				LCD_Clear(Black);
				sprintf(text, "        RECD        ");
				LCD_DisplayStringLine(Line1, (uint8_t *)text);
			break;
		}
	}
	sprintf(text, "%d    ", wait_flag);
	LCD_DisplayStringLine(Line8, (uint8_t *)text);
	switch(page){
		case 1:
			
			if (ST == 1){
				sprintf(text, "     ST=Idle        ");
				LCD_DisplayStringLine(Line3, (uint8_t  *)text);
				sprintf(text, "     TP=NF          ");
				LCD_DisplayStringLine(Line5, (uint8_t  *)text);
				sprintf(text, "     SE=0.0         ");
				LCD_DisplayStringLine(Line6, (uint8_t  *)text);
				sprintf(text, "     RN=NF          ");
				LCD_DisplayStringLine(Line7, (uint8_t  *)text);
			}
			else if(ST == 2){
				sprintf(text, "     ST=Busy        ");
				LCD_DisplayStringLine(Line3, (uint8_t  *)text);
				sprintf(text, "     TP=%d,%d         ", X_next, Y_next);
				LCD_DisplayStringLine(Line5, (uint8_t  *)text);
				sprintf(text, "     SE=%.1f         ", v);
				LCD_DisplayStringLine(Line6, (uint8_t  *)text);
				sprintf(text, "     RN=%d           ", RN);
				LCD_DisplayStringLine(Line7, (uint8_t  *)text);
			}
			else if(ST == 3){
				sprintf(text, "     ST=Wait        ");
				LCD_DisplayStringLine(Line3, (uint8_t  *)text);
				sprintf(text, "     TP=%d,%d         ", X_next, Y_next);
				LCD_DisplayStringLine(Line5, (uint8_t  *)text);
				sprintf(text, "     SE=0.0         ");
				LCD_DisplayStringLine(Line6, (uint8_t  *)text);
				sprintf(text, "     RN=%d           ", RN);
				LCD_DisplayStringLine(Line7, (uint8_t  *)text);
			}
			sprintf(text, "     CP=%.0f,%.0f         ", X_now, Y_now);
			LCD_DisplayStringLine(Line4, (uint8_t  *)text);
//			sprintf(text, "     f=%.1f          ", freq);
//			LCD_DisplayStringLine(Line8, (uint8_t  *)text);
//			sprintf(text, "     d=%.1f          ", duty);
//			LCD_DisplayStringLine(Line9, (uint8_t  *)text);
		break;
		case 2:
			sprintf(text, "     R=%.1f          ", R);
			LCD_DisplayStringLine(Line3, (uint8_t  *)text);
			sprintf(text, "     B=%d            ", B);
			LCD_DisplayStringLine(Line4, (uint8_t  *)text);
		break;
		case 3:
			sprintf(text, "     TS=%.1f         ", TS);
			LCD_DisplayStringLine(Line3, (uint8_t  *)text);
			sprintf(text, "     TT=%.0f         ", TT);
			LCD_DisplayStringLine(Line4, (uint8_t  *)text);
		break;
	}
}

void HAL_TIM_IC_CaptureCallback(TIM_HandleTypeDef *htim)
{
	if (htim->Instance == TIM2)
	{
		if (htim->Channel == HAL_TIM_ACTIVE_CHANNEL_1) // 主通道捕获到上升沿
		{
			cc1_val = HAL_TIM_ReadCapturedValue(&htim2, TIM_CHANNEL_1);
			
			if (cc1_val > 0) 
			{
				// 假设 TIM2 的计数频率配置为 1MHz (PSC = 79, 时钟 80MHz)
				freq = 1000000.0f / cc1_val; 
			}
		}
		else if (htim->Channel == HAL_TIM_ACTIVE_CHANNEL_2){
			cc2_val = HAL_TIM_ReadCapturedValue(&htim2, TIM_CHANNEL_2);
			if (cc1_val > 0) 
			{
				duty = (cc2_val * 100.0f) / cc1_val;
			}
		}
	}
}

uint8_t UART_SENDINFO(char *ptr){
	uint32_t start_tick = HAL_GetTick();
	
	while(huart1.gState != HAL_UART_STATE_READY){
		if(HAL_GetTick() - start_tick > 100){
			return 0;
		}
	}
	
	sprintf(rx_text, "%s\r\n", ptr);
	HAL_UART_Transmit_DMA(&huart1, (uint8_t *)rx_text, strlen(rx_text));
	return 1;
}

uint8_t is_num(char str){
	if(str >= '0' && str <= '9'){
		return 1;
	}
	else{
		return 0;
	}
}

void UART_PROCESS(){
	if(rx_flag == 1){
		strncpy(rx_packet, rx_buffer, RX_BUF_SIZE);
		rx_flag = 0;
		memset(rx_buffer, 0, RX_BUF_SIZE);
		
		if (rx_packet[0]=='('&&rx_packet[rx_len-1]==')'){
			if (ST != 1){
				
				UART_SENDINFO("Busy");
				return;
			}
			int i = 1;
			uint16_t max_num = 0;
			
			while(i < rx_len - 1){
				LED_CONTROL(1, 1);
				while(is_num(rx_packet[i]) == 1){
					nodes_temp[max_num].X = nodes_temp[max_num].X * 10 + rx_packet[i] - '0';
					i++;
				}
				
				if (rx_packet[i] == ','){   // XY之间的逗号
					i++;
				}
				else{
					UART_SENDINFO("Error1");
					return;
				}
				
				while(is_num(rx_packet[i]) == 1){
					nodes_temp[max_num].Y = nodes_temp[max_num].Y * 10 + rx_packet[i] - '0';
					i++;
				}
				
				if (rx_packet[i] == ','){ // Y和X之间的逗号
					i++;
					max_num++;
				}
				else if (rx_packet[i] == ')' && i == rx_len - 1){  // 若不是逗号而是左括号
					
					max_num++;
					RN = max_num;
					Max_num = max_num;
					
					X_next = nodes_temp[0].X;
					Y_next = nodes_temp[0].Y;
					
					
					UART_SENDINFO("Got it");
					
					for(int j = 0; j < max_num; j++){
						nodes[j] = nodes_temp[j];
					}
					memset(&nodes_temp, 0, sizeof(nodes_temp));
					return;
				}
				else{
					UART_SENDINFO("Error2");
					return;
				}
			}
			UART_SENDINFO("Error3");
			return;
		}
		
		else if (rx_packet[0]=='{' && rx_packet[rx_len - 1]=='}'){
			// 提取坐标
			int i = 1;
			uint16_t X_del = 0, Y_del = 0;
			while(is_num(rx_packet[i]) == 1){
				X_del = X_del * 10 + rx_packet[i] - '0';
				i++;
			}
			if (rx_packet[i] == ','){   // XY之间的逗号
				i++;
			}
			else{
				UART_SENDINFO("Error4");
				return;
			}
			while(is_num(rx_packet[i]) == 1){
				Y_del = Y_del * 10 + rx_packet[i] - '0';
				i++;
			}
			
			// 待验证，未判断是否已经失效
			if (rx_packet[i] == '}' && i == rx_len - 1){  // 若不是逗号而是右括号
				for(int j = 0; j < Max_num; j++){
					if (nodes[j].X == X_del && nodes[j].Y == Y_del && nodes[j].is_arrived == 0){
						for(int k = j; k < Max_num - 1; k++){
							nodes[k] = nodes[k+1];
						}
						Max_num--;
						RN--;
						X_next = nodes[Max_num - RN].X;
						Y_next = nodes[Max_num - RN].Y;
						UART_SENDINFO("Got it");
						return;
					}
				}
				UART_SENDINFO("Nonexistent");
				return;
			}
			else{
				UART_SENDINFO("Error5");
				return;
			}
			return;
		}
		
		else if (rx_packet[0]=='[' && rx_packet[rx_len - 1]==']'){
			uint8_t mode = 0;
			int i = 1;
			if (ST != 2){
				UART_SENDINFO("Device offline");
				return;
			}
			while(is_num(rx_packet[i]) == 1){
				mode = mode * 10 + rx_packet[i] - '0';
				i++;
			}
			if (mode>=1 && mode<=4 && mode != Mode){
				Mode = mode;
				Mode_change = 1;
				UART_SENDINFO("Got it");
				return;
			}
			else{
				UART_SENDINFO("Error6");
				return;
			}
		}
		else if (rx_len == 1){
			if (rx_packet[0] == '?'){
				switch(ST){
					case 1:
						UART_SENDINFO("Idle");
					break;
					case 2:
						UART_SENDINFO("Busy");
					break;
					case 3:
						UART_SENDINFO("Wait");
					break;
				}
				return;
			}
			else if (rx_packet[0] == '#'){
				sprintf(text, "(%.0f,%.0f)", X_now, Y_now);
				UART_SENDINFO(text);
				return;
			}
		}
		//UART_SENDINFO("Error7");
	}
}

void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t Size){
	if (huart->Instance == USART1){
		if (rx_flag == 0){
			rx_flag = 1;
			rx_len = Size;
			sprintf(text, "size=%d",Size);
			UART_SENDINFO(text);
			HAL_UARTEx_ReceiveToIdle_DMA(&huart1, (uint8_t *)rx_buffer, RX_BUF_SIZE);
			__HAL_DMA_DISABLE_IT(huart1.hdmarx, DMA_IT_HT);  // 关掉半满中断
		}
	}
}

double ADC_GETVOL(ADC_HandleTypeDef *hadc){
	HAL_ADC_Start(hadc);
	uint32_t adc_val;
	if (HAL_ADC_PollForConversion(hadc, 10) == HAL_OK){
		adc_val = HAL_ADC_GetValue(hadc);
	}
	return adc_val*3.3/4096.0;
}

void DATA_UPDATE(){
	switch(ST){
		case 1: // Idle
			v = 0.0;
			__HAL_TIM_SetCompare(&htim3, TIM_CHANNEL_1, 0);
			__HAL_TIM_SetCompare(&htim17, TIM_CHANNEL_1, 0);
			last_tick = current_tick;
		break;
		case 2: // Busy
			
			if (current_tick - last_tick >= 100){
				v = 3.14 * R * freq / 100.0 + B;
				double next_s = v * (current_tick - last_tick) / 1000.0;
				double rest_s = sqrt((Y_next - Y_now) * (Y_next - Y_now) + (X_next - X_now) * (X_next - X_now));
				
				TT += (current_tick - last_tick) * 0.001; // 累计时间
				last_tick = current_tick;
				
				while (next_s >= rest_s){    // 时间段内总路程大于到达下一节点的路程
					nodes[Max_num - RN].is_arrived = 1;
					RN--;
					if (RN == 0){  // 下一节点为终点
						X_now = 0; Y_now = 0;
						X_last = 0; Y_last = 0;
						X_next = nodes[0].X; Y_next = nodes[0].Y;
						v = 0;
						ST = 1;
						RN = Max_num;
						
						TS += rest_s;        // 累加剩余的距离
						
						__HAL_TIM_SetCompare(&htim3, TIM_CHANNEL_1, 0);
						__HAL_TIM_SetCompare(&htim17, TIM_CHANNEL_1, 0);
						
						for(int i = 0; i < Max_num; i++){
							nodes[i].is_arrived = 0;
						}
						return ;
					}
					else{    // 如果不是终点，那么把当前点移到下一节点
						next_s = next_s - rest_s;
						TS += rest_s;                     // 累加已经走过的距离
						X_now = X_next; Y_now = Y_next;
						X_next = nodes[Max_num - RN].X; Y_next = nodes[Max_num - RN].Y;
						rest_s = sqrt((Y_next - Y_now) * (Y_next - Y_now) + (X_next - X_now) * (X_next - X_now));
						
						
					}
				}
				
//				sprintf(text, "%.1f  %.1f  %.1f  ", v, next_s, rest_s);
//				LCD_DisplayStringLine(Line8, (uint8_t *) text);
//				sprintf(text, "%.1f  %.1f  %d  %d  ", X_now, Y_now, X_next, Y_next);
//				LCD_DisplayStringLine(Line9, (uint8_t *) text);
				TS += next_s;        // 累加已经走过的距离
				double cos_for_x = (X_next - X_now) / rest_s;
				double sin_for_y = (Y_next - Y_now) / rest_s;
				X_now += cos_for_x * next_s;
				Y_now += sin_for_y * next_s;
				
			}
			
			switch(Mode){
				case 1:
					ARR1 = 999;
					ARR2 = 999;
				break;
				case 2:
					ARR1 = 249;
					ARR2 = 999;
				break;
				case 3:
					ARR1 = 999;
					ARR2 = 249;
				break;
				case 4:
					ARR1 = 249;
					ARR2 = 249;
				break;
			}
			__HAL_TIM_SetAutoreload(&htim3, ARR1);
			__HAL_TIM_SetAutoreload(&htim17, ARR2);
			
			double volt = ADC_GETVOL(&hadc2);
			if (volt < 0.5){
				__HAL_TIM_SetCompare(&htim3, TIM_CHANNEL_1, 0.10 * (ARR1 + 1));
				__HAL_TIM_SetCompare(&htim17, TIM_CHANNEL_1, 0.05 * (ARR2 + 1));
			}
			else if (volt >= 0.5 && volt < 1.0){
				__HAL_TIM_SetCompare(&htim3, TIM_CHANNEL_1, 0.30 * (ARR1 + 1));
				__HAL_TIM_SetCompare(&htim17, TIM_CHANNEL_1, 0.25 * (ARR2 + 1));
			}
			else if (volt >= 1.0 && volt < 1.5){
				__HAL_TIM_SetCompare(&htim3, TIM_CHANNEL_1, 0.50 * (ARR1 + 1));
				__HAL_TIM_SetCompare(&htim17, TIM_CHANNEL_1, 0.45 * (ARR2 + 1));
			}
			else if (volt >= 1.5 && volt < 2.0){
				__HAL_TIM_SetCompare(&htim3, TIM_CHANNEL_1, 0.70 * (ARR1 + 1));
				__HAL_TIM_SetCompare(&htim17, TIM_CHANNEL_1, 0.65 * (ARR2 + 1));
			}
			else if (volt >= 2.0 && volt < 2.5){
				__HAL_TIM_SetCompare(&htim3, TIM_CHANNEL_1, 0.90 * (ARR1 + 1));
				__HAL_TIM_SetCompare(&htim17, TIM_CHANNEL_1, 0.85 * (ARR2 + 1));
			}
			else if (volt >= 2.5){
				__HAL_TIM_SetCompare(&htim3, TIM_CHANNEL_1, 0.95 * (ARR1 + 1));
				__HAL_TIM_SetCompare(&htim17, TIM_CHANNEL_1, 0.90 * (ARR2 + 1));
			}
			
		break;
		case 3: // Wait
			v = 0.0;
			last_tick = HAL_GetTick();
		break;
	}
}














