#include "fun.h"

#define DELAY_DEB 2
#define PI 3.14159

dot rou[15] = {
	{-3, 3}, {-4, 2}, {-5, 1}, {-5, 0}, {-5, -1},
	{-4, -2}, {-3, -3}, {0, -4}, {3, -3}, {4, -2},
	{5, -1}, {5, 0}, {5, 1}, {4, 2}, {3, 3}
};
dot dot37, dot38;
double volt37, volt38, angle37, angle38;

uint8_t ledbuf = 0xFF;
uint8_t key_cnt = 0, mode = 0;
uint32_t lcd_tick = 0;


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
	if (mode == 1){
		LED_CONTROL(1, 1);
	}
	else{
		LED_CONTROL(1, 0);
	}
	if (dot37.x > 0||dot38.x > 0){
		LED_CONTROL(8, 1);
	}
	else{
		LED_CONTROL(8, 0);
	}
}

void KEY_LOOP(){
	uint8_t key_val = HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_0);
	if (key_val == 0){
		key_cnt ++;
	}
	else{
		if (key_cnt <= DELAY_DEB && key_cnt > 0){
			key_cnt ++;
		}
		else if (key_cnt > DELAY_DEB){
			mode ^= 0x01;
			key_cnt = 0;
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
	if (lcd_tick + 100 > current_tick){
		return;
	}
	lcd_tick = current_tick;
	
	char text[21];
	sprintf(text, "       ANGLE        ");
	LCD_DisplayStringLine(Line0, (uint8_t *)text);
	sprintf(text, "    R37:%1.1f  R38:%1.1f", volt37, volt38);
	LCD_DisplayStringLine(Line1, (uint8_t *)text);
	
	LCD_DisplayChar(Line5, (320 - 5 * 16), (uint8_t)'-');
	LCD_DisplayChar(Line5, (320 - 14 * 16), (uint8_t)'=');
}

void LCD_DISPLAYDOT(uint8_t ori, dot A){
	uint8_t x, y;
	if (ori == 37){
		
		x = 320 - (5 + A.x) * 16;
		y = (5 - A.y) * Line1;
		LCD_DisplayChar(y, x, (uint8_t)'*');
	}
	else{
		x = 320 - (14 + A.x) * 16;
		y = (5 - A.y) * Line1;
		LCD_DisplayChar(y, x, (uint8_t)'+');
	}
	
}

void LCD_DOTCLEAR(uint8_t ori, dot A){
	uint8_t x, y;
	if (ori == 37){
		
		x = 320 - (5 + A.x) * 16;
		y = (5 - A.y) * Line1;
		LCD_DisplayChar(y, x, (uint8_t)' ');
	}
	else{
		x = 320 - (14 + A.x) * 16;
		y = (5 - A.y) * Line1;
		LCD_DisplayChar(y, x, (uint8_t)' ');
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


void PARA_COMPUTE(){
	if (mode == 0){
		volt37 = ADC_GETVOL(&hadc2);
		volt38 = ADC_GETVOL(&hadc1);
		angle37 = (volt37 * 270.0) / 3.3 - 225;
		angle38 = (volt38 * 270.0) / 3.3 - 225;
		angle37 *= (PI / 180.0);
		angle38 *= (PI / 180.0);
		dot dot37_temp = dot37, dot38_temp = dot38;
		dot37.x = 4.0 * cos(angle37);
		dot38.x = 4.0 * cos(angle38);
		dot37.y = 4.0 * sin(angle37);
		dot38.y = 4.0 * sin(angle38);
		
		for(int i = 0; i < 15; i++){
			if(dot37.y >= rou[i].y - 0.5 && dot37.y < rou[i].y + 0.5){
				if(i == 7 || dot37.x * rou[i].x >= 0){
					dot37 = rou[i];
				}
			}
			if(dot38.y >= rou[i].y - 0.5 && dot38.y < rou[i].y + 0.5){
				if(i == 7 || dot38.x * rou[i].x >= 0){
					dot38 = rou[i];
				}
			}
		}
		
		if (dot37.y != dot37_temp.y || dot37.x != dot37_temp.x){
			LCD_DOTCLEAR(37, dot37_temp);
			LCD_DISPLAYDOT(37, dot37);
		}
		if (dot38.y != dot38_temp.y || dot38.x != dot38_temp.x){
			LCD_DOTCLEAR(38, dot38_temp);
			LCD_DISPLAYDOT(38, dot38);
		}
		
	}
}
