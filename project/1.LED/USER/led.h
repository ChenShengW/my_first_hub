/* 1. 防止重复包含的宏定义（固定格式，必须有） */
#ifndef __LED_H
#define __LED_H

#include "main.h" // 包含此文件后，才能使用 HAL 库的函数和引脚定义

void LED_Control(uint8_t led, uint8_t state); // 控制开关：1 开，0 关

#endif