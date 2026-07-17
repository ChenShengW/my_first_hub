#ifndef __FUN_H
#define __FUN_H

#include "hfile.h"

extern uint8_t rx_data;

void LED_CONTROL(uint8_t led, uint8_t state);
void LED_CHANGE(uint8_t led);
void KEY_LOOP();
void UART_CHECK_STRING();
void EEPROM_WRITE(uint8_t addr, uint8_t dat);
uint8_t EEPROM_READ(uint8_t addr);


#endif
