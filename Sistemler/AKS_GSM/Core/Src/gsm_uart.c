/*
 * gsm_uart.c
 *
 *  SIM800C'nin seri hatti. Neden iki yol oldugu gsm_uart.h'da yaziyor.
 */

#include "gsm_uart.h"
#include "cmsis_os.h"

extern UART_HandleTypeDef huart1;
extern TIM_HandleTypeDef htim7;

#if GSM_HAT_CAPRAZ == 0

static const uint8_t *tx_data;
static uint16_t tx_kalan;
static uint16_t tx_kare; // start + 8 bit + stop
static uint8_t tx_bit; // karede kalan bit
static volatile uint8_t tx_mesgul = 0;

void GSM_Uart_Basla(void){
	HAL_HalfDuplex_EnableReceiver(&huart1); //USART1 sadece dinliyor, PA9'u surmuyor
}

/*
 * TIM7 her bit suresinde bir (52 us) kesme veriyor. Bitler kaymasin diye onceligi
 * RTOS sinirinin ustunde (3), bu yuzden burada RTOS fonksiyonu cagrilmaz.
 */
void GSM_Uart_Kesme(void){
	if(tx_bit == 0){
		if(tx_kalan == 0){
			HAL_TIM_Base_Stop_IT(&htim7);
			tx_mesgul = 0;
			return;
		}
		tx_kare = (*tx_data << 1) | 0x200; //start biti 0, stop biti 1
		tx_data++;
		tx_kalan--;
		tx_bit = 10;
	}
	HAL_GPIO_WritePin(GSM_TX_GPIO_Port, GSM_TX_Pin, (tx_kare & 1) ? GPIO_PIN_SET : GPIO_PIN_RESET);
	tx_kare >>= 1;
	tx_bit--;
}

void GSM_Uart_Gonder(const uint8_t *data, uint16_t len){
	tx_data = data;
	tx_kalan = len;
	tx_bit = 0;
	tx_mesgul = 1;
	HAL_TIM_Base_Start_IT(&htim7);
	while(tx_mesgul == 1) osDelay(1); //Beklerken diger task'lar calisiyor
}

#else

/* MX_USART1_UART_Init half duplex ayarliyor, burada normal moda aliniyor */
void GSM_Uart_Basla(void){
	GPIO_InitTypeDef GPIO_InitStruct = {0};

	GPIO_InitStruct.Pin = GPIO_PIN_9|GSM_TX_Pin;
	GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
	GPIO_InitStruct.Pull = GPIO_PULLUP;
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
	GPIO_InitStruct.Alternate = GPIO_AF7_USART1;
	HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

	HAL_UART_Init(&huart1);
}

void GSM_Uart_Kesme(void){
}

void GSM_Uart_Gonder(const uint8_t *data, uint16_t len){
	HAL_UART_Transmit(&huart1, (uint8_t *)data, len, 1000);
}

#endif
