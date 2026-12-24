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

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <string.h>
#include <stdlib.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define LORA_PAKET  88	// '$' ... '#' arasi, aractaki ile ayni olmali
#define PC_PAKET    98	// bilgisayara giden: LoRa paketi + fuel cell degerleri

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
UART_HandleTypeDef huart1;
UART_HandleTypeDef huart2;
DMA_HandleTypeDef hdma_usart1_rx;

/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_DMA_Init(void);
static void MX_USART2_UART_Init(void);
static void MX_USART1_UART_Init(void);
/* USER CODE BEGIN PFP */
int Buffer(void);
void Lora_Data(void);
void FC(void);
void PC_Gonder(void);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
//BMS
uint8_t F_SOC = 0;
uint8_t F_MaxTemp = 0;
uint8_t F_Speed = 0;
float batarya_akim = 0;
float batarya_voltage = 0;
float batarya_wh = 0;
float batarya_watt = 0;
int kalan_enerji = 0;

//NTC
int batarya_max_sicaklik = 0;

//JOULEMETER
float eys_voltage = 0;
float eys_current = 0;
float eys_wh = 0;

//FUEL CELL
uint8_t FC_Data[8];
float fuel_cell_voltage = 0;
float fuel_cell_current = 0;
float fuel_cell_internal_temp = 0;
float fuel_cell_external_temp = 0;
float fuel_cell_12v = 0;
float fuel_cell_watt = 0;

//GPS
double longitude = 0;
double latitude = 0;

//HABERLESME
uint8_t Lora[LORA_PAKET];			// DMA circular buffer
uint8_t buffer[PC_PAKET];
volatile uint8_t yeni_veri = 0;

/* Paket buffer'in ortasindan basladiginda da yakalamak icin
 * hem yarida hem sonda kontrol ediliyor */
void HAL_UART_RxHalfCpltCallback(UART_HandleTypeDef *huart)
{
	if(huart == &huart1) yeni_veri = 1;
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
	if(huart == &huart1) yeni_veri = 1;
}

void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
	if(huart == &huart1) HAL_UART_Receive_DMA(&huart1, Lora, LORA_PAKET);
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
  MX_USART2_UART_Init();
  MX_USART1_UART_Init();
  /* USER CODE BEGIN 2 */
  HAL_UART_Receive_DMA(&huart1, Lora, LORA_PAKET);
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
	  if(yeni_veri){
		  yeni_veri = 0;
		  HAL_Delay(100);		// 88 byte 9600 baud'da ~92 ms, paketin geri kalani gelsin

		  if(Buffer()){
			  Lora_Data();
			  PC_Gonder();
			  HAL_GPIO_TogglePin(LD2_GPIO_Port, LD2_Pin);
		  }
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
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE3);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = 8;
  RCC_OscInitStruct.PLL.PLLN = 72;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 2;
  RCC_OscInitStruct.PLL.PLLR = 2;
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
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV2;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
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
  huart2.Init.BaudRate = 115200;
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
  * Enable DMA controller clock
  */
static void MX_DMA_Init(void)
{

  /* DMA controller clock enable */
  __HAL_RCC_DMA2_CLK_ENABLE();

  /* DMA interrupt init */
  /* DMA2_Stream2_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA2_Stream2_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(DMA2_Stream2_IRQn);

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
  __HAL_RCC_GPIOH_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(LD2_GPIO_Port, LD2_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin : B1_Pin */
  GPIO_InitStruct.Pin = B1_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_FALLING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(B1_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : LD2_Pin */
  GPIO_InitStruct.Pin = LD2_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(LD2_GPIO_Port, &GPIO_InitStruct);

/* USER CODE BEGIN MX_GPIO_Init_2 */
/* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */

/* Paket buffer'in herhangi bir yerinden baslayabilir. Hiz, SOC gibi degerler
 * binary geldigi icin tek basina '$' aramak yetmiyor (hiz 36 olunca da '$' gibi
 * gorunuyor), '#' ve '*' karakterlerinin yeri de kontrol ediliyor.
 * Yeni ve duzgun bir paket varsa 1 doner. */
int Buffer(void){
	static const uint8_t ayrac[] = {6, 8, 10, 12, 21, 26, 34, 43, 49, 55, 62, 72, 82, 86};
	uint8_t kopya[LORA_PAKET];
	unsigned k;

	memcpy(kopya, Lora, sizeof(kopya));

	for(int i = 0; i < LORA_PAKET; i++){
		if(kopya[i] != '$' || kopya[(i + LORA_PAKET - 1) % LORA_PAKET] != '#') continue;

		for(k = 0; k < sizeof(ayrac); k++){
			if(kopya[(i + ayrac[k]) % LORA_PAKET] != '*') break;
		}
		if(k != sizeof(ayrac)) continue;

		for(int m = 0; m < LORA_PAKET; m++) buffer[m] = kopya[(i + m) % LORA_PAKET];

		/* Ayni paketi ikinci kere gonderme */
		memset(Lora, 0, sizeof(Lora));
		return 1;
	}
	return 0;
}

/* ASCII alanlar sayiya cevriliyor, sonlarina '\0' koymak icin kopyalaniyor */
static double Sayi(int yer, int n){
	char s[12];
	memcpy(s, &buffer[yer], n);
	s[n] = '\0';
	return atof(s);
}

void Lora_Data(void){
	batarya_voltage      = Sayi(1, 5);
	F_SOC                = buffer[7];
	F_MaxTemp            = buffer[9];
	F_Speed              = buffer[11];
	batarya_akim         = Sayi(13, 8) * (-1);	// BMS desarji eksi veriyor
	kalan_enerji         = (int)Sayi(22, 4);
	batarya_wh           = Sayi(27, 7);
	batarya_watt         = batarya_voltage * batarya_akim;

	memcpy(FC_Data, &buffer[35], sizeof(FC_Data));
	FC();

	eys_voltage          = Sayi(44, 5);
	eys_current          = Sayi(50, 5);
	eys_wh               = Sayi(56, 6);
	longitude            = Sayi(63, 9);
	latitude             = Sayi(73, 9);
	batarya_max_sicaklik = (int)Sayi(83, 3);
}

void FC(void){
	fuel_cell_voltage = FC_Data[2] / 3.0f;
	fuel_cell_current = FC_Data[6] / 5.0f;
	fuel_cell_internal_temp = FC_Data[1] / 2.0f;
	fuel_cell_external_temp = FC_Data[4] / 2.0f;
	fuel_cell_12v = FC_Data[7] / 10.0f;
	fuel_cell_watt = fuel_cell_voltage * fuel_cell_current;
}

/* LoRa paketinin sonuna cozulmus fuel cell degerleri eklenip ST-Link VCP'den
 * bilgisayara gonderiliyor */
void PC_Gonder(void){
	/* Ham fuel cell byte'lari '$', '*' ile karismasin */
	memset(&buffer[35], 0, 8);

	buffer[88] = (uint8_t)fuel_cell_internal_temp;
	buffer[89] = '*';
	buffer[90] = (uint8_t)fuel_cell_voltage;
	buffer[91] = '*';
	buffer[92] = (uint8_t)fuel_cell_external_temp;
	buffer[93] = '*';
	buffer[94] = (uint8_t)fuel_cell_current;
	buffer[95] = '*';
	buffer[96] = (uint8_t)fuel_cell_12v;
	buffer[97] = '*';

	HAL_UART_Transmit(&huart2, buffer, PC_PAKET, 100);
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
