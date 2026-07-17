#include "fun.h"

#define KEY_CHECK  1
#define KEY_SHORT  2
#define KEY_LONG   3
#define KEY_LLONG  4
#define KEY_HOLD   5

#define DELAY_DEB   2
#define DELAY_LONG  200
#define DELAY_LLONG 300


uint8_t ledbuf = 0xFF, page = 1, current_page = 0;
uint8_t events[4], slct = 1;
uint32_t lcd_tick = 0, current_tick = 0;
uint32_t cnt1 = 0, cnt2 = 0, ARR = 100, CMP = 0;

uint8_t A_value = 0, code_size = 0, D = 20, CH = 6, OD = 20, RETRY = 4, WAIT = 10;
uint16_t F = 10, T = 10, T_rest = 0;
double OF = 10000.0, CF = 0.0, CF_s = 0.0, CF_f = 0.0;

uint8_t SN = 0, FN = 0, OUTP = 0, cnt_10ms_w = 0, cnt_10ms_t = 0;

char code_temp[20] = "\0", code[20] = "A35#", code_one;
char text[25] = "\0";

char rx_buffer[50] = "\0", rx_packet[50] = "\0";
char rx_text[50] = "\0";
uint8_t rx_flag = 0, rx_len = 0;

RTC_TimeTypeDef sTime = {0}, sTime_s = {0}, sTime_f = {0};
RTC_DateTypeDef sDate = {0};


key_t keys[4] = {
	{GPIOB, GPIO_PIN_0},
	{GPIOB, GPIO_PIN_1},
	{GPIOB, GPIO_PIN_2},
	{GPIOA, GPIO_PIN_0},
};

void LED_CONTROL(uint8_t led, uint8_t state){
	if (state){
		ledbuf &= ~(1 << (led - 1));
	}
	else{
		ledbuf |= (1 << (led - 1));
	}
	GPIOC->ODR = (GPIOC->ODR & 0x00FF) | (ledbuf << 8);
	HAL_GPIO_WritePin(GPIOD, GPIO_PIN_2, GPIO_PIN_SET);
	HAL_GPIO_WritePin(GPIOD, GPIO_PIN_2, GPIO_PIN_RESET);
}

void LED_CHANGE(uint8_t led){
	ledbuf ^= (1 << (led - 1));
	GPIOC->ODR = (GPIOC->ODR & 0x00FF) | (ledbuf << 8);
	HAL_GPIO_WritePin(GPIOD, GPIO_PIN_2, GPIO_PIN_SET);
	HAL_GPIO_WritePin(GPIOD, GPIO_PIN_2, GPIO_PIN_RESET);
}

uint8_t KEY_SCAN(key_t *key){
	uint8_t key_val = HAL_GPIO_ReadPin(key->GPIO, key->pin);
	if (key_val == 0){
		key->cnt++;
		if (key->cnt > DELAY_LONG && key->long_flag == 0){
			key->long_flag = 1;
			return KEY_HOLD;
		}
		else if (key->cnt > DELAY_LLONG && key->long_flag == 1){
			key->long_flag = 2;
			return KEY_HOLD;
		}
		else if (key->cnt > DELAY_DEB){
			return KEY_HOLD;
		}
		return KEY_CHECK;
	}
	else{
		if (key->cnt <= DELAY_DEB){
			return KEY_CHECK;
		}
		else if(key->long_flag == 0){
			key->long_flag = 0;
			key->cnt = 0;
			return KEY_SHORT;
		}
		else if(key->long_flag == 1){
			key->long_flag = 0;
			key->cnt = 0;
			return KEY_LONG;
		}
		else if(key->long_flag == 2){
			key->long_flag = 0;
			key->cnt = 0;
			return KEY_LLONG;
		}
		return KEY_CHECK;
	}
}

