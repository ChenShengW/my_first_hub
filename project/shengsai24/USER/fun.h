#ifndef __FUN_H
#define __FUN_H

#include "hfile.h"


void LED_CONTROL(uint8_t led, uint8_t state);
void LCD_REFRESH();
void LCD_Displayhlt(uint8_t Line, uint8_t *ptr, uint8_t hlt_flag);
void LED_REFRESH();
void ERR_CHECK();

#endif 
