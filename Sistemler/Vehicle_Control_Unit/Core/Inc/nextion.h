/*
 * nextion.h
 *
 *  Created on: Apr 14, 2023
 */

#ifndef INC_NEXTION_H_
#define INC_NEXTION_H_

#include "main.h"

extern UART_HandleTypeDef huart1;

void Nextion(void);
void NEXTION_SendString(const char *ID, const char *string);

#endif /* INC_NEXTION_H_ */
