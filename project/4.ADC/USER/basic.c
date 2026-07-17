#include "basic.h"

#define KEY_SHORT  4
#define KEY_LONG   5
#define KEY_DOUBLE 6
#define KEY_REPEAT 7
#define GAP_DEB    30
#define GAP_LONG   800
#define GAP_DB     150
#define GAP_SPEED  200

uint8_t page = 1, current_page = 0; // 目标页面和当前页面
uint8_t ledbuf = 0xFF,              // LED缓冲区
				HIGHLIGHTbuf = 0x01;        // 高亮行缓冲区
uint8_t db_flag_2 = 0;              // 第二个key的双击标志符
uint32_t lcd_tick = 0,              // LCD刷新计时器
				 db_tick_2 = 0;             // 双击等待区计时器

Key_t keys[4] = {
	{GPIOB, GPIO_PIN_0, KEY_CHECK, 0},
	{GPIOB, GPIO_PIN_1, KEY_CHECK, 0},
	{GPIOB, GPIO_PIN_2, KEY_CHECK, 0},
	{GPIOA, GPIO_PIN_0, KEY_CHECK, 0},
};

// 常用函数，读缓冲区的某一位
uint8_t buf_READ(uint8_t buf, uint8_t i){
	return (buf >> i) & 0x01;
}

// LED
void LED_Control(uint8_t led, uint8_t state)
{
	if (state){
		ledbuf &= ~(1 << (led - 1));
	}
	else{
		ledbuf |= (1 << (led - 1));
	}
	GPIOC->ODR = (GPIOC->ODR & 0x00FF) | (ledbuf << 8);
	HAL_GPIO_WritePin(GPIOD, GPIO_PIN_2, GPIO_PIN_SET);
	HAL_GPIO_WritePin(GPIOD, GPIO_PIN_2, GPIO_PIN_RESET);
}

void LED_Change(uint8_t led)
{
	ledbuf ^= (1 << (led - 1));
	GPIOC->ODR = (GPIOC->ODR & 0x00FF) | (ledbuf << 8);
	HAL_GPIO_WritePin(GPIOD, GPIO_PIN_2, GPIO_PIN_SET);
	HAL_GPIO_WritePin(GPIOD, GPIO_PIN_2, GPIO_PIN_RESET);
}

// KEY
uint8_t KEY_SCAN(Key_t * key){
	uint8_t keyval = HAL_GPIO_ReadPin(key->port, key->pin);
	uint32_t current_tick = HAL_GetTick();
	
	switch (key->state){ // 状态机转换写法：if..., 则转换到...状态; elseif..., 则转换到...状态; else, 维持原状态
		case KEY_CHECK:
			key->tick_start = current_tick;
			if (keyval == 0){
				key->state = KEY_DEB;
				return KEY_DEB;
			}
			return KEY_CHECK;
		break;
			
		case KEY_DEB:
			if (current_tick - key->tick_start >= GAP_DEB){
				if (keyval == 0){
					key->state = KEY_PRESS;
					key->tick_start = current_tick;
					return KEY_PRESS;
				}
				else{
					key->state = KEY_CHECK;
					key->tick_start = current_tick;
					return KEY_CHECK;
				}
			}
			return KEY_DEB;
		break;
			
		case KEY_PRESS:
			if (current_tick - key->tick_start >= GAP_LONG){
				key->state = KEY_WAIT_REL;
				key->tick_start = current_tick;
				return KEY_LONG;
			}
			else if (keyval == 1){
				key->state = KEY_CHECK;
				key->tick_start = current_tick;
				return KEY_SHORT;
			}
			return KEY_PRESS;
		break;
			
		case KEY_WAIT_REL:
			if (keyval == 1){
				key->state = KEY_CHECK;
				return KEY_CHECK;
			}
			else if (current_tick - key->tick_start >= GAP_SPEED){
				key->tick_start = current_tick;
				return KEY_REPEAT;
			}
			return KEY_WAIT_REL;
		break;

		default:
			key->state = KEY_CHECK;
			return KEY_CHECK;
			break;
	}
}

void KEY_LOOP(void){
	uint8_t events[4];
	for (int i = 0; i < 4; i++){
		events[i] = KEY_SCAN(&keys[i]);
	}
	uint32_t current_tick = HAL_GetTick();
	
	// 换页
	if (events[0] == KEY_SHORT || events[0] == KEY_REPEAT){
		if (++page > 4){
			page = 1;
		}
	}
	
	switch (page){
		case 1:
			if (events[1] == KEY_SHORT || events[1] == KEY_REPEAT){ // 向上
				if (HIGHLIGHTbuf > 0x01){
					HIGHLIGHTbuf = HIGHLIGHTbuf >> 1;
				}
				else{
					HIGHLIGHTbuf = 0x80;
				}
				break;
			}
			if (events[2] == KEY_SHORT || events[2] == KEY_REPEAT){ // 向上
				if (HIGHLIGHTbuf < 0x80){
					HIGHLIGHTbuf = HIGHLIGHTbuf << 1;
				}
				else{
					HIGHLIGHTbuf = 0x01;
				}
				break;
			}
			if (events[3] == KEY_SHORT){
				for (int i = 0; i < 8; i++){
					if (buf_READ(HIGHLIGHTbuf, i)){
						LED_Change(i+1);
					}
				}
				break;
			}
			break;
			
		default:
			break;
	}
	
//	if (db_flag_2 == 0){           // 不处于双击等待区
//		if (events[1] == KEY_SHORT){ // 第一个单击
//			db_flag_2 = 1;             // 进入双击等待区
//			db_tick_2 = keys[1].tick_start;  // 重置时间
//		}
//		if (events[1] == KEY_LONG){  // 长按
//		}
//	}
//	else if(db_flag_2 == 1){                    // 处于双击等待区
//		if (events[1] == KEY_CHECK && current_tick - db_tick_2 >= GAP_DB){  // 已超时，认为是单击
//			db_flag_2 = 0;
//			
//		}
//		else if (events[1] == KEY_SHORT || events[1] == KEY_LONG){
//			db_flag_2 = 0;
//		}
//	}
}

