// 使用TIM6，每10ms触发一次中断，用于判断按键状态
#include "key_simple.h"

// 初始化 4 个按键的参数
Key_t Keys[4] = {
    {GPIOB, GPIO_PIN_0, 0, 0, 1}, // B1: ID=1
    {GPIOB, GPIO_PIN_1, 0, 0, 2}, // B2: ID=2
    {GPIOB, GPIO_PIN_2, 0, 0, 3}, // B3: ID=3
    {GPIOA, GPIO_PIN_0, 0, 0, 4}  // B4: ID=4
};

// 参数：传入具体的按键结构体指针
uint8_t KEY_SCAN(Key_t *key)
{
	uint8_t key_val = HAL_GPIO_ReadPin(key->port, key->pin);
	uint32_t current_tick = HAL_GetTick();
	uint8_t event = KEY_CHECK; 

	switch (key->state)
	{
		case KEY_CHECK: // CHECK
			if (key_val == 0) 
			{
				key->state = KEY_DEBOUNCE;
				key->tick_start = current_tick;
				return KEY_DEBOUNCE;
			}
			return KEY_CHECK;
			break;

		case KEY_DEBOUNCE: // DEBOUNCE
			if ((current_tick - key->tick_start) > DEB_DELAY) 
			{
				if (key_val == 0) 
				{
					key->state = KEY_PRESSING;
					key->tick_start = current_tick; // 更新时间算长按
					return KEY_PRESSING;
				} 
				else 
				{
					key->state = KEY_CHECK;
					return KEY_CHECK;
				}
			}
			return KEY_DEBOUNCE;
			break;

		case KEY_PRESSING: // PRESSED (判断长按)
			if ((current_tick - key->tick_start) > LONG_GAP) 
			{
				key->state = KEY_WAIT_RELEASE; // 等待松开
				return KEY_LONG;       // 返回长按事件
			}
			if (key_val == 1)  // 松开
			{ 
				key->state = KEY_CHECK_DOUBLE; // 去判断是不是真的松开
				key->tick_start = current_tick;
				return KEY_CHECK_DOUBLE;
			}
			return KEY_PRESSING;
			break;

		case KEY_WAIT_RELEASE: // WAIT RELEASE (长按后的收尾)
			if (key_val == 1) 
			{
				key->state = KEY_CHECK;
				key->tick_start = current_tick;
				return KEY_CHECK;
			}
			return KEY_WAIT_RELEASE;
			break;
				
		case KEY_CHECK_DOUBLE: // CHECK DOUBLE
			if (key_val == 0) // 又按下了
			{ 
				key->state = KEY_DEB_DOUBLE;
				key->tick_start = current_tick;
				return KEY_DEB_DOUBLE;
			}
			else if ((current_tick - key->tick_start) > DB_GAP) // 超时没按
			{ 
				key->state = KEY_CHECK;
				return KEY_SHORT; // 返回短按事件
			}
			return KEY_CHECK_DOUBLE;
			break;

		case KEY_DEB_DOUBLE: // DEBOUNCE 2ND 按下消抖
			if ((current_tick - key->tick_start) > DEB_DELAY)
			{
				if (key_val == 0) 
				{
					key->state = KEY_WAIT_REL_2ND;
					return KEY_DOUBLE;
				}
			}
			return KEY_DEB_DOUBLE;
			break;
				
		case KEY_WAIT_REL_2ND: // WAIT REL 2ND
			if (key_val == 1) 
			{
				key->state = KEY_CHECK;
				key->tick_start = current_tick;
				return KEY_CHECK;
			}
			return KEY_WAIT_REL_2ND;
			break;
				
	}
	
	return event;
}

uint8_t dbpressing_flag = 0;
void KEY_LOOP(void)
{
	uint8_t event[4];
	for (int i = 0; i < 4; i++)
	{
		event[i] = KEY_SCAN(&Keys[i]);  // 获取每个按键的状态
	}
	
	// 双键长按判断
	uint8_t a = 0, b = 1;    // 双键设置
	if ((event[a] == KEY_PRESSING && event[b] == KEY_LONG) || (event[a] == KEY_LONG && event[b] == KEY_PRESSING)) // 一个键在长按间隔期，另一个长按状态
	{
		dbpressing_flag = 1;   // 双键长按标志置1，等待另一个按键度过长按间隔期
	}
	else if (dbpressing_flag == 1)
	{
		if (event[a] != KEY_WAIT_RELEASE && event[b] != KEY_WAIT_RELEASE) // 如果长按间隔期，第一个键已经松开；或者
		{
			dbpressing_flag = 0;   // 恢复标志位
		}
		if (event[a] == KEY_LONG || event[b] == KEY_LONG) // 检测到第二个键度过长按期，执行双键长按程序
		{
			dbpressing_flag = 0;
			LED_Change(7);
		}
	}
	else if (event[a] == KEY_LONG && event[b] == KEY_LONG) // 如果同时检测到长按，必定是双键长按
	{
		dbpressing_flag = 0;
		LED_Change(7);
	}
	else if (dbpressing_flag == 0)    // 不是双键长按等待期（单键长按）的程序
	{
		if (event[a] == KEY_LONG)
		{
			LED_Change(2);
		}
		if (event[b] == KEY_LONG)
		{
			LED_Change(3);
		}
	}
	else 
	{
		dbpressing_flag = 0;
	}
	// 检测两个键同时按下（在长按间隔）
	if(event[a] == KEY_PRESSING && event[b] == KEY_PRESSING)
	{
		LED_Control(6, 1);
	}
	else
	{
		LED_Control(6, 0);
	}
	// 检测到短按
	if (event[0] == KEY_SHORT)
	{
		LED_Change(1);
	}
	// 检测到双击
	if (event[1] == KEY_DOUBLE)
	{
		LED_Change(4);
	}
}








