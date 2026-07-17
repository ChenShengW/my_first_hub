#include "fun.h"

#define KEY_CHECK 0
#define KEY_SHORT 1
#define KEY_LONG  2
#define DELAY_DEB  2
#define DELAY_LONG 200

uint8_t ledbuf = 0xFF;
uint8_t events[4];
uint8_t para_line = 1;
uint8_t page = 1, current_page = 0;
uint32_t lcd_tick = 0;

uint8_t ST = 0;
uint16_t CF = 1000, CF_err, DF = 1000, DF_err, XF;
uint8_t CD = 50, CD_err;
uint16_t FS = 100, FR = 2000, FS_temp = 100, FR_temp = 2000;
uint8_t DS = 1, DR = 80, DS_temp = 1, DR_temp = 80;

RTC_DateTypeDef sData;
RTC_TimeTypeDef sTime, sTime_err;

Key_t keys[4] = {
	{GPIOB, GPIO_PIN_0, 0, 0},
	{GPIOB, GPIO_PIN_1, 0, 0},
	{GPIOB, GPIO_PIN_2, 0, 0},
	{GPIOA, GPIO_PIN_0, 0, 0}
};

void LED_CONTROL(uint8_t led, uint8_t state){
	if(state){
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

void LED_REFRESH(){
	if (page == 1){
		LED_CONTROL(1, 1);
	}
	else{
		LED_CONTROL(1, 0);
	}
	if (ST == 1){
		LED_CONTROL(2, 1);
	}
	else{
		LED_CONTROL(2, 0);
	}
	if (CF > DF + 1000 || DF > CF + 1000){
		LED_CONTROL(3, 1);
	}
	else{
		LED_CONTROL(3, 0);
	}
}

uint8_t KEY_SCAN(Key_t *key){
	uint8_t key_val = HAL_GPIO_ReadPin(key->GPIO, key->pin);
	if(key_val == 0){
		key->cnt++;
		if(key->cnt > DELAY_LONG && key->state == 0){
			key->state = 1;
		}
		return KEY_CHECK;
	}
	else{
		if (key->cnt > 0 && key->cnt <= DELAY_DEB){
			key->cnt ++;
		}
		if(key->state == 0 && key->cnt > DELAY_DEB){
			key->cnt = 0;
			return KEY_SHORT;			
		}
		else if(key->state == 1){
			key->cnt = 0;
			key->state = 0;
			return KEY_LONG;
		}
		return KEY_CHECK;
	}
	key->cnt = 0;
	key->state = 0;
	return KEY_CHECK;
}

void KEY_LOOP(){
	for(int i = 0; i < 4; i++){
		events[i] = KEY_SCAN(&keys[i]);
	}
	if(events[0] == KEY_SHORT){
		page++;
		if(page > 3){
			page = 1;
			para_line = 1;
			PARA_TEST();
		}
	}
	else{
		switch(page){
			case 1:
				if(events[1] == KEY_SHORT){
					ST ^= 0x01;
				}
				else if(events[1] == KEY_LONG){
					sTime.Hours = 0;
					sTime.Minutes = 0;
					sTime.Seconds = 0;
					HAL_RTC_SetTime(&hrtc, &sTime, RTC_FORMAT_BIN);
				}
			break;
			case 2:
				
			break;
			case 3:
				if(events[1] == KEY_SHORT){
					para_line ++;
					if(para_line > 4){
						para_line = 1;
					}
				}
				switch(para_line){
					case 1:
						if(events[2] == KEY_SHORT){
							DS_temp++;
							if(DS_temp > 100){
								DS_temp = 1;
							}
						}
						if(events[3] == KEY_SHORT){
							if(DS_temp <= 1){
								DS_temp = 101;
							}
							DS_temp--;
						}
					break;
					case 2:
						if(events[2] == KEY_SHORT){
							DR_temp+=10;
							if(DR_temp > 100){
								DR_temp = 10;
							}
						}
						if(events[3] == KEY_SHORT){
							if(DR_temp <= 1){
								DR_temp = 110;
							}
							DR_temp-=10;
						}
					break;
					case 3:
						if(events[2] == KEY_SHORT){
							FS_temp+=100;
							if(FS_temp > 10000){
								FS_temp = 100;
							}
						}
						if(events[3] == KEY_SHORT){
							if(FS_temp <= 100){
								FS_temp = 10100;
							}
							FS_temp-=100;
						}
					break;
					case 4:
						if(events[2] == KEY_SHORT){
							FR_temp+=1000;
							if(FR_temp > 10000){
								FR_temp = 1000;
							}
						}
						if(events[3] == KEY_SHORT){
							if(FR_temp <= 1000){
								FR_temp = 11000;
							}
							FR_temp-=1000;
						}
					break;
				}
			break;
		}
	}
}

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim){
	if (htim->Instance == TIM6){
		KEY_LOOP();
	}
}

void LCD_REFRESH(){
	uint32_t current_tick = HAL_GetTick();
	if (current_tick < lcd_tick + 100){
		return;
	}		
	lcd_tick = current_tick;
	char text[21];
	
	if(page != current_page){
		current_page = page;
		switch(page){
			case 1:
				LCD_Clear(Black);
				
				sprintf(text, "       PWM        ");
				LCD_DisplayStringLine(Line1, (uint8_t *)text);
				
			break;
			case 2:
				LCD_Clear(Black);
				
				sprintf(text, "       RECD       ");
				LCD_DisplayStringLine(Line1, (uint8_t *)text);
				
			break;
			case 3:
				LCD_Clear(Black);
				
				sprintf(text, "       PARA       ");
				LCD_DisplayStringLine(Line1, (uint8_t *)text);
				
			break;
		}
	}
	switch(page){
		case 1:
			sprintf(text, "   CF=%dHz           ", CF);
			LCD_DisplayStringLine(Line3, (uint8_t *)text);
			sprintf(text, "   CD=%d%%           ", CD);
			LCD_DisplayStringLine(Line4, (uint8_t *)text);
			sprintf(text, "   DF=%dHz           ", DF);
			LCD_DisplayStringLine(Line5, (uint8_t *)text);
			if(ST == 0){
				sprintf(text, "   ST=UNLOCK        ");
				LCD_DisplayStringLine(Line6, (uint8_t *)text);
			}
			else{
				sprintf(text, "   ST=LOCK          ");
				LCD_DisplayStringLine(Line6, (uint8_t *)text);
			}
			HAL_RTC_GetTime(&hrtc, &sTime, RTC_FORMAT_BIN);
			HAL_RTC_GetDate(&hrtc, &sData, RTC_FORMAT_BIN);
			sprintf(text, "   %02dH%02dM%02dS        ", sTime.Hours, sTime.Minutes, sTime.Seconds);
			LCD_DisplayStringLine(Line7, (uint8_t *)text);
		break;
		case 2:
			sprintf(text, "   CF=%dHz           ", CF_err);
			LCD_DisplayStringLine(Line3, (uint8_t *)text);
			sprintf(text, "   CD=%d%%           ", CD_err);
			LCD_DisplayStringLine(Line4, (uint8_t *)text);
			sprintf(text, "   DF=%dHz           ", DF_err);
			LCD_DisplayStringLine(Line5, (uint8_t *)text);
			sprintf(text, "   XF=%dHz           ", XF);
			LCD_DisplayStringLine(Line6, (uint8_t *)text);
			sprintf(text, "   %02dH%02dM%02dS        ", sTime_err.Hours, sTime_err.Minutes, sTime_err.Seconds);
			LCD_DisplayStringLine(Line7, (uint8_t *)text);
		break;
		case 3:
			sprintf(text, "   DS=%d%%            ", DS_temp);
			LCD_DisplayStringLine(Line3, (uint8_t *)text);
			sprintf(text, "   DR=%d%%            ", DR_temp);
			LCD_DisplayStringLine(Line4, (uint8_t *)text);
			sprintf(text, "   FS=%dHz           ", FS_temp);
			LCD_DisplayStringLine(Line5, (uint8_t *)text);
			sprintf(text, "   FR=%dHz           ", FR_temp);
			LCD_DisplayStringLine(Line6, (uint8_t *)text);
		break;
	}
	
}

double ADC_GETVOL(ADC_HandleTypeDef *hadc){
	HAL_ADC_Start(hadc);
	uint32_t adc_val;
	if (HAL_ADC_PollForConversion(hadc, 10) == HAL_OK){
		adc_val = HAL_ADC_GetValue(hadc);
	}
	return adc_val * 3.3 / 4096;
}

void HAL_TIM_IC_CaptureCallback(TIM_HandleTypeDef *htim){
	if (htim->Instance == TIM2){
		uint32_t freq_cnt, duty_cnt;
		if(htim->Channel == HAL_TIM_ACTIVE_CHANNEL_1){
			freq_cnt = HAL_TIM_ReadCapturedValue(htim, TIM_CHANNEL_1);
			DF = 1000000 / freq_cnt;
		}
		else if(htim->Channel == HAL_TIM_ACTIVE_CHANNEL_2){
			duty_cnt = HAL_TIM_ReadCapturedValue(htim, TIM_CHANNEL_2);
		}
	}
}

void PWM_CONTROL(){
	uint16_t ARR, CRR;
	ARR = 1000000 / CF - 1;
	CRR = CD * (ARR + 1) / 100;
	__HAL_TIM_SetAutoreload(&htim3, ARR);
	__HAL_TIM_SetCompare(&htim3, TIM_CHANNEL_2, CRR);
}

void PARA_TEST(){
	if(DS_temp < DR_temp - 10 && FS_temp < FR_temp - 1000){
		DS = DS_temp;
		DR = DR_temp;
		FS = FS_temp;
		FR = FR_temp;
	}
	else{
		DS_temp = DS;
		DR_temp = DR;
		FS_temp = FS;
		FR_temp = FR;
	}
}

void PARA_COMPUTE(){
	if(ST == 0){
		uint8_t nA, nB, mA, mB;
		
		nB = (FR - 1000) / FS;
		nA = (DR - 10) / DS;
		
		mB = (ADC_GETVOL(&hadc1) * (nB + 1)) / 3.3;
		mA = (ADC_GETVOL(&hadc2) * (nA + 1)) / 3.3;
		
		CF = mB * FS + 1000;
		CD = mA * DS + 10;
		PWM_CONTROL();
	}
}

void ERROR_CHECK(){
	if (CF > DF + 1000){
		XF = CF - DF;
		CF_err = CF;
		CD_err = CD;
		DF_err = DF;
		HAL_RTC_GetTime(&hrtc, &sTime_err, RTC_FORMAT_BIN);
		HAL_RTC_GetDate(&hrtc, &sData, RTC_FORMAT_BIN);
	}
	else if (DF > CF + 1000){
		XF = DF - CF;
		CF_err = CF;
		CD_err = CD;
		DF_err = DF;
		HAL_RTC_GetTime(&hrtc, &sTime_err, RTC_FORMAT_BIN);
		HAL_RTC_GetDate(&hrtc, &sData, RTC_FORMAT_BIN);
	}
}





