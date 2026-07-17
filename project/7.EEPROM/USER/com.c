#include "com.h"

extern UART_HandleTypeDef huart1;
extern uint8_t rx_flag;
extern uint8_t rx_index;
extern uint8_t rx_flag; 
extern uint8_t rx_timer; 
extern char rx_buffer[20];

uint8_t rx_data;

int fputc(int ch, FILE *f) {
    // 使用阻塞方式发送一个字节
    HAL_UART_Transmit(&huart1, (uint8_t *)&ch, 1, 50);
    return ch;
}

void COM_CHECK_STRING(){
	if (rx_flag == 1){
		rx_buffer[rx_index] = '\0';
//    printf("%s\r\n", rx_buffer);
		// 2. 进行判断（例如判断是否包含 "LED"）
		if(strcmp(rx_buffer, "LED_ON") == 0)
		{
			LED_Control(2,1);
		}
		
		// 3. 【重要】处理完后清空标志位和计数器，准备下一次接收
		rx_flag = 0;
		rx_index = 0;
	}
}



