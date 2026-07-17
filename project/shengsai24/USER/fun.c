#include "fun.h"

// define
#define KEY_CHECK 0
#define KEY_SHORT 1
#define KEY_LONG  2

#define DELAY_DEB  2
#define DELAY_LONG 100

// uint
uint8_t ledbuf = 0xFF;
uint8_t page = 1, current_page = 0;
uint32_t lcd_tick = 0;
uint8_t lcd_hlt = 0x1;

uint16_t A_F, B_F;
int A_f, B_f, A_t, B_t;
uint16_t PD = 1000, PH = 5000;
int PX = 0;
uint8_t ft_flag = 0;

// struct
typedef struct{
	GPIO_TypeDef *GPIO;
	uint16_t pin;
	uint16_t cnt;
	uint8_t long_flag;
} key_def;

typedef struct{
	uint16_t list[31];
	uint16_t Q_f;
	uint16_t Q_max;
	uint16_t Q_min;
	uint8_t head;
	uint8_t tail;
	uint8_t PH_flag; 
	uint8_t PD_flag;
	uint8_t ND;
	uint8_t NH;
	uint8_t Read_flag;
	
} Queue;

Queue A = {{0}, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
Queue B = {{0}, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};

key_def keys[4]={
	{GPIOB, GPIO_PIN_0, 0, 0},
	{GPIOB, GPIO_PIN_1, 0, 0},
	{GPIOB, GPIO_PIN_2, 0, 0},
	{GPIOA, GPIO_PIN_0, 0, 0}
};


// led
void LED_CONTROL(uint8_t led, uint8_t state){
	if(state){
		ledbuf &= ~(1 << (led - 1));
	}
	else{
		ledbuf |= (1 << (led - 1));
	}
	GPIOC->ODR = (GPIOC->ODR & 0x00FF)|(ledbuf << 8);
	HAL_GPIO_WritePin(GPIOD, GPIO_PIN_2, GPIO_PIN_SET);
	HAL_GPIO_WritePin(GPIOD, GPIO_PIN_2, GPIO_PIN_RESET);
}

void LED_REFRESH(){
	if(page == 1){
		LED_CONTROL(1, 1);
	}
	else{
		LED_CONTROL(1, 0);
	}
	if(A_f > PH){
		LED_CONTROL(2, 1);
	}
	else{
		LED_CONTROL(2, 0);
	}
	if(B_f > PH){
		LED_CONTROL(3, 1);
	}
	else{
		LED_CONTROL(3, 0);
	}
	if(A.ND >= 3 || B.ND >= 3){
		LED_CONTROL(8, 1);
	}
	else{
		LED_CONTROL(8, 0);
	}
}

// key
uint8_t KEY_SCAN(key_def *key){
	uint8_t key_val = HAL_GPIO_ReadPin(key->GPIO, key->pin);
	if (key_val == 0){
		
		key->cnt++;
		if(key->cnt > DELAY_LONG && key->long_flag == 0){
			key->long_flag = 1;
			return KEY_LONG;
		}
		return KEY_CHECK;
	}
	else{

		if (key->cnt < DELAY_DEB){
			return KEY_CHECK;
		}
		else if (key->cnt <= DELAY_LONG){
			key->cnt = 0;
			key->long_flag = 0;
			return KEY_SHORT;
		}
		else{
			key->cnt = 0;
			key->long_flag = 0;
			return KEY_CHECK;
		}
	}
	return KEY_CHECK;
}

void KEY_LOOP(){
	uint8_t events[4];
	for(int i = 0; i < 4; i++){
		events[i] = KEY_SCAN(&keys[i]);
	}
	if (events[3] == KEY_SHORT){
		page++;
		if (page > 3){
			page = 1;
		}
		
	}
	switch(page){
		case 1:
			if (events[2] == KEY_SHORT){
				ft_flag = 1 - ft_flag;
			}
		break;
		case 2:
			if (events[2] == KEY_SHORT){
				lcd_hlt = (lcd_hlt << 1);
				if(lcd_hlt > 0x04){
					lcd_hlt = 0x01;
				}
				
			}
			if (events[0] == KEY_SHORT){
				if ((lcd_hlt >> 0)&0x01){
					PD += 100;
					if(PD > 1000){
						PD = 100;
					}
				}
				else if((lcd_hlt >> 1)&0x01){
					PH += 100;
					if(PH > 10000){
						PH = 1000;
					}
				}
				else if((lcd_hlt >> 2)&0x01){
					PX += 100;
					if(PX > 1000){
						PX = -1000;
					}
				}
			}
			if (events[1] == KEY_SHORT){
				if ((lcd_hlt >> 0)&0x01){
					if (PD <= 100){
						PD = 1100;
					}
					PD -= 100;
				}
				else if((lcd_hlt >> 1)&0x01){
					if (PH <= 1000){
						PH = 10100;
					}
					PH -= 100;
				}
				else if((lcd_hlt >> 2)&0x01){
					if (PX <= -1000){
						PX = 1100;
					}
					PX -= 100;
				}
			}
		break;
		case 3:
			if(events[2] == KEY_LONG){
				A.ND = 0;
				B.ND = 0;
				A.NH = 0;
				B.NH = 0;
			}
		break;
	}
}

// lcd
void LCD_REFRESH(){
	uint32_t current_tick =HAL_GetTick();
	if(current_tick - lcd_tick < 100){
		return;
	}
	lcd_tick = current_tick;
	char text[21];
	if (page != current_page){
		current_page = page;
		switch (page){
			case 1:
				LCD_Clear(Black);
				sprintf(text, "        DATA        ");
				LCD_DisplayStringLine(Line1, (uint8_t *)text);
			break;
			case 2:
				LCD_Clear(Black);
				sprintf(text, "        PARA        ");
				LCD_DisplayStringLine(Line1, (uint8_t *)text);
			break;
			case 3:
				LCD_Clear(Black);
				sprintf(text, "        RECD        ");
				LCD_DisplayStringLine(Line1, (uint8_t *)text);
			break;
		}
	}
	
	switch(page){
		case 1:
			if(ft_flag == 0){
				if (A_f > 1000){
					sprintf(text, "     A=%.2fKHz      ", (double)A_f/1000.0);
					LCD_DisplayStringLine(Line3, (uint8_t *)text);
				}
				else if (A_f < 0){
					sprintf(text, "     A=NULL         ");
					LCD_DisplayStringLine(Line3, (uint8_t *)text);
				}
				else{
					sprintf(text, "     A=%dHz          ", A_f);
					LCD_DisplayStringLine(Line3, (uint8_t *)text);
				}
				if (B_f > 1000){
					sprintf(text, "     B=%.2fKHz      ", (double)B_f/1000.0);
					LCD_DisplayStringLine(Line4, (uint8_t *)text);
				}
				else if (B_f < 0){
					sprintf(text, "     B=NULL         ");
					LCD_DisplayStringLine(Line4, (uint8_t *)text);
				}
				else{
					sprintf(text, "     B=%dHz          ", B_f);
					LCD_DisplayStringLine(Line4, (uint8_t *)text);
				}				
			}
			else{
				if (A_t > 1000){
					sprintf(text, "     A=%.2fmS       ", (double)A_t/1000.0);
					LCD_DisplayStringLine(Line3, (uint8_t *)text);
				}
				else if (A_f < 0){
					sprintf(text, "     A=NULL         ");
					LCD_DisplayStringLine(Line3, (uint8_t *)text);
				}
				else{
					sprintf(text, "     A=%duS          ", A_t);
					LCD_DisplayStringLine(Line3, (uint8_t *)text);
				}
				if (B_t > 1000){
					sprintf(text, "     B=%.2fmS       ", (double)B_t/1000.0);
					LCD_DisplayStringLine(Line4, (uint8_t *)text);
				}
				else if (B_f < 0){
					sprintf(text, "     B=NULL         ");
					LCD_DisplayStringLine(Line4, (uint8_t *)text);
				}
				else{
					sprintf(text, "     B=%duS          ", B_t);
					LCD_DisplayStringLine(Line4, (uint8_t *)text);
				}
			}
			
		break;
		case 2:
			sprintf(text, "     PD=%dHz         ", PD);
			LCD_Displayhlt(Line3, (uint8_t *)text, (lcd_hlt >> 0) & 0x01);
			sprintf(text, "     PH=%dHz         ", PH);
			LCD_Displayhlt(Line4, (uint8_t *)text, (lcd_hlt >> 1) & 0x01);
			sprintf(text, "     PX=%dHz         ", PX);
			LCD_Displayhlt(Line5, (uint8_t *)text, (lcd_hlt >> 2) & 0x01);
		
		break;
		case 3:
			sprintf(text, "     NDA=%d          ", A.ND);
			LCD_DisplayStringLine(Line3, (uint8_t *)text);
			sprintf(text, "     NDB=%d          ", B.ND);
			LCD_DisplayStringLine(Line4, (uint8_t *)text);
			sprintf(text, "     NHA=%d          ", A.NH);
			LCD_DisplayStringLine(Line5, (uint8_t *)text);
			sprintf(text, "     NHB=%d          ", B.NH);
			LCD_DisplayStringLine(Line6, (uint8_t *)text);
		
		break;
	}
}

void LCD_Displayhlt(uint8_t Line, uint8_t *ptr, uint8_t hlt_flag){
	if(hlt_flag){
		LCD_SetBackColor(Yellow);
		LCD_SetTextColor(Black);
	}
	LCD_DisplayStringLine(Line, ptr);
	LCD_SetBackColor(Black);
	LCD_SetTextColor(White);
}

// PWM
void HAL_TIM_IC_CaptureCallback(TIM_HandleTypeDef *htim){
	if (htim->Instance == TIM2){
		if (htim->Channel == HAL_TIM_ACTIVE_CHANNEL_1){
			uint32_t pwm_val = HAL_TIM_ReadCapturedValue(htim, TIM_CHANNEL_1);
			A_F = 1000000.0f/(pwm_val + 1);
			TIM2->CNT = 0;
			A_f = A_F +PX;
			A_t = 1000000/A_f;
			A.Read_flag = 1;
		}
	}
	if (htim->Instance == TIM3){
		if (htim->Channel == HAL_TIM_ACTIVE_CHANNEL_1){
			uint32_t pwm_val = HAL_TIM_ReadCapturedValue(htim, TIM_CHANNEL_1);
			B_F = 1000000.0f/(pwm_val + 1);
			TIM3->CNT = 0;
			B_f = B_F +PX;
			B_t = 1000000/B_f;
			B.Read_flag = 1;
		}
	}
}

void ERR_CHECK(Queue *Q){
	if(Q->Q_f > PH && Q->PH_flag == 0){
		Q->PH_flag = 1;
		Q->NH ++;
	}
	else if(Q->Q_f < PH && Q->PH_flag == 1){
		Q->PH_flag = 0;
	}
	
	Q->list[Q->tail] = Q->Q_f;
	Q->tail++;
	Q->tail %= 31;
	if(Q->tail == Q->head){
		Q->head ++;
		Q->head %= 31;
	}
	
	Q->Q_max = Q->list[Q->head];
	Q->Q_min = Q->list[Q->head];
	uint8_t index;
	for(int i = 1; i < 30; i++){
		index = (Q->head + i) % 31;
		if(index == Q->tail){
			break;
		}
		if(Q->list[index] >= 0){
			if(Q->list[index] > Q->Q_max){
				Q->Q_max = Q->list[index];
			}
			if(Q->list[index] < Q->Q_min){
				Q->Q_min = Q->list[index];
			}
		}
	}
	if((Q->Q_max - Q->Q_min) > PD && Q->PD_flag == 0){
		Q->ND ++;
		Q->PD_flag = 1;
	}
	else if((Q->Q_max - Q->Q_min) < PD && Q->PD_flag == 1){
		Q->PD_flag = 0;
	}
	
}




void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim){
	if (htim->Instance == TIM6){
		KEY_LOOP();
		
	}
	if (htim->Instance == TIM7){
		A.Q_f = A_f;
		B.Q_f = B_f;
		if (A.Read_flag == 1){
			ERR_CHECK(&A);
		}
		if (B.Read_flag == 1){
			ERR_CHECK(&B);
		}
	}
}


