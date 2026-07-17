#include "led.h"

uint8_t ledbuf = 0xFF;

void LED_Control(uint8_t led, uint8_t state)
{
	if(state)
	{
		ledbuf &= ~(1 << (led - 1));
	}
	else
	{
		ledbuf |= (1 << (led - 1));
	}
	GPIOC->ODR = (GPIOC->ODR & 0x00FF) | (ledbuf << 8);
	HAL_GPIO_WritePin(GPIOD, GPIO_PIN_2, GPIO_PIN_SET);
	HAL_GPIO_WritePin(GPIOD, GPIO_PIN_2, GPIO_PIN_RESET);
}