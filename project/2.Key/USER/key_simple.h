#ifndef __KEY_H
#define __KEY_H

#include "hfile.h"

typedef struct {
	// 硬件参数 (初始化时填好)
	GPIO_TypeDef* port;
	uint16_t      pin;
    
	// 运行时状态 (相当于原来的 static 变量)
	uint8_t  state;      // 当前状态机状态
	uint32_t tick_start; // 记录时刻
	uint8_t  key_id;     // 按键ID，用于返回区分是哪个键 (1,2,3,4)
} Key_t;

// 定义状态机状态
typedef enum {
	KEY_CHECK = 0,      // 0: 等待按下
	KEY_DEBOUNCE,       // 1: 按下消抖
	KEY_PRESSING,       // 2: 确认按下（检测长按）
	KEY_WAIT_RELEASE,   // 3: 等待长按松开
	KEY_CHECK_DOUBLE,   // 4: 等待双击（空闲间隙）
	KEY_DEB_DOUBLE,     // 5：双击按下消抖
	KEY_WAIT_REL_2ND,   // 6: 等待第二次松开
} KEY_STATE;

// 定义按键触发事件
#define KEY_SHORT    7
#define KEY_LONG     8
#define KEY_DOUBLE   9

// 定义时间参数（单位：ms）
#define DEB_DELAY  30   // 消抖时间
#define DB_GAP     150  // 双击间隔上限（松开后多长时间内按第二次算双击）
#define LONG_GAP   800  // 长按阈值

uint8_t KEY_SCAN(Key_t *key);
void KEY_LOOP(void);

#endif
