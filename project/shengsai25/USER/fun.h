#ifndef __FUN_H
#define __FUN_H

#include "hfile.h"

typedef struct{
	GPIO_TypeDef *GPIO;
	uint16_t pin;
	uint32_t cnt;
	uint8_t state;
}Key_t;

void LED_CONTROL(uint8_t led, uint8_t state);
void LED_CHANGE(uint8_t led);
void LED_REFRESH();
uint8_t KEY_SCAN(Key_t *key);
void KEY_LOOP();
void LCD_REFRESH();
void PARA_TEST();
double ADC_GETVOL(ADC_HandleTypeDef *hadc);
void PWM_CONTROL();
void PARA_COMPUTE();
void ERROR_CHECK();


#endif
