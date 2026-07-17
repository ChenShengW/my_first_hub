/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2023 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "adc.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "lcd.h"
#include "stdio.h"
#include "string.h"
#include "i2c.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
// 模式
typedef enum
{
  MODE_MANUAL = 0,
	MODE_AUTO
} FanMode_t;

// 界面
typedef enum {
    SCREEN_DATA = 0,
    SCREEN_SET
} ScreenType_t;
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define PWM_FREQUENCY      1000    /* 1kHz PWM频率 */
#define PWM_PRESCALER			 159		 /* 预分频 */
#define PWM_PERIOD         499     /* 自动重装载值 (80MHz/(159+1)/(499+1) = 1000Hz) */
#define TEMP_THRESHOLD_MIN 30      /* 温度阈值最小值 */
#define TEMP_THRESHOLD_MAX 60      /* 温度阈值最大值 */
#define SPEED_MIN          100     /* 最小转速 */
#define SPEED_MAX          1000    /* 最大转速 */
#define SPEED_STEP         100     /* 转速步进值 */
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
FanMode_t g_fanMode = MODE_MANUAL;         /* 工作模式 */
ScreenType_t g_screenType = SCREEN_DATA;   /* 界面类型 */
uint16_t g_fanSpeed = 200;                 /* 风扇转速 (初始200rpm) */
uint8_t g_tempThreshold = 30;              /* 温度阈值 (初始30℃) */
float g_currentTemp = 0.0;                 /* 当前温度 */

// 计时变量
uint32_t g_systemTick = 0;                 // 系统滴答计时
uint32_t g_lcdRefreshTime = 0;             // LCD刷新计时
uint32_t g_ledBlinkTime = 0;               // LED闪烁计时

uint16_t usTms;                      	/* 毫秒计时 */
uint8_t  ucSec, ucSec1;             	/* 秒计时 */
uint8_t  ucTled;                     	/* LED闪烁延时 */
uint8_t  ucLcd[21];                  	/* LCD值(\0结束) */
uint16_t usTlcd;                    	/* LCD刷新计时 */

uint8_t ledStatus = 0;

uint8_t g_uart_rx_data;
uint8_t g_uart_rx_flag = 0;

char g_displayBuffer[32];                  // 显示字符串缓冲区

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */
void System_Tick_Update(void);             /* 系统滴答更新 */
void ADC_Process(void);                    /* ADC数据处理 */
void Key_Process(void);                    /* 按键处理 */
void LED_Process(void);                    /* LED显示处理 */
void LCD_Process(void);                    /* LCD显示处理 */
void PWM_Process(void);                    /* PWM输出处理 */
void UART_Process(void);                   /* 串口通信处理 */
float ADC_to_Temperature(uint16_t adcValue); /* ADC值转温度 */
uint16_t Speed_to_Duty(uint16_t speed);    /* 转速转占空比 */
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{
  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_ADC2_Init();
  MX_TIM1_Init();
  MX_TIM2_Init();
	MX_USART1_UART_Init();
  /* USER CODE BEGIN 2 */
	// 手动开中断
	__HAL_UART_ENABLE_IT(&huart1,UART_IT_RXNE);
	HAL_Delay(500);
  LCD_Init();                      	/* LCD初始化 */
  LCD_Clear(Black);                	/* LCD清屏 */
  LCD_SetTextColor(White);        	/* 设置字符色 */
  LCD_SetBackColor(Black);        	/* 设置背景色 */
	
  /* 设置PWM频率为1kHz */
  TIM1_SetAutoReload(PWM_PERIOD);
  TIM1_SetCompare1(Speed_to_Duty(g_fanSpeed)); /* 初始占空比 */
	
	HAL_UART_Receive_IT(&huart1,&g_uart_rx_data,1);
	
  
  /* 开启串口接收中断 */
  HAL_UART_Receive_IT(&huart1,&g_uart_rx_data,1);
	
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    System_Tick_Update();
    
    /* 各功能模块处理 */
    ADC_Process();                        /* ADC数据采集处理 */
    Key_Process();                        /* 按键处理 */
    LED_Process();                        /* LED显示处理 */
    LCD_Process();                        /* LCD显示处理 */
    PWM_Process();                        /* PWM输出处理 */
    UART_Process();                       /* 串口通信处理 */
		ledStatus |= 0x08;
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
}

///**
//  * @brief System Clock Configuration
//  * @retval None
//  */
//void SystemClock_Config(void)
//{
//  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
//  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

//  /** Configure the main internal regulator output voltage
//  */
//  HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1);

//  /** Initializes the RCC Oscillators according to the specified parameters
//  * in the RCC_OscInitTypeDef structure.
//  */
//  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
//  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
//  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
//  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
//  RCC_OscInitStruct.PLL.PLLM = RCC_PLLM_DIV3;
//  RCC_OscInitStruct.PLL.PLLN = 20;
//  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
//  RCC_OscInitStruct.PLL.PLLQ = RCC_PLLQ_DIV2;
//  RCC_OscInitStruct.PLL.PLLR = RCC_PLLR_DIV2;
//  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
//  {
//    Error_Handler();
//  }

