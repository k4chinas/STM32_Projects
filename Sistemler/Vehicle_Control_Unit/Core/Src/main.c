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
#include "fatfs.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdio.h>
#include <math.h>
#include <string.h>
#include <stdlib.h>
#include "lwgps/lwgps.h"
#include "nextion.h"
#include "lora.h"
#include "data.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define NTC_PERIOD_MS     50
#define SEND_PERIOD_MS    1000	// ekran + LoRa + SD kart
#define SD_RETRY_MS       5000
#define TIMEOUT_MS        3000	// bu kadar sure veri gelmezse degerler sifirlanir

#define TEKER_CEVRESI     1.4765f	// m (0.47 m cap)
#define TEKER_MIN_MS      35		// ~150 km/h, daha kisa gelen pulse'lar gurultu

#define ROLE1_SICAKLIK    55
#define ROLE2_SICAKLIK    70
#define HISTEREZIS        5

#define LOG_DOSYASI       "log.txt"
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
ADC_HandleTypeDef hadc1;
ADC_HandleTypeDef hadc2;
ADC_HandleTypeDef hadc3;

SPI_HandleTypeDef hspi1;

UART_HandleTypeDef huart4;
UART_HandleTypeDef huart5;
UART_HandleTypeDef huart1;
UART_HandleTypeDef huart2;
UART_HandleTypeDef huart3;
DMA_HandleTypeDef hdma_usart1_rx;
DMA_HandleTypeDef hdma_usart2_rx;
DMA_HandleTypeDef hdma_usart3_rx;

/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_DMA_Init(void);
static void MX_ADC1_Init(void);
static void MX_ADC2_Init(void);
static void MX_ADC3_Init(void);
static void MX_SPI1_Init(void);
static void MX_UART4_Init(void);
static void MX_UART5_Init(void);
static void MX_USART1_UART_Init(void);
static void MX_USART2_UART_Init(void);
static void MX_USART3_UART_Init(void);
/* USER CODE BEGIN PFP */
void NTC_Read(void);
int Thermistor(int analogValue);
void Protection(void);
void Timeout_Check(void);
void FC_Resync(void);
void SD(void);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
//SD KART
FATFS fs;
FIL fil;
uint8_t sd_ready = 0;
uint32_t hata = 0;
char log_str[512];

//GPS
lwgps_t gps;
uint8_t rxg_buff[128];
uint8_t rxg_index = 0;
uint8_t rxg_data = 0;

//BMS, FUEL CELL, JOULEMETER
uint8_t Rx_data[BMS_SIZE];
uint8_t FC_Rx[FC_SIZE];			// DMA buraya yazar
uint8_t FC_Data[FC_SIZE];		// son dogru paket
uint8_t JouleData[JOULE_SIZE];
volatile uint8_t fc_kaydi = 0;
volatile uint32_t rx1time, rx2time, rx3time;

//NTC
int mhts;						// en sicak sensor
char ntc_buff[4];
uint8_t role = 0;

//HIZ
volatile uint32_t pulse1, pulse2;
volatile uint32_t pulse1_time, pulse2_time;
volatile int speed = 0;			// km/h
float meter = 0;

uint32_t ntc_time, send_time;
uint32_t sayac = 0;

//UART

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
	/* huart1 ve huart3 circular DMA, tekrar baslatmaya gerek yok */
	if(huart == &huart1){
		rx1time = HAL_GetTick();
	}
	else if(huart == &huart3){
		rx3time = HAL_GetTick();
	}
	else if(huart == &huart2){
		if(FC_Rx[0] == 0){
			memcpy(FC_Data, FC_Rx, FC_SIZE);
			rx2time = HAL_GetTick();
			HAL_UART_Receive_DMA(&huart2, FC_Rx, FC_SIZE);
		}
		else fc_kaydi = 1;		// paket kaymis, ana dongude duzeltilecek
	}
	else if(huart == &huart4){
		if(rxg_index < sizeof(rxg_buff)) rxg_buff[rxg_index++] = rxg_data;
		if(rxg_data == '\n' || rxg_index == sizeof(rxg_buff)){
			lwgps_process(&gps, rxg_buff, rxg_index);
			rxg_index = 0;
		}
		HAL_UART_Receive_IT(&huart4, &rxg_data, 1);
	}
}