void KEY_LOOP(){
	for(int i = 0; i < 4; i++){
		events[i] = KEY_SCAN(&keys[i]);
	}
	if (events[0] == KEY_SHORT){
		if (page == 3){
			page = 1;
		}
		else if (page < 3){
			page ++;
			slct = 1;
		}
	}
	switch(page){
		case 1:
			if (events[1] == KEY_SHORT){
				sprintf(code_temp, "%s%c", code_temp, code_one);
				code_one = '\0';
			}
			if (events[1] == KEY_LONG || events[1] == KEY_LLONG){
				memset(code_temp, 0, strlen(code_temp));
			}
			if (events[2] == KEY_SHORT){
				OUTP = 1;
			}
		break;
		case 2:
			if (events[1] == KEY_SHORT){
				if (slct >= 4){
					slct = 0;
				}
				slct++;
			}
			if (events[2] == KEY_SHORT){
				if (slct == 1){
					if (F >= 999){
						F = 0;
					}
					F+=1;
					
				}
				else if (slct == 2){
					if (D >= 100){
						D = 0;
					}
					D+=5;
					
				}
				else if (slct == 3){
					if (T >= 100){
						T = 0;
					}
					T+=1;
					
				}
				else if (slct == 4){
					if (CH == 6){
						CH = 7;
					}
					else if (CH == 7){
						CH = 6;
					}
				}
			}
			if (events[3] == KEY_SHORT){
				if (slct == 1){
					if (F == 1){
						F = 1000;
					}
					F -= 1;
					
				}
				else if (slct == 2){
					if (D == 5){
						D = 105;
					}
					D -= 5;
					
				}
				else if (slct == 3){
					if (T == 1){
						T = 100;
					}
					T -= 1;
					
				}
				else if (slct == 4){
					if (CH == 6){
						CH = 7;
					}
					else if (CH == 7){
						CH = 6;
					}
				}
			}
		break;
		case 3:
			
		break;
	}
	
}

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim){
	if (htim->Instance ==  TIM6){
		KEY_LOOP();
		if (WAIT > 0){
			cnt_10ms_w++;
		}
		if (T_rest > 0){
			cnt_10ms_t++;
		}
	}
}

void LCD_REFRESH(){
	if (current_tick - lcd_tick < 100){
		return;
	}
	lcd_tick = current_tick;
	
	if (page != current_page){
		current_page = page;
		switch(page){
			case 1:
				LCD_Clear(Black);
				sprintf(text, "       IDLE         ");
				LCD_DisplayStringLine(Line1, (uint8_t *)text);
			break;
			case 2:
				LCD_Clear(Black);
				sprintf(text, "       PARA         ");
				LCD_DisplayStringLine(Line1, (uint8_t *)text);
			break;
			case 3:
				LCD_Clear(Black);
				sprintf(text, "       RECD         ");
				LCD_DisplayStringLine(Line1, (uint8_t *)text);
			break;
			case 4:  // 成功
				LCD_Clear(Black);
				sprintf(text, "       OUTP         ");
				LCD_DisplayStringLine(Line1, (uint8_t *)text);
			break;
			case 5:  // 失败
				LCD_Clear(Black);
				sprintf(text, "       OUTP         ");
				LCD_DisplayStringLine(Line1, (uint8_t *)text);
			break;
		}
	}
	
	switch(page){  
		case 1:
			sprintf(text, "    UN:%s        ", code_temp);
			LCD_DisplayStringLine(Line3, (uint8_t *)text);
			sprintf(text, "volt:%.1f  input:%c   ", ADC_GETVOL(&hadc2), code_one);
			LCD_DisplayStringLine(Line4, (uint8_t *)text);
			HAL_RTC_GetTime(&hrtc, &sTime, RTC_FORMAT_BIN);
			HAL_RTC_GetDate(&hrtc, &sDate, RTC_FORMAT_BIN);
			sprintf(text, "     %02d:%02d:%02d     ", sTime.Hours, sTime.Minutes, sTime.Seconds);
			LCD_DisplayStringLine(Line6, (uint8_t *)text);
			sprintf(text, "     %02d-%02d-%02d     ", sDate.Year, sDate.Month, sDate.Date);
			LCD_DisplayStringLine(Line5, (uint8_t *)text);
		break;
		case 2:
			sprintf(text, "    F:%dKHz       ", F);
			LCD_DisplayStringLine(Line3, (uint8_t *)text);
			sprintf(text, "    D:%d%%         ", D);
			LCD_DisplayStringLine(Line4, (uint8_t *)text);
			sprintf(text, "    T:%d          ", T);
			LCD_DisplayStringLine(Line5, (uint8_t *)text);
			sprintf(text, "    CH:PA%d        ", CH);
			LCD_DisplayStringLine(Line6, (uint8_t *)text);
		
		break;
		case 3:
			if (SN == 0){
				sprintf(text, "  SN=NA           ");
				LCD_DisplayStringLine(Line3, (uint8_t *)text);
				sprintf(text, "  ST=NA           ");
				LCD_DisplayStringLine(Line4, (uint8_t *)text);
			}
			else{
				sprintf(text, "  SN=%d           ", SN);
				LCD_DisplayStringLine(Line3, (uint8_t *)text);
				sprintf(text, "  ST=%.1f@%02d:%02d:%02d    ", CF_s, sTime_s.Hours, sTime_s.Minutes, sTime_s.Seconds);
				LCD_DisplayStringLine(Line4, (uint8_t *)text);
			}
			if (FN == 0){
				sprintf(text, "  FN=NA           ");
				LCD_DisplayStringLine(Line5, (uint8_t *)text);
				sprintf(text, "  FT=NA           ");
				LCD_DisplayStringLine(Line6, (uint8_t *)text);
			}
			else{
				sprintf(text, "  FN=%d           ", FN);
				LCD_DisplayStringLine(Line5, (uint8_t *)text);
				sprintf(text, "  FT=%.1f@%02d:%02d:%02d    ", CF_f, sTime_f.Hours, sTime_f.Minutes, sTime_f.Seconds);
				LCD_DisplayStringLine(Line6, (uint8_t *)text);
			}
		break;
		case 4:   // 成功
			sprintf(text, "  T:%02d        ", T_rest);
			LCD_DisplayStringLine(Line3, (uint8_t *)text);
			sprintf(text, "  OF:%.1fKHz      ", OF);
			LCD_DisplayStringLine(Line4, (uint8_t *)text);
			sprintf(text, "  OD:%d%%         ", D);
			LCD_DisplayStringLine(Line5, (uint8_t *)text);
			sprintf(text, "  CF:%.1fKHz      ", CF);
			LCD_DisplayStringLine(Line6, (uint8_t *)text);
		
		break;
		case 5:   // 失败
			if(RETRY > 0){
				sprintf(text, "       FAIL        ");
				LCD_DisplayStringLine(Line3, (uint8_t *)text);
				sprintf(text, "      RETRY:%d       ", RETRY);
				LCD_DisplayStringLine(Line4, (uint8_t *)text);
			}
			else if (RETRY == 0){
				sprintf(text, "       LOCK        ");
				LCD_DisplayStringLine(Line3, (uint8_t *)text);
				sprintf(text, "      RETRY:%d       ", RETRY);
				LCD_DisplayStringLine(Line4, (uint8_t *)text);
				sprintf(text, "      WAIT:%02d       ", WAIT);
				LCD_DisplayStringLine(Line5, (uint8_t *)text);
			}
		
		break;
	}
}