//  /** Initializes the CPU, AHB and APB buses clocks
//  */
//  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
//                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
//  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
//  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
//  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
//  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

//  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
//  {
//    Error_Handler();
//  }
//}

/* USER CODE BEGIN 4 */
/**
  * @brief 系统滴答更新函数
  * @retval None
  */
void System_Tick_Update(void)
{
  g_systemTick++;
  
  /* 每10ms执行一次的任务 */
  if (g_systemTick % 10 == 0) {
    // 可以添加需要10ms执行的任务
  }
  
  /* 每100ms执行一次的任务 */
  if (g_systemTick % 100 == 0) {
    g_lcdRefreshTime++;
  }
  
  /* 每100ms执行LED闪烁计时 */
  if (g_systemTick % 100 == 0) {
    g_ledBlinkTime++;
  }
}

/**
  * @brief ADC数据处理函数
  * @retval None
  */
void ADC_Process(void)
{
  static uint32_t lastAdcTime = 0;
  
  /* 每100ms读取一次ADC */
  if (g_systemTick - lastAdcTime >= 100) {
    lastAdcTime = g_systemTick;
    
    /* 读取电位器ADC值并转换为温度 */
    uint16_t adcValue = ADC2_Read();
    g_currentTemp = ADC_to_Temperature(adcValue);
  }
}

/**
  * @brief 按键处理函数
  * @retval None
  */
void Key_Process(void)
{
  static uint8_t lastKey = 0;
  static uint32_t keyPressTime = 0;
  uint8_t currentKey = KEY_Read();
  
  /* 按键消抖处理 */
  if (currentKey != 0 && currentKey == lastKey) {
    if (g_systemTick - keyPressTime > 20) { /* 20ms消抖 */
      switch (currentKey) {
        case 1: /* B1 - 模式切换 */
          if (g_screenType == SCREEN_DATA) {
            g_fanMode = (g_fanMode == MODE_MANUAL) ? MODE_AUTO : MODE_MANUAL;
          }
          break;
          
        case 2: /* B2 - 加按键 */
          if (g_screenType == SCREEN_DATA && g_fanMode == MODE_MANUAL) {
            /* 手动模式下增加转速 */
            if (g_fanSpeed + SPEED_STEP <= SPEED_MAX) {
              g_fanSpeed += SPEED_STEP;
            }
          } else if (g_screenType == SCREEN_SET) {
            /* 设置模式下增加温度阈值 */
            if (g_tempThreshold + 5 <= TEMP_THRESHOLD_MAX) {
              g_tempThreshold += 5;
            }
          }
          break;
          
        case 3: /* B3 - 减按键 */
          if (g_screenType == SCREEN_DATA && g_fanMode == MODE_MANUAL) {
            /* 手动模式下减少转速 */
            if (g_fanSpeed - SPEED_STEP >= SPEED_MIN) {
              g_fanSpeed -= SPEED_STEP;
            }
          } else if (g_screenType == SCREEN_SET) {
            /* 设置模式下减少温度阈值 */
            if (g_tempThreshold - 5 >= TEMP_THRESHOLD_MIN) {
              g_tempThreshold -= 5;
            }
          }
          break;
          
        case 4: /* B4 - 界面切换 */
          g_screenType = (g_screenType == SCREEN_DATA) ? SCREEN_SET : SCREEN_DATA;
          LCD_Clear(Black); /* 切换界面时清屏 */
          break;
      }
      keyPressTime = g_systemTick;
    }
  }
  
  lastKey = currentKey;
}

/**
  * @brief LED显示处理函数
  * @retval None
  */
void LED_Process(void)
{
  
  
  /* LD1: 工作界面点亮 */
  if (g_screenType == SCREEN_DATA) {
    ledStatus |= 0x01;
  }
  
  /* LD2: 设置界面点亮 */
  if (g_screenType == SCREEN_SET) {
    ledStatus |= 0x02;
  }
  
  /* LD3: 自动模式点亮 */
  if (g_fanMode == MODE_AUTO) {
    ledStatus |= 0x04;
  }
  
  /* LD8: 转速>800rpm时闪烁 */
  if (g_fanSpeed > 800) {
    if (g_ledBlinkTime % 2 == 0) { /* 0.1s间隔闪烁 */
      ledStatus |= 0x80;
    }
  }
  
  LED_Disp(ledStatus);
}

/**
  * @brief LCD显示处理函数
  * @retval None
  */
