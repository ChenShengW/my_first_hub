#include "fun.h"

#define KEY_CHECK  0
#define KEY_SHORT  1
#define KEY_LONG   2

#define DELAY_DEB  2
#define DELAY_LONG 100

uint8_t ledbuf = 0xFF;

uint8_t rx_data, rx_index = 0;
char rx_buffer[51];
uint8_t rx_flag = 0;
uint32_t rx_tick = 0;

typedef struct{
	GPIO_TypeDef *GPIO;
	uint16_t Pin;
	uint32_t cnt;
	uint8_t state;
}key_t;

key_t keys[4] = {
	{GPIOB, GPIO_PIN_0, 0, 0},
	{GPIOB, GPIO_PIN_1, 0, 0},
	{GPIOB, GPIO_PIN_2, 0, 0},
	{GPIOA, GPIO_PIN_0, 0, 0},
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

uint8_t KEY_SCAN(key_t * key){
	uint8_t key_val = HAL_GPIO_ReadPin(key->GPIO, key->Pin);
	
	if (key_val == 0){
		key->cnt++;
		if (key->cnt > DELAY_LONG && key->state == 0){
			key->state = 1;
			return KEY_LONG;
		}
		
		return KEY_CHECK;
	}
	else if (key_val == 1){
		if (key->cnt <= DELAY_DEB && key->cnt > 0){
			key->cnt++;
			return KEY_CHECK;			
		}
		else if (key->cnt > DELAY_DEB && key->state == 0){
			key->state = 0;
			key->cnt = 0;
			return KEY_SHORT;
		}
		key->state = 0;
		key->cnt = 0;
		return KEY_CHECK;
	}
	return KEY_CHECK;
}

void KEY_LOOP(){
	uint8_t events[4];
	for(int i = 0; i < 4; i++){
		events[i] = KEY_SCAN(&keys[i]);
	}
	if (events[0] == KEY_SHORT){
		LED_CHANGE(1);
	}
	else if (events[0] == KEY_LONG){
		LED_CHANGE(1);
	}
	
	if (events[1] == KEY_SHORT){
		char text[21];
		sprintf(text, "    eeprom:%d     ", EEPROM_READ(0x00));
		LCD_DisplayStringLine(Line3, (uint8_t *)text);
	}
	else if (events[1] == KEY_LONG){
		LED_CHANGE(3);
		//EEPROM_WRITE(0, 74);
	}
}

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim){
	if (htim->Instance == TIM6){
		KEY_LOOP();
	}
}




// UART
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart){
	if (huart->Instance == USART1){
		rx_buffer[rx_index] = (char)rx_data;
		rx_index++;
		if(rx_index >= 51){
			rx_index = 0;
		}
		rx_tick = HAL_GetTick();
		rx_flag = 1;
		
		HAL_UART_Receive_IT(&huart1, &rx_data, 1);
	}
}

void UART_CHECK_STRING(){
	uint32_t current_tick = HAL_GetTick();
	if(current_tick > rx_tick + 10 && rx_flag == 1){
		rx_buffer[rx_index] = '\0';		
		
		printf("%s\r\n", rx_buffer);
		if (strcmp(rx_buffer, "LED_ON") == 0){
			LED_CONTROL(2, 1);
		}
		else if (strcmp(rx_buffer, "LED_OFF") == 0){
			LED_CONTROL(2, 0);
		}
		
		memset(rx_buffer, 0, sizeof(rx_buffer));
		rx_flag = 0;
		rx_index = 0;
	}
}

// EEPROM
void EEPROM_WRITE(uint8_t addr, uint8_t dat){
	I2CStart();
	I2CSendByte(0xA0);
	I2CWaitAck();
	I2CSendByte(addr);
	I2CWaitAck();
	
	I2CSendByte(dat);
	I2CWaitAck();
	I2CStop();
	
	HAL_Delay(5);
}

uint8_t EEPROM_READ(uint8_t addr){
	uint8_t dat;
	
	I2CStart();
	I2CSendByte(0xA0);
	I2CWaitAck();
	I2CSendByte(addr);
	I2CWaitAck();
	
	I2CStart();
	I2CSendByte(0xA1);
	I2CWaitAck();
	dat = I2CReceiveByte();
	I2CSendAck();
	I2CStop();
	
	return dat;
}



