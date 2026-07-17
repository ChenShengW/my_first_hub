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
				HIGHLIGHTbuf = 0x01,        // 高亮行缓冲区
				HIGHLIGHTcharbuf = 0x01;    // 高亮字缓冲区  
uint8_t current_hlt = 0x00, 
			  current_led = 0xFF, 
				current_hltc = 0x00, 
				current_duty = 0x00;
uint32_t current_freq = 0x0000;				
uint8_t db_flag_2 = 0;              // 第二个key的双击标志符
uint32_t lcd_tick = 0,              // LCD刷新计时器
				 db_tick_2 = 0;             // 双击等待区计时器
				 
uint16_t freq = 0x1000, freq_val = 1000; // PWM输出频率和占空比
uint8_t duty = 0x50, duty_val = 50;

uint8_t new_dat = 0;

RTC_TimeTypeDef sTime; // 时间结构体
RTC_DateTypeDef sDate; // 日期结构体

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
		if (++page > 7){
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
			
		case 4:
			if (events[1] == KEY_SHORT || events[1] == KEY_REPEAT){ // 向上
				if (HIGHLIGHTcharbuf > 0x01){
					HIGHLIGHTcharbuf = HIGHLIGHTcharbuf >> 1;
				}
				else{
					HIGHLIGHTcharbuf = 0x20;
				}
				break;
			}
			if (events[2] == KEY_SHORT || events[2] == KEY_REPEAT){ // 向右
				if (HIGHLIGHTcharbuf < 0x20){
					HIGHLIGHTcharbuf = HIGHLIGHTcharbuf << 1;
				}
				else{
					HIGHLIGHTcharbuf = 0x01;
				}
				break;
			}
			if (events[3] == KEY_SHORT){
				for (int i = 0; i < 4; i++){
					if (buf_READ(HIGHLIGHTcharbuf, i)){
						if (((freq >> (12 - 4*i)) & 0x000F) == 9){
							freq -= (9 << (12 - 4*i));
						}
						else{
							freq += (1 << (12 - 4*i));
						}
						if (freq == 0){
							freq = 1;
						}
					}
				}
				for (int i = 0; i < 2; i++){
					if (buf_READ(HIGHLIGHTcharbuf, i+4)){
						if (((duty >> (4 - 4*i)) & 0x000F) == 9){
							duty -= (9 << (4 - 4*i));
						}
						else{
							duty += (1 << (4 - 4*i));
						}
					}
				}
				PWM_OUTPUT_CONTROL();
				break;
			}
			
		case 5:
			if (events[3] == KEY_SHORT){
				printf("1234\r\n");
			}
			
		case 6:
			if (events[1] == KEY_SHORT || events[1] == KEY_REPEAT){
				if(new_dat < 255){
					new_dat++;					
				}
				else {
					new_dat = 0;
				}
			}
			else if (events[2] == KEY_SHORT || events[2] == KEY_REPEAT){
				if(new_dat > 0){
					new_dat--;
				}
				else{
					new_dat = 255;
				}
			}
			else if (events[3] == KEY_SHORT){
				EEPROM_WRITE(0, new_dat);
			}
			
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
	char text[21];
	if (current_tick - lcd_tick < 100){  // 保证最大刷新率不超过10Hz
		return;
	}
	__disable_irq();
	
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
				HIGHLIGHTcharbuf = 0x01;
				current_hltc = 0x02;
				LCD_Clear(Black);
				sprintf(text, "        PWM         ");
				LCD_DisplayStringLine(Line0, (uint8_t *)text);
			
				sprintf(text, "       page 4       ");
				LCD_DisplayStringLine(Line9, (uint8_t *)text);
			break;
			
			case 5:
				LCD_Clear(Black);
				sprintf(text, "        UART        ");
				LCD_DisplayStringLine(Line0, (uint8_t *)text);
				sprintf(text, "       page 5       ");
				LCD_DisplayStringLine(Line9, (uint8_t *)text);
			break;
			
			case 6:
				LCD_Clear(Black);
				sprintf(text, "       EEPROM       ");
				LCD_DisplayStringLine(Line0, (uint8_t *)text);
				sprintf(text, "       page 6       ");
				LCD_DisplayStringLine(Line9, (uint8_t *)text);
				
				new_dat = EEPROM_READ(0);
			break;
			
			case 7:
				LCD_Clear(Black);
				sprintf(text, "         RTC        ");
				LCD_DisplayStringLine(Line0, (uint8_t *)text);
				sprintf(text, "       page 7       ");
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
				LCD_HIGHLIGHT(Line1*(i+1), (uint8_t *)text, buf_READ(HIGHLIGHTbuf, i));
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
	
	// 第四页内容PWM
	if (page == 4){
		if(current_hltc != HIGHLIGHTcharbuf || current_freq != freq || current_duty != duty){
			current_hltc = HIGHLIGHTcharbuf;
			current_freq = freq;
			current_duty = duty;
			
			sprintf(text, "FREQ2:     Hz");
			LCD_DisplayStringLine(Line5, (uint8_t *)text);
			sprintf(text, "%04d", freq_val);
			LCD_HIGHLIGHT_CHAR(Line5, 6, (uint8_t *)text, HIGHLIGHTcharbuf & 0x0F);
			sprintf(text, "DUTY2:   %%");
			LCD_DisplayStringLine(Line6, (uint8_t *)text);
			sprintf(text, "%02d", duty_val);
			LCD_HIGHLIGHT_CHAR(Line6, 6, (uint8_t *)text, HIGHLIGHTcharbuf >> 4);
		}
		sprintf(text, "FREQ1: %4.0fHz       ", GET_FREQ(&pwm_R39));
		LCD_DisplayStringLine(Line2, (uint8_t *)text);
		sprintf(text, "DUTY1: %4.0f%%        ", GET_DUTY(&pwm_R39));
		LCD_DisplayStringLine(Line3, (uint8_t *)text);
	}
	
	// 第5页UART
	if (page == 5){
		
	}
	
	// 第6页EEPROM
	if (page == 6){
		sprintf(text, "EEPROM0: %4d       ", EEPROM_READ(0));
		LCD_DisplayStringLine(Line2, (uint8_t *)text);
		sprintf(text, "NEWDATA: %4d       ", new_dat);
		LCD_DisplayStringLine(Line3, (uint8_t *)text);
	}
	
	// 第7页RTC
	if (page == 7){
		// 1. 获取时间
    HAL_RTC_GetTime(&hrtc, &sTime, RTC_FORMAT_BIN);
    // 2. 获取日期 (即使你不用日期，也必须读，否则寄存器不刷新)
    HAL_RTC_GetDate(&hrtc, &sDate, RTC_FORMAT_BIN);
		
		sprintf(text, "      %02d-%02d-%02d      ", sDate.Year, sDate.Month, sDate.Date);
		LCD_DisplayStringLine(Line2, (uint8_t *)text);
		sprintf(text, "      %02d:%02d:%02d      ", sTime.Hours, sTime.Minutes, sTime.Seconds);
		LCD_DisplayStringLine(Line3, (uint8_t *)text);
	}
	
	__enable_irq();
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

// 短字符高亮，buf为二进制格式
void LCD_HIGHLIGHT_CHAR(uint8_t Line, uint16_t y, uint8_t *ptr, uint8_t buf){
	uint8_t i = 0;
	
	while(*ptr != '\0'){
		if ((buf & (1 << i)) != 0){
			LCD_SetBackColor(White);
			LCD_SetTextColor(Black);
			LCD_DisplayChar(Line, (320 - (y + 1) * 16), ptr[0]);
			
			LCD_SetBackColor(Black);
			LCD_SetTextColor(White);
		}
		else{
			LCD_DisplayChar(Line, (320 - (y + 1) * 16), ptr[0]);
		}
		ptr++;
		y++;
		i++;
	}
}

// ADC
double ADC_GETVOL(ADC_HandleTypeDef *hadc){
	HAL_ADC_Start(hadc);
	uint32_t adc_val = HAL_ADC_GetValue(hadc);
	return adc_val*3.3/4096.0;
}

// PWM
void PWM_OUTPUT_CONTROL(){
	freq_val = 0;
	duty_val = 0;
	
	for(int i = 0; i < 4; i++){
		freq_val *= 10;
		freq_val += (freq >> (12 - 4*i)) & 0x000F;
	}
	for(int i = 0; i < 2; i++){
		duty_val *= 10;
		duty_val += (duty >> (4 - 4*i)) & 0x000F;
	}
	
	// 1. 计算 ARR (频率 f = 1MHz / (ARR + 1))
	uint32_t arr_val = (1000000 / freq_val) - 1; 
	
	// 2. 计算 CCR (CCR = (ARR + 1) * 占空比 / 100)
	uint32_t ccr_val = (arr_val + 1) * duty_val / 100;

	// 3. 写入寄存器
	__HAL_TIM_SET_AUTORELOAD(&htim2, arr_val);   // 设置频率
	__HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_2, ccr_val); // 设置占空比
}

