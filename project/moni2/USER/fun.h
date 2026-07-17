#ifndef __FUN_H
#define __FUN_H

#include "hfile.h"

typedef struct{
	double x;
	double y;
}dot;

void LED_CONTROL(uint8_t led, uint8_t state);
void LED_CHANGE(uint8_t led);
void KEY_LOOP();
double ADC_GETVOL(ADC_HandleTypeDef *hadc);
void LCD_REFRESH();
void PARA_COMPUTE();
void LCD_DISPLAYDOT(uint8_t ori, dot A);
void LED_REFRESH();

#endif
