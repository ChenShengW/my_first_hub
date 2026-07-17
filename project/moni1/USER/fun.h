#ifndef __FUN_H
#define __FUN_H

#include "hfile.h"

extern uint8_t rx_data;

void LED_CONTROL(uint8_t led, uint8_t state);
void LED_CHANGE(uint8_t led);
void LED_DISPLAY();
void LCD_REFRESH();
double ADC_GETVOL();
void PWM_REFRESH();
void PARA_COMPUTE();

#endif
