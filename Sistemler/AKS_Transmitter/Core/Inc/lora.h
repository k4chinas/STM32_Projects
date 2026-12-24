/*
 * lora.h
 *
 *  LoRa E32 modulu, UART5 (PC12 TX, PD2 RX)
 */

#ifndef INC_LORA_H_
#define INC_LORA_H_

#include "main.h"

/* Alici modulun adresi ve kanali (E32 fixed transmission) */
#define LORA_ADDH     0
#define LORA_ADDL     63
#define LORA_CHAN     23

#define LORA_PAKET    88		// '$' ... '#' arasi, AKS_Receiver projesindeki ile ayni olmali
#define LORA_PERIYOT  1000		// Gonderme araligi (ms)

#define BATARYA_WH    1400		// Tam dolu bataryanin enerjisi

extern UART_HandleTypeDef huart5;

void Lora_Hazirla(uint8_t hiz);
void Lora_Transmit(uint8_t hiz);

#endif /* INC_LORA_H_ */