double ADC_GETVOL(ADC_HandleTypeDef *hadc){
	HAL_ADC_Start(hadc);
	uint32_t adc_val;
	if(HAL_ADC_PollForConversion(hadc, 10) == HAL_OK){
		adc_val = HAL_ADC_GetValue(hadc);
	}
	return adc_val * 3.3 / 4096.0;
}

void HAL_TIM_IC_CaptureCallback(TIM_HandleTypeDef *htim){
	if(htim->Instance == TIM3){
		if(htim->Channel == HAL_TIM_ACTIVE_CHANNEL_1){
			cnt1 = HAL_TIM_ReadCapturedValue(htim, TIM_CHANNEL_1);
			if (cnt1 > 0){
				CF = 1000.0 / cnt1;
			}
		}
	}
}

void CODE_INPUT(){
	A_value = ADC_GETVOL(&hadc2) * 255.0 / 3.3; // R37
	switch(A_value / 10){
		case 0:	code_one = '0';	break;
		case 1:	code_one = '1';	break;
		case 2:	code_one = '2';	break;
		case 3:	code_one = '3';	break;
		case 4:	code_one = '4';	break;
		case 5:	code_one = '5'; break;
		case 6:	code_one = '6';	break;
		case 7:	code_one = '7';	break;
		case 8:	code_one = '8';	break;
		case 9:	code_one = '9';	break;
		case 10:	code_one = 'A';	break;
		case 11:	code_one = 'B';	break;
		case 12:	code_one = 'C';	break;
		case 13:	code_one = 'D';	break;
		case 14:	code_one = 'E';	break;
		case 15:	code_one = 'F';	break;
		case 16:	code_one = 'X';	break;
		case 17:	code_one = 'Y';	break;
		case 18:	code_one = 'Z';	break;
		case 19:	code_one = '@';	break;
		case 20:	code_one = '#';	break;
		case 21:	code_one = '$';	break;
		case 22:	code_one = '%';	break;
		case 23:	code_one = '&';	break;
		case 24:	code_one = '=';	break;
		case 25:	code_one = '+';	break;
	}
	
}

