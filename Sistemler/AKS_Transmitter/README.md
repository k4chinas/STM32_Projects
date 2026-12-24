# AKS_Transmitter

**Türkçe** · [English](#english)

Araç kontrol sisteminin (AKS) araçtaki tarafı. Joulemetre (JM), batarya yönetim sistemi (BMS), yakıt pili
ve GPS'i okur, hepsini LoRa ile saniyede bir [AKS_Receiver](../AKS_Receiver)'a yollar. RTOS yok.

| Bağlantı | STM32F103RC |
|---|---|
| JM | USART1, PA9 / PA10, 115200 |
| BMS | USART2, PA2 / PA3, 115200 |
| Yakıt pili / Fuel cell | USART3, PB10 / PB11, 115200 |
| GPS (NEO-6M) | UART4, PC10 / PC11, 9600 |
| LoRa (E32) | UART5, PC12 / PD2, 9600 |
| Teker sensörleri / Wheel sensors | PC6, PC2 |
| LED | PC13 |

- Modüller sırayla dinleniyor. Biri susarsa verisi 3 saniye sonra 0 oluyor, diğerleri çalışmaya devam ediyor.
- LoRa adresi ve kanalı `lora.h` içinde (`LORA_ADDL` 63, `LORA_CHAN` 23). Alıcı modül aynı ayarda, "fixed
  transmission" açık olmalı.
- GPS modülü de diğerleri gibi start/stop ile paket gönderiyorsa `moduller.h` içinde `GPS_NMEA` 0 yapılır.
- Kalan enerji `BATARYA_WH` (1400 Wh) değerinden hesaplanıyor.

## English

The in-car side of the vehicle control system (AKS). It reads the joulemeter (JM), the battery management
system (BMS), the fuel cell and the GPS, and sends everything over LoRa to [AKS_Receiver](../AKS_Receiver)
once a second. No RTOS. The connection table above applies.

- The modules are polled in turn. If one goes silent its values become 0 after 3 seconds, the others go on.
- The LoRa address and channel are in `lora.h` (`LORA_ADDL` 63, `LORA_CHAN` 23). The receiving module needs
  the same settings with "fixed transmission" enabled.
- If your GPS module sends packets with start/stop like the others, set `GPS_NMEA` to 0 in `moduller.h`.
- The remaining energy is calculated from `BATARYA_WH` (1400 Wh).
