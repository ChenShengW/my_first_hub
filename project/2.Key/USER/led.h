/* 1. 防止重复包含的宏定义（固定格式，必须有） */
#ifndef __LED_H
#define __LED_H

#include "hfile.h"

void LED_Control(uint8_t led, uint8_t state); // 控制开关：1 开，0 关
void LED_Change(uint8_t led); // 改变灯的状态

#endif