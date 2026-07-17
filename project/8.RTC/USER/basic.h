#ifndef __BASIC_H
#define __BASIC_H

#include "hfile.h"

typedef enum{
	KEY_CHECK = 0,
	KEY_DEB,
	KEY_PRESS,
	KEY_WAIT_REL
} Key_state;

typedef struct{
	GPIO_TypeDef* port;
	uint16_t pin;
	Key_state state;
	uint32_t tick_start;
} Key_t;

uint8_t buf_READ(uint8_t buf, uint8_t i);
void LED_Control(uint8_t led, uint8_t state);
void LED_Change(uint8_t led);
uint8_t KEY_SCAN(Key_t * key);
void KEY_LOOP(void);
void LCD_REFRESH(void);
void LCD_HIGHLIGHT(uint8_t Line, uint8_t *ptr, uint8_t buf);
void LCD_HIGHLIGHT_CHAR(uint8_t Line, uint16_t y, uint8_t *ptr, uint8_t buf);
double ADC_GETVOL(ADC_HandleTypeDef *hadc);
void PWM_OUTPUT_CONTROL();
void EEPROM_WRITE(uint8_t addr, uint8_t dat);
uint8_t EEPROM_READ(uint8_t addr);
void HAL_RTC_AlarmAEventCallback(RTC_HandleTypeDef *hrtc);

#endif 