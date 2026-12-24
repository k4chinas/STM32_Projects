/*
 * sd_kart.h
 *
 *  Butun verileri saniyede bir SD karta CSV olarak yazar
 */

#ifndef INC_SD_KART_H_
#define INC_SD_KART_H_

#include "main.h"

#define LOG_DOSYASI   "LOG.CSV"
#define SD_RETRY_MS   5000 // Kart yoksa bu kadar arayla tekrar denenir
#define SD_SATIR      320

extern volatile uint32_t sd_satir_sayisi; // debugger'dan bakmak icin
extern volatile uint32_t sd_hata;

int Sd_Satir(char *satir, int boyut);
void Sd_Yaz(const char *satir, int len);

#endif /* INC_SD_KART_H_ */