void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
	if(huart == &huart4){
		rxg_index = 0;
		HAL_UART_Receive_IT(&huart4, &rxg_data, 1);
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
   MX_ADC1_Init();
   MX_ADC2_Init();
   MX_ADC3_Init();
   MX_USART2_UART_Init();
   MX_USART3_UART_Init();
   MX_UART5_Init();
   MX_SPI1_Init();
   MX_FATFS_Init();
   MX_UART4_Init();
  /* USER CODE BEGIN 2 */
  HAL_GPIO_WritePin(LED_GPIO_Port, LED_Pin, 1);

  HAL_ADCEx_Calibration_Start(&hadc1);
  HAL_ADCEx_Calibration_Start(&hadc2);
  HAL_ADCEx_Calibration_Start(&hadc3);

  lwgps_init(&gps);
  HAL_UART_Receive_DMA(&huart1, Rx_data, BMS_SIZE);
  HAL_UART_Receive_DMA(&huart2, FC_Rx, FC_SIZE);
  HAL_UART_Receive_DMA(&huart3, JouleData, JOULE_SIZE);
  HAL_UART_Receive_IT(&huart4, &rxg_data, 1);
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
	  if(HAL_GetTick() - ntc_time >= NTC_PERIOD_MS){
		  ntc_time = HAL_GetTick();
		  NTC_Read();
		  Protection();
	  }

	  Timeout_Check();
	  if(fc_kaydi) FC_Resync();

	  if(HAL_GetTick() - send_time >= SEND_PERIOD_MS){
		  send_time = HAL_GetTick();
		  sayac++;

		  DATA();
		  Lora_Transmit();
		  Nextion();	// 9600 baud'da yarim saniyeden fazla suruyor
		  NTC_Read();
		  Protection();
		  SD();

		  HAL_GPIO_TogglePin(LED_GPIO_Port, LED_Pin);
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
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL2;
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

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK)
  {
    Error_Handler();
  }
  PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_ADC;
  PeriphClkInit.AdcClockSelection = RCC_ADCPCLK2_DIV2;
  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief ADC1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_ADC1_Init(void)
{

  /* USER CODE BEGIN ADC1_Init 0 */

  /* USER CODE END ADC1_Init 0 */

  ADC_ChannelConfTypeDef sConfig = {0};

  /* USER CODE BEGIN ADC1_Init 1 */

  /* USER CODE END ADC1_Init 1 */

  /** Common config
  */
  hadc1.Instance = ADC1;
  hadc1.Init.ScanConvMode = ADC_SCAN_DISABLE;
  hadc1.Init.ContinuousConvMode = ENABLE;
  hadc1.Init.DiscontinuousConvMode = DISABLE;
  hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;
  hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
  hadc1.Init.NbrOfConversion = 1;
  if (HAL_ADC_Init(&hadc1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Regular Channel
  */
  sConfig.Channel = ADC_CHANNEL_0;
  sConfig.Rank = ADC_REGULAR_RANK_1;
  sConfig.SamplingTime = ADC_SAMPLETIME_55CYCLES_5;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN ADC1_Init 2 */

  /* USER CODE END ADC1_Init 2 */

}

/**
  * @brief ADC2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_ADC2_Init(void)
{

  /* USER CODE BEGIN ADC2_Init 0 */

  /* USER CODE END ADC2_Init 0 */

  ADC_ChannelConfTypeDef sConfig = {0};

  /* USER CODE BEGIN ADC2_Init 1 */

  /* USER CODE END ADC2_Init 1 */

  /** Common config
  */
  hadc2.Instance = ADC2;
  hadc2.Init.ScanConvMode = ADC_SCAN_DISABLE;
  hadc2.Init.ContinuousConvMode = ENABLE;
  hadc2.Init.DiscontinuousConvMode = DISABLE;
  hadc2.Init.ExternalTrigConv = ADC_SOFTWARE_START;
  hadc2.Init.DataAlign = ADC_DATAALIGN_RIGHT;
  hadc2.Init.NbrOfConversion = 1;
  if (HAL_ADC_Init(&hadc2) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Regular Channel
  */
  sConfig.Channel = ADC_CHANNEL_13;
  sConfig.Rank = ADC_REGULAR_RANK_1;
  sConfig.SamplingTime = ADC_SAMPLETIME_55CYCLES_5;
  if (HAL_ADC_ConfigChannel(&hadc2, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN ADC2_Init 2 */

  /* USER CODE END ADC2_Init 2 */

}

/**
  * @brief ADC3 Initialization Function
  * @param None
  * @retval None
  */
static void MX_ADC3_Init(void)
{

  /* USER CODE BEGIN ADC3_Init 0 */

  /* USER CODE END ADC3_Init 0 */

  ADC_ChannelConfTypeDef sConfig = {0};

  /* USER CODE BEGIN ADC3_Init 1 */

  /* USER CODE END ADC3_Init 1 */

  /** Common config
  */
  hadc3.Instance = ADC3;
  hadc3.Init.ScanConvMode = ADC_SCAN_DISABLE;
  hadc3.Init.ContinuousConvMode = DISABLE;
  hadc3.Init.DiscontinuousConvMode = DISABLE;
  hadc3.Init.ExternalTrigConv = ADC_SOFTWARE_START;
  hadc3.Init.DataAlign = ADC_DATAALIGN_RIGHT;
  hadc3.Init.NbrOfConversion = 1;
  if (HAL_ADC_Init(&hadc3) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Regular Channel
  */
  sConfig.Channel = ADC_CHANNEL_1;
  sConfig.Rank = ADC_REGULAR_RANK_1;
  sConfig.SamplingTime = ADC_SAMPLETIME_55CYCLES_5;
  if (HAL_ADC_ConfigChannel(&hadc3, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN ADC3_Init 2 */

  /* USER CODE END ADC3_Init 2 */

}

/**
  * @brief SPI1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_SPI1_Init(void)
{

  /* USER CODE BEGIN SPI1_Init 0 */

  /* USER CODE END SPI1_Init 0 */

  /* USER CODE BEGIN SPI1_Init 1 */

  /* USER CODE END SPI1_Init 1 */
  /* SPI1 parameter configuration*/
  hspi1.Instance = SPI1;
  hspi1.Init.Mode = SPI_MODE_MASTER;
  hspi1.Init.Direction = SPI_DIRECTION_2LINES;
  hspi1.Init.DataSize = SPI_DATASIZE_8BIT;
  hspi1.Init.CLKPolarity = SPI_POLARITY_LOW;
  hspi1.Init.CLKPhase = SPI_PHASE_1EDGE;
  hspi1.Init.NSS = SPI_NSS_SOFT;
  hspi1.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_4;
  hspi1.Init.FirstBit = SPI_FIRSTBIT_MSB;
  hspi1.Init.TIMode = SPI_TIMODE_DISABLE;
  hspi1.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
  hspi1.Init.CRCPolynomial = 10;
  if (HAL_SPI_Init(&hspi1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN SPI1_Init 2 */

  /* USER CODE END SPI1_Init 2 */

}

/**
  * @brief UART4 Initialization Function
  * @param None
  * @retval None
  */
static void MX_UART4_Init(void)
{

  /* USER CODE BEGIN UART4_Init 0 */

  /* USER CODE END UART4_Init 0 */

  /* USER CODE BEGIN UART4_Init 1 */

  /* USER CODE END UART4_Init 1 */
  huart4.Instance = UART4;
  huart4.Init.BaudRate = 9600;
  huart4.Init.WordLength = UART_WORDLENGTH_8B;
  huart4.Init.StopBits = UART_STOPBITS_1;
  huart4.Init.Parity = UART_PARITY_NONE;
  huart4.Init.Mode = UART_MODE_TX_RX;
  huart4.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart4.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart4) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN UART4_Init 2 */

  /* USER CODE END UART4_Init 2 */

}

/**
  * @brief UART5 Initialization Function
  * @param None
  * @retval None
  */
static void MX_UART5_Init(void)
{

  /* USER CODE BEGIN UART5_Init 0 */

  /* USER CODE END UART5_Init 0 */

  /* USER CODE BEGIN UART5_Init 1 */

  /* USER CODE END UART5_Init 1 */
  huart5.Instance = UART5;
  huart5.Init.BaudRate = 9600;
  huart5.Init.WordLength = UART_WORDLENGTH_8B;
  huart5.Init.StopBits = UART_STOPBITS_1;
  huart5.Init.Parity = UART_PARITY_NONE;
  huart5.Init.Mode = UART_MODE_TX_RX;
  huart5.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart5.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart5) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN UART5_Init 2 */

  /* USER CODE END UART5_Init 2 */

}

/**
  * @brief USART1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART1_UART_Init(void)
{

  /* USER CODE BEGIN USART1_Init 0 */

  /* USER CODE END USART1_Init 0 */

  /* USER CODE BEGIN USART1_Init 1 */

  /* USER CODE END USART1_Init 1 */
  huart1.Instance = USART1;
  huart1.Init.BaudRate = 9600;
  huart1.Init.WordLength = UART_WORDLENGTH_8B;
  huart1.Init.StopBits = UART_STOPBITS_1;
  huart1.Init.Parity = UART_PARITY_NONE;
  huart1.Init.Mode = UART_MODE_TX_RX;
  huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart1.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART1_Init 2 */

  /* USER CODE END USART1_Init 2 */

}

/**
  * @brief USART2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART2_UART_Init(void)
{

  /* USER CODE BEGIN USART2_Init 0 */

  /* USER CODE END USART2_Init 0 */

  /* USER CODE BEGIN USART2_Init 1 */

  /* USER CODE END USART2_Init 1 */
  huart2.Instance = USART2;
  huart2.Init.BaudRate = 9600;
  huart2.Init.WordLength = UART_WORDLENGTH_8B;
  huart2.Init.StopBits = UART_STOPBITS_1;
  huart2.Init.Parity = UART_PARITY_NONE;
  huart2.Init.Mode = UART_MODE_TX_RX;
  huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart2.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART2_Init 2 */

  /* USER CODE END USART2_Init 2 */

}

/**
  * @brief USART3 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART3_UART_Init(void)
{

  /* USER CODE BEGIN USART3_Init 0 */

  /* USER CODE END USART3_Init 0 */

  /* USER CODE BEGIN USART3_Init 1 */

  /* USER CODE END USART3_Init 1 */
  huart3.Instance = USART3;
  huart3.Init.BaudRate = 9600;
  huart3.Init.WordLength = UART_WORDLENGTH_8B;
  huart3.Init.StopBits = UART_STOPBITS_1;
  huart3.Init.Parity = UART_PARITY_NONE;
  huart3.Init.Mode = UART_MODE_TX_RX;
  huart3.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart3.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart3) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART3_Init 2 */

  /* USER CODE END USART3_Init 2 */

}

/**
  * Enable DMA controller clock
  */
static void MX_DMA_Init(void)
{

  /* DMA controller clock enable */
  __HAL_RCC_DMA1_CLK_ENABLE();

  /* DMA interrupt init */
  /* DMA1_Channel3_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA1_Channel3_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(DMA1_Channel3_IRQn);
  /* DMA1_Channel5_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA1_Channel5_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(DMA1_Channel5_IRQn);
  /* DMA1_Channel6_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA1_Channel6_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(DMA1_Channel6_IRQn);

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
/* USER CODE BEGIN MX_GPIO_Init_1 */
/* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOD_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOC, LED_Pin|RELAY_Pin|RELAY2_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_6, GPIO_PIN_RESET);

  /*Configure GPIO pins : LED_Pin RELAY2_Pin */
  GPIO_InitStruct.Pin = LED_Pin|RELAY2_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

  /*Configure GPIO pin : fc_detect_Pin */
  GPIO_InitStruct.Pin = fc_detect_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLDOWN;
  HAL_GPIO_Init(fc_detect_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pins : rpm2_Pin rpm_Pin */
  GPIO_InitStruct.Pin = rpm2_Pin|rpm_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_FALLING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

  /*Configure GPIO pin : RELAY_Pin */
  GPIO_InitStruct.Pin = RELAY_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_PULLDOWN;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(RELAY_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : PB6 */
  GPIO_InitStruct.Pin = GPIO_PIN_6;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /*Configure GPIO pin : BUTTON_Pin */
  GPIO_InitStruct.Pin = BUTTON_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_FALLING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(BUTTON_GPIO_Port, &GPIO_InitStruct);

  /* EXTI interrupt init*/
  HAL_NVIC_SetPriority(EXTI2_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(EXTI2_IRQn);

  HAL_NVIC_SetPriority(EXTI9_5_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(EXTI9_5_IRQn);

/* USER CODE BEGIN MX_GPIO_Init_2 */
/* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */
static int ADC_Read(ADC_HandleTypeDef *hadc){
	int val = 0;

	HAL_ADC_Start(hadc);
	if(HAL_ADC_PollForConversion(hadc, 10) == HAL_OK) val = HAL_ADC_GetValue(hadc);
	HAL_ADC_Stop(hadc);
	return val;
}

/* NTC ustte, 10k altta. Sensor takili degilse pin 0'a cekiliyor.
 * Kisa devrede adc 4095 olur, sinirlaninca cok yuksek sicaklik cikar ve
 * koruma devreye girer. */
int Thermistor(int analogValue){
	if(analogValue < 20) return 0;
	if(analogValue > 4080) analogValue = 4080;

	double R = 10000.0 * (4095.0 / analogValue - 1.0);
	double t = log(R);
	t = 1.0 / (0.001129148 + (0.000234125 + (0.0000000876741 * t * t)) * t);
	t = t - 273.15;

	if(t < 0) t = 0;
	if(t > 255) t = 255;
	return (int)t;
}

/* 3 sensorun en sicagi */
void NTC_Read(void){
	int t1 = Thermistor(ADC_Read(&hadc1));
	int t2 = Thermistor(ADC_Read(&hadc2));
	int t3 = Thermistor(ADC_Read(&hadc3));

	mhts = t1;
	if(t2 > mhts) mhts = t2;
	if(t3 > mhts) mhts = t3;
	snprintf(ntc_buff, sizeof(ntc_buff), "%d", mhts);
}

/* 55 derecede 1. role, 70 derecede ikisi birden ceker.
 * Sinirda surekli acilip kapanmasin diye 5 derece altinda birakir. */
void Protection(void){
	if(mhts >= ROLE2_SICAKLIK) role = 2;
	else if(mhts >= ROLE1_SICAKLIK && role == 0) role = 1;

	if(role == 2 && mhts < ROLE2_SICAKLIK - HISTEREZIS) role = 1;
	if(role == 1 && mhts < ROLE1_SICAKLIK - HISTEREZIS) role = 0;

	uint8_t fc = HAL_GPIO_ReadPin(fc_detect_GPIO_Port, fc_detect_Pin);

	HAL_GPIO_WritePin(RELAY_GPIO_Port, RELAY_Pin, (role >= 1 || fc) ? GPIO_PIN_SET : GPIO_PIN_RESET);
	HAL_GPIO_WritePin(RELAY2_GPIO_Port, RELAY2_Pin, (role == 2 || fc) ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

/* t kesmede degisebildigi icin once kopyasi aliniyor */
static uint8_t Zaman_Asimi(volatile uint32_t *t){
	uint32_t last = *t;
	return (HAL_GetTick() - last) >= TIMEOUT_MS;
}

/* Veri gelmeyen modulun eski degerleri ekranda kalmasin */
void Timeout_Check(void){
	if(Zaman_Asimi(&pulse1_time) && Zaman_Asimi(&pulse2_time)) speed = 0;
	if(Zaman_Asimi(&rx1time)) memset(Rx_data, 0, sizeof(Rx_data));
	if(Zaman_Asimi(&rx2time)) memset(FC_Data, 0, sizeof(FC_Data));
	if(Zaman_Asimi(&rx3time)) memset(JouleData, 0, sizeof(JouleData));

	uint32_t pulse = (pulse1 > pulse2) ? pulse1 : pulse2;
	meter = pulse * TEKER_CEVRESI;
}

/* Fuel cell paketi ortadan yakalandiysa hattin bosalmasini bekleyip bastan basla */
void FC_Resync(void){
	uint32_t t = HAL_GetTick();

	HAL_UART_AbortReceive(&huart2);
	__HAL_UART_CLEAR_IDLEFLAG(&huart2);
	while(!__HAL_UART_GET_FLAG(&huart2, UART_FLAG_IDLE) && HAL_GetTick() - t < 50);
	__HAL_UART_CLEAR_IDLEFLAG(&huart2);

	fc_kaydi = 0;
	HAL_UART_Receive_DMA(&huart2, FC_Rx, FC_SIZE);
}

/* Iki tekerde birer sensor var, turda bir pulse */
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin){
	uint32_t now = HAL_GetTick();
	uint32_t dt;

	if(GPIO_Pin == rpm_Pin){
		dt = now - pulse1_time;
		if(dt < TEKER_MIN_MS) return;
		pulse1++;
		pulse1_time = now;
	}
	else if(GPIO_Pin == rpm2_Pin){
		dt = now - pulse2_time;
		if(dt < TEKER_MIN_MS) return;
		pulse2++;
		pulse2_time = now;
	}
	else return;

	speed = (int)(TEKER_CEVRESI * 3600.0f / dt);	// m/ms -> km/h
}

void SD(void){
	static uint32_t last_try = 0;
	UINT bw;
	int len;

	if(!sd_ready){
		/* Kart yoksa her turda denemek donguyu yavaslatiyor */
		if(last_try != 0 && HAL_GetTick() - last_try < SD_RETRY_MS) return;
		last_try = HAL_GetTick();

		/* Kart cikarilip takildiysa surucunun bastan baslamasi lazim */
		FATFS_UnLinkDriver(USERPath);
		MX_FATFS_Init();
		if(f_mount(&fs, USERPath, 1) != FR_OK){
			hata++;
			return;
		}
		sd_ready = 1;
	}

	len = snprintf(log_str, sizeof(log_str),
			"no:%lu*saat:%d*dakika:%d*saniye:%d*SPEED:%s*BV:%s*SOC:%s*BPS:%s*BA:%s*"
			"V1:%s*V2:%s*V3:%s*V4:%s*V5:%s*V6:%s*V7:%s*V8:%s*V9:%s*V10:%s*V11:%s*V12:%s*V13:%s*"
			"WH:%s*lon:%s*lat:%s*altitude:%d*KE:%s*MHTS:%s*"
			"FCV:%s*FCS:%s*FCA:%s*FC12V:%s*FCW:%s*FCIS:%s*JV:%s*JA:%s*JWH:%s\n",
			(unsigned long)sayac, (gps.hours + 3) % 24, gps.minutes, gps.seconds,	// UTC+3
			S_speed, S_total_voltage, S_soc, S_max_temperature, S_current,
			S_voltages[0], S_voltages[1], S_voltages[2], S_voltages[3], S_voltages[4],
			S_voltages[5], S_voltages[6], S_voltages[7], S_voltages[8], S_voltages[9],
			S_voltages[10], S_voltages[11], S_voltages[12],
			S_watt_hour, lon_buff, lat_buff, (int)gps.altitude, S_KE, ntc_buff,
			S_FCV, S_FCS, S_FCA, S_FC12V, S_FCW, S_FCIS,
			S_JoulemeterVBUS, S_JoulemeterCurrent, S_JoulemeterWH);
	if(len >= (int)sizeof(log_str)) len = sizeof(log_str) - 1;

	if(f_open(&fil, LOG_DOSYASI, FA_OPEN_ALWAYS | FA_WRITE) != FR_OK){
		sd_ready = 0;
		hata++;
		return;
	}
	if(f_lseek(&fil, f_size(&fil)) != FR_OK || f_write(&fil, log_str, len, &bw) != FR_OK || (int)bw != len){
		sd_ready = 0;
		hata++;
	}
	if(f_close(&fil) != FR_OK) sd_ready = 0;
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