// LCD
void LCD_REFRESH(void){
	uint32_t current_tick = HAL_GetTick();
	uint8_t current_hlt = 0x00, current_led = 0xFF;
	char text[21];
	if (current_tick - lcd_tick < 100){  // 保证最大刷新率不超过10Hz
		return;
	}
	lcd_tick = current_tick;
	
	// 页面切换与初始化
	if (page != current_page){    // 检测有变化时才要刷新
		LCD_Clear(Black);
		current_page = page;
		switch(page){
			case 1:
				HIGHLIGHTbuf = 0x01;
				current_hlt = HIGHLIGHTbuf;
				current_led = ledbuf;
				LCD_Clear(Black);
				sprintf(text, "        LED        ");
				LCD_DisplayStringLine(Line0, (uint8_t *)text);
				
				for (int i = 0; i < 8; i++){
					if (buf_READ(ledbuf, i) == 1){
						sprintf(text, "LED %d: %3s          ", i, "OFF");
					}
					else{
						sprintf(text, "LED %d: %3s          ", i, "ON");
					}
					LCD_HIGHLIGHT(Line1 * (i + 1), (uint8_t *)text, buf_READ(HIGHLIGHTbuf, i));
				}
				
				sprintf(text, "       page 1       ");
				LCD_DisplayStringLine(Line9, (uint8_t *)text);
			break;
			
			case 2:
				LCD_Clear(Black);
				sprintf(text, "        LCD         ");
				LCD_DisplayStringLine(Line0, (uint8_t *)text);
				sprintf(text, "Edition: 0x%4X", LCD_ReadReg(0));
				LCD_DisplayStringLine(Line1, (uint8_t *)text);
				sprintf(text, "       page 2       ");
				LCD_DisplayStringLine(Line9, (uint8_t *)text);
			break;
			
			case 3:
				LCD_Clear(Black);
				sprintf(text, "        ADC         ");
				LCD_DisplayStringLine(Line0, (uint8_t *)text);
				sprintf(text, "       page 3       ");
				LCD_DisplayStringLine(Line9, (uint8_t *)text);
			break;
			
			case 4:
				LCD_Clear(Black);
				sprintf(text, "       page 4       ");
				LCD_DisplayStringLine(Line9, (uint8_t *)text);
			break;
			
			default:
				page = 1;
			break;
		}
	}
	
	// 第一页内容LED
	if (page == 1){
		if (current_hlt != HIGHLIGHTbuf || current_led != ledbuf){
			for (int i = 0; i < 8; i++){
					if (buf_READ(ledbuf, i) == 1){
						sprintf(text, "LED %d: %3s          ", i, "OFF");
					}
					else{
						sprintf(text, "LED %d: %3s          ", i, "ON");
					}
					LCD_HIGHLIGHT(Line1 * (i + 1), (uint8_t *)text, buf_READ(HIGHLIGHTbuf, i));
			}
			current_hlt = HIGHLIGHTbuf;
			current_led = ledbuf;
		}
		
	}
	
	// 第二页内容LCD
	if (page == 2){
		
	}
	
	// 第三页内容ADC
	if (page == 3){
		sprintf(text, "R37_VOL: %4.3fV", ADC_GETVOL(&hadc2));
		LCD_DisplayStringLine(Line3, (uint8_t *)text);
		
		sprintf(text, "R38_VOL: %4.3fV", ADC_GETVOL(&hadc1));
		LCD_DisplayStringLine(Line5, (uint8_t *)text);
	}
}

void LCD_HIGHLIGHT(uint8_t Line, uint8_t *ptr, uint8_t buf){
	if (buf == 1){
		LCD_SetBackColor(White);
		LCD_SetTextColor(Black);
		LCD_DisplayStringLine(Line, ptr);
		LCD_SetBackColor(Black);
		LCD_SetTextColor(White);
	}
	else{
		LCD_DisplayStringLine(Line, ptr);
	}
}

// ADC
double ADC_GETVOL(ADC_HandleTypeDef *hadc){
	HAL_ADC_Start(hadc);
	uint32_t adc_val = HAL_ADC_GetValue(hadc);
	return adc_val*3.3/4096.0;
}
	