void CODE_CHECK(){
	if (OUTP == 1){
		OUTP = 0;
		if (strncmp(code, code_temp, 21) == 0){
			page = 4;
			SN++;
			RETRY = 4;
			T_rest = T;
			CF_s = CF;
			sTime_s.Hours = sTime.Hours;
			sTime_s.Minutes = sTime.Minutes;
			sTime_s.Seconds = sTime.Seconds;
		}
		else{
			page = 5;
			RETRY--;
			FN++;
			CF_f = CF;
			if (RETRY == 0){
				WAIT = 10;
			}
			else{
				WAIT = 3;
			}
			sTime_f.Hours = sTime.Hours;
			sTime_f.Minutes = sTime.Minutes;
			sTime_f.Seconds = sTime.Seconds;
		}
	} 
	switch(page){
		case 4:
			if (cnt_10ms_t >= 100){
				T_rest--;
				cnt_10ms_t = 0;
			}
			if (T_rest == 0){
				page = 1;
			}
		break;
		case 5:
			if (cnt_10ms_w >= 100){
				WAIT--;
				cnt_10ms_w = 0;
			}
			if (WAIT == 0){
				page = 1;
				if (RETRY == 0){
					RETRY = 4;
				}
			}
		break;
		default:
			
		break;
	}
}

void PWM_SET(){
	if (T_rest > 0){
		OF = F + ADC_GETVOL(&hadc1) * 1.0 / 3.3 - 0.5;
		ARR = 8000.0 / OF - 1;
		CMP = D * (ARR + 1) / 100.0;
		if (CH == 6){
			__HAL_TIM_SetAutoreload(&htim16, ARR);
			__HAL_TIM_SetCompare(&htim16, TIM_CHANNEL_1, CMP);
			__HAL_TIM_SetCompare(&htim17, TIM_CHANNEL_1, 0);
		}
		else{
			__HAL_TIM_SetAutoreload(&htim17, ARR);
			__HAL_TIM_SetCompare(&htim17, TIM_CHANNEL_1, CMP);
			__HAL_TIM_SetCompare(&htim16, TIM_CHANNEL_1, 0);
		}
		
	}
	else{
		__HAL_TIM_SetCompare(&htim17, TIM_CHANNEL_1, 0);
		__HAL_TIM_SetCompare(&htim16, TIM_CHANNEL_1, 0);
	}
}

void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t Size){
	if (huart->Instance == USART1){
		if (rx_flag == 0){
			LED_CHANGE(1);
			rx_flag = 1;
			rx_len = Size;
//			UART_SENDINFO(rx_buffer);
			HAL_UARTEx_ReceiveToIdle_DMA(&huart1, (uint8_t *)rx_buffer, 50);
			__HAL_DMA_DISABLE_IT(huart1.hdmarx, DMA_IT_HT);
		}
		
	}
	
}

uint8_t UART_SENDINFO(char *ptr){
	uint32_t start_tick = 0;
	while(huart1.gState != HAL_UART_STATE_READY){
		if(HAL_GetTick() - start_tick > 100){
			return 0;
		}
	}
	sprintf(rx_text, "%s\r\n", ptr);
	HAL_UART_Transmit_DMA(&huart1, (uint8_t *)rx_text, strlen(rx_text));
	return 1;
}

char new_code[20] = "\0";

void UART_PROCESS(){
	if (rx_flag == 1){
		strncpy(rx_packet, rx_buffer, rx_len);
		rx_packet[rx_len] = '\0';
		memset(rx_buffer, 0, rx_len+1);
		rx_flag = 0;
		if (strncmp(rx_packet, "?", 1) == 0 && rx_len == 1){
			UART_SENDINFO(code);
		}
		else if(strncmp(rx_packet, "SET:", 4)){
			sscanf(rx_packet, "SET:%s", new_code);
			for(int i = 0; i < sizeof(new_code)-1; i++){
				
			}
		}
	}
}







