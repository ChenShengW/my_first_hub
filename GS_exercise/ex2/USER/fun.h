#ifndef __FUN_H
#define __FUN_H

#include "hfile.h"

extern uint32_t current_tick;
extern char rx_buffer[50];

typedef struct{
	GPIO_TypeDef * GPIO;
	uint16_t pin;
	uint32_t cnt;
	uint8_t long_flag;
}key_t;

void LED_CONTROL(uint8_t led, uint8_t state);
void LED_CHANGE(uint8_t led);
uint8_t KEY_SCAN(key_t *key);
void KEY_LOOP();
void LCD_REFRESH();
double ADC_GETVOL(ADC_HandleTypeDef *hadc);
void CODE_INPUT();
void CODE_CHECK();
void PWM_SET();
uint8_t UART_SENDINFO(char *ptr);
void UART_PROCESS();

#endif
