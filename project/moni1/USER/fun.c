#include "fun.h"

#define KEY_CHECK 0
#define KEY_SHORT 1
#define KEY_LONG  2
#define DELAY_DEB 2

uint8_t ledbuf = 0xFF, LED8_flag = 0, LED8_cnt;
uint8_t events[4] = {0};
uint32_t lcd_tick = 0;
uint8_t page = 0, current_page = 1;
uint8_t rx_data;

uint8_t mode = 0;// 0manu, 1auto
uint16_t rpm = 200;
uint8_t temp_th = 30;
double volt = 1.65, temp = 40.0;

typedef struct{
	GPIO_TypeDef *GPIO; 
	uint16_t Pin;
	uint32_t cnt;
	uint8_t long_flag;
}key_t;
key_t keys[4] ={
	{GPIOB, GPIO_PIN_0, 0, 0},
	{GPIOB, GPIO_PIN_1, 0, 0},
	{GPIOB, GPIO_PIN_2, 0, 0},
	{GPIOA, GPIO_PIN_0, 0, 0}
};

// led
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

void LED_DISPLAY(){
	if (current_page == 1){
		LED_CONTROL(1, 1);
	}
	else{
		LED_CONTROL(1, 0);
	}
	
	if (current_page == 2){
		LED_CONTROL(2, 1);
	}
	else{
		LED_CONTROL(2, 0);
	}
	
	if (mode == 1){
		LED_CONTROL(3, 1);
	}
	else{
		LED_CONTROL(3, 0);
	}
	
	if (rpm > 800){
		LED8_flag = 1;
		if (LED8_cnt >= 10){
			LED8_cnt = 0;
			LED_CHANGE(8);
		}
	}
	else{
		LED_CONTROL(8, 0);
		LED8_cnt = 0;
		LED8_flag = 0;
	}
}

// key
uint8_t KEY_SCAN(key_t *key){
	uint8_t key_val = HAL_GPIO_ReadPin(key->GPIO, key->Pin);
	if (key_val == 0){
		key->cnt ++;
		return KEY_CHECK;
	}
	else{		
		if (key->cnt > DELAY_DEB){
			key->cnt = 0;
			return KEY_SHORT;
		}
		else if (key->cnt > 0){
			key->cnt++;
			return KEY_SHORT;
		}
	}
	key->cnt = 0;
	return KEY_CHECK;
}

void KEY_LOOP(){
	for(int i = 0; i < 4; i++){
		events[i] = KEY_SCAN(&keys[i]);
	}
	if (events[3] == KEY_SHORT){
		page++;
		if(page > 2){
			page = 1;
		}
	}
	else{
		switch(page){
			case 1:
				if (events[0] == KEY_SHORT){
					mode ^= 0x01;
				}
				else if (events[1] == KEY_SHORT){
					if (mode == 0){
						rpm += 100;
						if (rpm > 1000){
							rpm = 100;
						}
					}
				}
				else if (events[2] == KEY_SHORT){
					if (mode == 0){
						if (rpm <= 100){
							rpm = 1100;
						}
						rpm -= 100;
					}
				}
			break;
			case 2:
				if (events[1] == KEY_SHORT){
					temp_th += 5;
					if (temp_th > 60){
						temp_th = 30;
					}
				}
				else if (events[2] == KEY_SHORT){
					if (temp_th <= 30){
						temp_th = 65;
					}
					temp_th -= 5;
				}
			break;
		}
	}
}

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim){
	if (htim->Instance == TIM6){
		KEY_LOOP();
		if (LED8_flag){
			LED8_cnt++;
		}
	}
}

//lcd
void LCD_REFRESH(){
	uint32_t current_tick = HAL_GetTick();
	if (current_tick < lcd_tick + 100){
		return;
	}
	lcd_tick = current_tick;
	char text[21];
	
	if (page != current_page){
		current_page = page;
		switch(page){
			case 1:
				LCD_Clear(Black);
				sprintf(text, "        DATA        ");
				LCD_DisplayStringLine(Line1, (uint8_t *)text);
				
			break;
			case 2:
				LCD_Clear(Black);
				sprintf(text, "        SET         ");
				LCD_DisplayStringLine(Line1, (uint8_t *)text);
				
			break;
			default:
				page = 1;
			break;
		}
	}
	
	switch(page){
		case 1:
			if (mode == 0){
				sprintf(text, "      MODE:MANU     ");
				LCD_DisplayStringLine(Line3, (uint8_t *)text);
			}
			else{
				sprintf(text, "      MODE:AUTO     ");
				LCD_DisplayStringLine(Line3, (uint8_t *)text);
			}
			sprintf(text, "      TEMP:%.1f      ", temp);
			LCD_DisplayStringLine(Line4, (uint8_t *)text);
			sprintf(text, "      SPEED:%d       ", rpm);
			LCD_DisplayStringLine(Line5, (uint8_t *)text);
		break;
		case 2:
			sprintf(text, "      TH:%d          ", temp_th);
			LCD_DisplayStringLine(Line3, (uint8_t *)text);
		break;
	}
}

//adc
double ADC_GETVOL(){
	HAL_ADC_Start(&hadc2);
	uint32_t adc_val = HAL_ADC_GetValue(&hadc2);
	return adc_val *3.3 / 4096.0;
}

// PARA
void PARA_COMPUTE(){
	// temp
	volt = ADC_GETVOL();
	if (volt > 3){
		temp = 80;
	}
	else if (volt < 0.3){
		temp = 0;
	}
	else {
		temp = 80.0 * (volt - 0.3) / 2.7;
	}
	
	// rpm
	if (mode == 1){
		if (temp > temp_th){
			rpm = (temp - temp_th) * 20;	
			if (rpm < 100){
				rpm = 100;
			}
		}
	}
}

// PWM
void PWM_REFRESH(){
	__HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_2, rpm);
}

// UART
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart){
	if (huart->Instance == USART1){
		if (rx_data == 'M'){
			if (mode){
				printf("Mode:AUTO\r\n");
			}
			else{
				printf("Mode:MANU\r\n");
			}
		}
		else if(rx_data == 'T'){
			printf("Temp:%.1f\r\n", temp);
		}
		else if(rx_data == 'S'){
			printf("Speed:%d\r\n", rpm);
		}
		else{
			printf("ERROR\r\n");
		}
		HAL_UART_Receive_IT(&huart1, &rx_data, 1);
	}
}

