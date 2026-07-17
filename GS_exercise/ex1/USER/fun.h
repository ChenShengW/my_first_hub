#ifndef __FUN_H
#define __FUN_H

#include "hfile.h"

#define RX_BUF_SIZE 410
extern char rx_buffer[RX_BUF_SIZE];
extern char rx_text[30];
extern uint32_t current_tick;

typedef struct{
	GPIO_TypeDef *GPIO;
	uint16_t pin;
	uint32_t cnt;
	uint8_t long_flag;
}key_t;

typedef struct{
	uint8_t is_arrived;
	uint16_t X;
	uint16_t Y;
}Position_list;

void LED_CONTROL(uint8_t led, uint8_t state);
void LED_CHANGE(uint8_t led);
uint8_t KEY_SCAN(key_t *key);
void KEY_LOOP();
void LCD_REFRESH();
uint8_t UART_SENDINFO(char *ptr);
void UART_PROCESS();
void DATA_UPDATE();

#endif
