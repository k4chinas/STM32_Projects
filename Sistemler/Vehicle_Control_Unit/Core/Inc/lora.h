/*
 * lora.h
 *
 *  Created on: Apr 14, 2023
 */

#ifndef INC_LORA_H_
#define INC_LORA_H_

#include "main.h"

/* Alici modulun adresi ve kanali (E32 fixed transmission) */
#define LORA_ADDH     0
#define LORA_ADDL     63
#define LORA_CHAN     23

#define LORA_PAKET    88		// '$' ... '#' arasi, alicidaki ile ayni olmali

extern UART_HandleTypeDef huart5;

void Lora_Transmit(void);

#endif /* INC_LORA_H_ */
