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
#include "adc.h"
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
#define ADC_BUF_SIZE 100U
#define ADC_COUNTS 4095.0f
#define VREFINT_MV 1200.0f
#define TEMP_SENSOR_V25_MV 1430.0f
#define TEMP_SENSOR_SLOPE_MV_PER_C 4.3f
#define TX_FRAME_SIZE 12U
#define TX_FRAMES_PER_HALF ((ADC_BUF_SIZE / 4U) - 1U)
#define TX_QUEUE_SIZE (TX_FRAMES_PER_HALF + 1U)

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

volatile uint8_t sw_event = 0;
volatile uint16_t adc_dma_buf[ADC_BUF_SIZE];
volatile uint8_t isHalf =0;
volatile uint8_t isFull = 0;
uint8_t hasStarted = 0;

static uint8_t tx_queue[TX_QUEUE_SIZE][TX_FRAME_SIZE];
static uint8_t tx_active[TX_FRAME_SIZE];
static volatile uint8_t tx_head = 0;
static volatile uint8_t tx_tail = 0;
static volatile uint8_t tx_busy = 0;
static volatile uint8_t tx_done = 0;

static uint8_t TX_NextIndex(uint8_t index)
{
  return (uint8_t)((index + 1U) % TX_QUEUE_SIZE);
}

static void VOFA_QueueLatestHalf(const volatile uint16_t *samples)
{
  const uint8_t frame_tail[4] = {0x00, 0x00, 0x80, 0x7f};
  uint8_t index;

  tx_head = tx_tail;
  index = tx_head;

  for (uint32_t frame = 0; frame < TX_FRAMES_PER_HALF; frame++)
  {
    const uint16_t temp_raw = samples[frame * 2U] >> 4;
    const uint16_t vref_raw = samples[frame * 2U + 1U] >> 4;
    float temp_sensor_mv;
    float data[2] = {
      0.0f,
      0.0f
    };

    if (vref_raw == 0U)
    {
      continue;
    }

    temp_sensor_mv = (float)temp_raw * VREFINT_MV / (float)vref_raw;
    data[0] = VREFINT_MV * ADC_COUNTS / (float)vref_raw / 1000.0f;
    data[1] = ((TEMP_SENSOR_V25_MV - temp_sensor_mv) /
               TEMP_SENSOR_SLOPE_MV_PER_C) + 23.0f;

    memcpy(tx_queue[index], data, sizeof(data));
    memcpy(tx_queue[index] + sizeof(data), frame_tail, sizeof(frame_tail));
    index = TX_NextIndex(index);
  }

  tx_head = index;
}

static void VOFA_TxService(void)
{
  HAL_StatusTypeDef status;

  if (tx_done)
  {
    tx_done = 0;
    tx_busy = 0;
  }

  if (tx_busy || (tx_tail == tx_head))
  {
    return;
  }

  memcpy(tx_active, tx_queue[tx_tail], TX_FRAME_SIZE);
  tx_busy = 1;
  status = HAL_UART_Transmit_DMA(&huart1, tx_active, TX_FRAME_SIZE);
  if (status == HAL_OK)
  {
    tx_tail = TX_NextIndex(tx_tail);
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
  MX_ADC1_Init();
  if (HAL_ADCEx_Calibration_Start(&hadc1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN 2 */

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */

    if(sw_event){
      HAL_GPIO_WritePin(GPIOC,GPIO_PIN_12,GPIO_PIN_SET);
      if(!hasStarted){
        HAL_ADC_Start_DMA(&hadc1, (uint32_t*)adc_dma_buf, ADC_BUF_SIZE);
        HAL_TIM_Base_Start(&htim3);
        hasStarted = 1;
      }

      if(isHalf){
        isHalf = 0;
        VOFA_QueueLatestHalf(&adc_dma_buf[0]);
      }

      if(isFull){
        isFull = 0;
        VOFA_QueueLatestHalf(&adc_dma_buf[ADC_BUF_SIZE / 2U]);
      }

      VOFA_TxService();

    }else{
      if(hasStarted){
        HAL_ADC_Stop_DMA(&hadc1);
        HAL_TIM_Base_Stop(&htim3);
        hasStarted = 0;
      }
      HAL_GPIO_WritePin(GPIOC,GPIO_PIN_12,GPIO_PIN_RESET);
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
  RCC_PeriphCLKInitTypeDef PeriphClkInit = {0};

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
  PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_ADC;
  PeriphClkInit.AdcClockSelection = RCC_ADCPCLK2_DIV6;
  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{

    if (GPIO_Pin == GPIO_PIN_12) {

      if(HAL_GPIO_ReadPin(GPIOA,GPIO_PIN_12)){
        sw_event =1;
      } else{
        sw_event =0;
      }
            
    }

}

void HAL_TIM_IC_CaptureCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == TIM3)
    {
        uint16_t now = 0;
        if (htim->Channel == HAL_TIM_ACTIVE_CHANNEL_1)      // 上升沿
        {

    
        }
        else if (htim->Channel == HAL_TIM_ACTIVE_CHANNEL_2) // 下降沿
        {



        }

    }
}

void HAL_ADC_ConvHalfCpltCallback(ADC_HandleTypeDef* hadc)
{
    if (hadc->Instance == ADC1)
    {
        isHalf = 1;
    }
}

void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef* hadc)
{
    if (hadc->Instance == ADC1)
    {
        isFull = 1;
    }
}

  void HAL_UART_TxCpltCallback(UART_HandleTypeDef *huart)
  {
    if (huart->Instance == USART1)
    {
      tx_done = 1;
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
