/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2025 STMicroelectronics.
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
#include "cmsis_gcc.h"
#include "dma.h"
#include "queue/queue.h"
#include "stm32f4xx_hal.h"
#include "stm32f4xx_hal_uart.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "uart/bsp_uart.h"
#include "flash/bsp_flash.h"
#include <stdio.h>
#include <sys/cdefs.h>
#include <string.h>
#include <stdlib.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
#define MAGIC 0xA5

uint8_t update_flag __attribute__((section(".noinit")));


void jumpToApp(void)
{
    typedef void (*pFunction)(void);
    uint32_t JumpAddress = *(__IO uint32_t*) (0x8004000 + 4);
    pFunction JumpToApplication = (pFunction) JumpAddress;
    __set_MSP(*(__IO uint32_t*) 0x8004000);
    JumpToApplication();
}

void waitQueueNotEmpty(void)
{
  while(Queue_isEmpty(&uart1_pkg_queue))
  {
    // 空指令
    __NOP();
  }
}


// 更新APP固件
// 主要流程：
// 1、接收更新包大小
// 2、擦除APP扇区
// 3、开启DMA接收
// 4、从队列中取包写入FLASH
// 5、包校验
// 6、程序完整校验（可选）

void updateAPP(void)
{
  uint8_t buffer[16] = {0};
  uint32_t pck_size = 0;
  // 这里会接收到包大小，将字符串转为整数
  bsp_UARTSendData(&huart1, (uint8_t *)"GET_PCKLEN\r\n", sizeof("GET_PCKLEN\r\n"));
  bsp_UARTReceiveData(&huart1, buffer, 128);
  for(int i = 0; i < 16;i ++)
  {
    pck_size = pck_size << 2;
    pck_size |= buffer[i];
  }

  // 开启更新包接收
  bsp_UARTReceiveData_DMA(&huart1, pck_size);
  // 擦除flash
  // bsp_FlashErase();
  //循环等待更新包并写入flash
  while(get_pck_complete_flag != 1)
  {
    waitQueueNotEmpty();
    if(Queue_Pop(&uart1_pkg_queue, buffer) != 0)
    {
      // 更新失败
      return;
    }
    // TODO: 记得加偏移
    // 一个buffer刚好是一个32位数据
    uint32_t data_32 = 0;
    for(int i = 0;i < 16;i++)
    {
      data_32 |= buffer[i];
      data_32 = data_32 << 2;
    }
    // bsp_FLASHWrite(APP_START_ADDRESS, buffer, 16);
  }
}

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

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_DMA_Init();
  MX_USART1_UART_Init();
  /* USER CODE BEGIN 2 */

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  bsp_UARTInit();
  HAL_UART_Transmit(&huart1, (uint8_t *)"check update\r\n", sizeof("check update\r\n"), HAL_MAX_DELAY);
  while(1)
  {
    updateAPP();
  }
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
    if(update_flag == MAGIC)
    {
      HAL_UART_Transmit(&huart1, (uint8_t *)"entering bootloader", sizeof("entering bootloader"), HAL_MAX_DELAY);
      // update_flag = 0;
      HAL_Delay(50);
      HAL_UART_Transmit(&huart1, (uint8_t *)"in bootloader", sizeof("in bootloader"), HAL_MAX_DELAY);
      HAL_Delay(50);
      HAL_GPIO_TogglePin(LED_GPIO_Port, LED_Pin);
    }
    else 
    {
      HAL_Delay(1000);
      jumpToApp();
    }
    
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = 8;
  RCC_OscInitStruct.PLL.PLLN = 168;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 4;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV4;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV2;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_5) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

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
