/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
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
#include "dma.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "usart.h"
#include <stdio.h>
#include <string.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define IC_CAPTURE_DIV 8U
#define PWM_AVG_SAMPLES 64U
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

static volatile uint8_t tx_busy = 0;
static uint8_t tx_buffer_index = 0;
static uint8_t tx_packet[2][12];

static void VOFA_JustFloat_DMA(UART_HandleTypeDef *huart,
                               float duty_percent,
                               float period_us)
{
    float data[2] = {duty_percent, period_us};
    const uint8_t tail[4] = {0x00, 0x00, 0x80, 0x7f};
    uint8_t *packet = tx_packet[tx_buffer_index];
    HAL_StatusTypeDef status;

    if (tx_busy)
    {
        return;
    }

    memcpy(packet, data, sizeof(data));
    memcpy(packet + sizeof(data), tail, sizeof(tail));

    tx_busy = 1;
    status = HAL_UART_Transmit_DMA(huart, packet, sizeof(packet));
    if (status == HAL_OK)
    {
        tx_buffer_index ^= 1U;
    }
    else
    {
        tx_busy = 0;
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
  MX_TIM2_Init();
  MX_TIM6_Init();
  MX_TIM3_Init();
  MX_USART1_UART_Init();
  /* USER CODE BEGIN 2 */

  HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_4);

  HAL_TIM_IC_Start_IT(&htim3, TIM_CHANNEL_1);
  HAL_TIM_IC_Start_IT(&htim3, TIM_CHANNEL_2);
  

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */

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

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;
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
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{

  static int PC8_state = 0;
  static int PC8_last_state = 0;
    if (GPIO_Pin == GPIO_PIN_8) {
            PC8_state = HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_8);
    }
    if (PC8_state != PC8_last_state && PC8_state == GPIO_PIN_SET) {
        HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_12);
        PC8_last_state = PC8_state; //update last state
    }
}

void HAL_TIM_IC_CaptureCallback(TIM_HandleTypeDef *htim)
{
  static uint16_t last_rising_capture = 0;
  static uint8_t have_rising_capture = 0;
  static uint32_t period_group_count = 0;
  static uint32_t high_sample_count = 0;
  static uint64_t period_sum_ticks = 0;
  static uint64_t high_sum_ticks = 0;

    if (htim->Instance == TIM3)
    {
        uint16_t now = 0;
        if (htim->Channel == HAL_TIM_ACTIVE_CHANNEL_1)      // 上升沿
        {
            now = HAL_TIM_ReadCapturedValue(htim, TIM_CHANNEL_1);

          if (have_rising_capture)
          {
            period_sum_ticks += (uint16_t)(now - last_rising_capture);
            period_group_count++;
          }
          last_rising_capture = now;
          have_rising_capture = 1;
    
        }
        else if (htim->Channel == HAL_TIM_ACTIVE_CHANNEL_2) // 下降沿
        {
            now = HAL_TIM_ReadCapturedValue(htim, TIM_CHANNEL_2);

          if (have_rising_capture && period_group_count > high_sample_count)
          {
            high_sum_ticks += (uint16_t)(now - last_rising_capture);
            high_sample_count++;
          }

          if (period_group_count >= PWM_AVG_SAMPLES &&
            high_sample_count >= PWM_AVG_SAMPLES)
          {
            const float average_period_ticks =
              (float)period_sum_ticks / (PWM_AVG_SAMPLES * IC_CAPTURE_DIV);
            const float average_high_ticks =
              (float)high_sum_ticks / PWM_AVG_SAMPLES;

            if (average_period_ticks > 0.0f)
            {
              const float average_duty_percent =
                average_high_ticks * 100.0f / average_period_ticks;
              const float average_period_us = average_period_ticks / 72.0f;
              VOFA_JustFloat_DMA(&huart1, average_duty_percent, average_period_us);
            }

            period_group_count = 0;
            high_sample_count = 0;
            period_sum_ticks = 0;
            high_sum_ticks = 0;
          }
        }

    }
}

  void HAL_UART_TxCpltCallback(UART_HandleTypeDef *huart)
  {
    if (huart->Instance == USART1)
    {
      tx_busy = 0;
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
#ifdef USE_FULL_ASSERT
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