void LCD_Process(void)
{
  /* 每100ms刷新一次LCD */
  if (g_lcdRefreshTime == 0) {
    return;
  }
  g_lcdRefreshTime = 0;
  
  if (g_screenType == SCREEN_DATA) {
    /* 工作界面显示 */
    LCD_DisplayStringLine(Line1, (uint8_t *)"        PARM   ");
    
    /* 显示工作模式 */
    sprintf(g_displayBuffer, "      MODE:%s   ", 
            g_fanMode == MODE_AUTO ? "AUTO" : "MANU");
    LCD_DisplayStringLine(Line3, (uint8_t *)g_displayBuffer);
    
    /* 显示温度 */
    sprintf(g_displayBuffer, "      TEMP:%.1f  ", (g_currentTemp >= 80) ? 80 : g_currentTemp);
    LCD_DisplayStringLine(Line4, (uint8_t *)g_displayBuffer);
    
    /* 显示转速 */
    sprintf(g_displayBuffer, "      SPEED:%d   ", g_fanSpeed);
    LCD_DisplayStringLine(Line5, (uint8_t *)g_displayBuffer);
    
  } else {
    /* 设置界面显示 */
    LCD_DisplayStringLine(Line1, (uint8_t *)"        SET   ");
    
    /* 显示温度阈值 */
    sprintf(g_displayBuffer, "      TH:%d    ", g_tempThreshold);
    LCD_DisplayStringLine(Line3, (uint8_t *)g_displayBuffer);
  }
}

/**
  * @brief PWM输出处理函数
  * @retval None
  */
void PWM_Process(void)
{
  static uint32_t lastPwmTime = 0;
  
  /* 每100ms更新一次PWM */
  if (g_systemTick - lastPwmTime >= 100) {
    lastPwmTime = g_systemTick;
    
    if (g_fanMode == MODE_AUTO) {
      /* 自动模式：根据温度计算转速 */
      if (g_currentTemp > g_tempThreshold) {
        g_fanSpeed = (g_currentTemp - g_tempThreshold) * 20;
        if (g_fanSpeed < SPEED_MIN) {
          g_fanSpeed = SPEED_MIN;
        } else if (g_fanSpeed > SPEED_MAX) {
          g_fanSpeed = SPEED_MAX;
        }
      } else {
        g_fanSpeed = 100; /* 温度低于阈值，风扇停止 */
      }
    }
    
    /* 更新PWM占空比 */
    uint16_t duty = Speed_to_Duty(g_fanSpeed);
    TIM1_SetCompare1(duty);
  }
}

/**
  * @brief 串口通信处理函数
  * @retval None
  */
void UART_Process(void)
{
  if (g_uart_rx_flag) {
    g_uart_rx_flag = 0;
    ledStatus |= 0x08;
    switch (g_uart_rx_data) {
      case 'M': /* 查询当前模式 */
        if (g_fanMode == MODE_AUTO) {
          UART_Transmit((uint8_t *)"Mode:AUTO\r\n", 11);
        } else {
          UART_Transmit((uint8_t *)"Mode:MANU\r\n", 11);
        }
        break;
        
      case 'T': /* 查询当前温度 */
        sprintf(g_displayBuffer, "Temp:%.1f\r\n", g_currentTemp);
        UART_Transmit((uint8_t *)g_displayBuffer, strlen(g_displayBuffer));
        break;
        
      case 'S': /* 查询当前转速 */
        sprintf(g_displayBuffer, "Speed:%drpm\r\n", g_fanSpeed);
        UART_Transmit((uint8_t *)g_displayBuffer, strlen(g_displayBuffer));
        break;
        
      default: /* 非法字符 */
        UART_Transmit((uint8_t *)"ERROR\r\n", 7);
        break;
    }
    
    // 重新启动接收中断
    HAL_UART_Receive_IT(&huart1, &g_uart_rx_data, 1);
  }
}

/**
  * @brief ADC值转换为温度值
  * @param adcValue: ADC采样值
  * @retval 温度值(℃)
  */
float ADC_to_Temperature(uint16_t adcValue)
{
  /* 根据题目要求，需要根据电位器电压与温度的关系曲线进行转换 */
  /* 这里使用线性近似，实际应根据具体曲线进行调整 */
  float voltage = (adcValue * 3.3f) / 4095.0f;
  float temperature = voltage * 30.0f; /* 假设0-3.3V对应0-99℃ */
  
  if (temperature < 0) temperature = 0;
  if (temperature > 99) temperature = 99;
  
  return temperature;
}

/**
  * @brief 转速转换为PWM占空比
  * @param speed: 风扇转速(rpm)
  * @retval PWM比较值
  */
uint16_t Speed_to_Duty(uint16_t speed)
{
  /* 占空比 = 转速 / 10 */
  uint16_t duty = speed / 10;
  if (duty > 100) duty = 100;
  return (duty * PWM_PERIOD) / 100;
}

/**
  * @brief 串口接收中断回调函数
  * @param huart: 串口句柄
  * @retval None
  */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
  if (huart->Instance == USART1) {
    if (huart->Instance == USART1) {
    g_uart_rx_flag = 1;
    
    // 重新启动接收
    HAL_UART_Receive_IT(&huart1, &g_uart_rx_data, 1);
  }
  }
}

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}

#ifdef  USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