// EEPROM
void EEPROM_WRITE(uint8_t addr, uint8_t dat){
	I2CStart();
	I2CSendByte(0xA0);
	I2CWaitAck();
	I2CSendByte(addr);
	I2CWaitAck();
	I2CSendByte(dat);
	I2CWaitAck();
	I2CStop();
}

uint8_t EEPROM_READ(uint8_t addr){
	uint8_t dat;
	
	// --- 第一部分：伪写（设置地址指针） ---
	I2CStart();
	I2CSendByte(0xa0);      // 发送设备写地址 (0xa0)
	I2CWaitAck();
	I2CSendByte(addr);      // 发送你想读取的存储单元地址
	I2CWaitAck();
	I2CStop();

	// --- 第二部分：正式读取 ---
	I2CStart();             // 再次发送起始信号 (Restart)
	I2CSendByte(0xa1);      // 发送设备读地址 (0xa1)，末尾是1代表读
	I2CWaitAck();
	
	dat = I2CReceiveByte(); // 从总线上读取一个字节
	I2CSendNotAck();          // 发送非应答 (NACK)，告诉芯片：我读够了，别发了
	I2CStop();

	return dat;
}

void HAL_RTC_AlarmAEventCallback(RTC_HandleTypeDef *hrtc){
	LED_Change(2);
}

