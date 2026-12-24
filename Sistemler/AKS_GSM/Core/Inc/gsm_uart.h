/*
 * gsm_uart.h
 *
 *  SIM800C'nin seri hatti (PA9, PA10)
 */

#ifndef INC_GSM_UART_H_
#define INC_GSM_UART_H_

#include "main.h"

/*
 * Kartta modulun TXD'si PA9'a, RXD'si PA10'a gidiyor. Yani hatlar capraz degil ve
 * USART1 bu haliyle modulle konusamiyor.
 *
 * 0 -> kart cizildigi gibi: PA9'dan USART1 half duplex modunda aliniyor,
 *      PA10'dan TIM7 kesmesiyle bit bit gonderiliyor
 * 1 -> kartta iki hat yer degistirildi, normal USART1 kullaniliyor
 */
#define GSM_HAT_CAPRAZ 0

void GSM_Uart_Basla(void);
void GSM_Uart_Gonder(const uint8_t *data, uint16_t len);
void GSM_Uart_Kesme(void); // TIM7 kesmesinden cagrilir

#endif /* INC_GSM_UART_H_ */
