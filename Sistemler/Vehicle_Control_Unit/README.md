# Vehicle_Control_Unit

**Türkçe** · [English](#english)

Önceki AKS kartında çalışan araç kontrol ünitesi. Batarya, yakıt pili, joulemetre ve GPS verisini toplar, Nextion ekranda
gösterir, SD karta yazar ve LoRa ile [AKS_Receiver](../AKS_Receiver)'a yollar. Batarya ısınınca röleleri çeker.

| Bağlantı | STM32F103RC |
|---|---|
| BMS / Nextion | USART1, PA10 / PA9, 9600 |
| Yakıt pili / Fuel cell | USART2, PA2 / PA3, 9600 |
| Joulemetre / Joulemeter | USART3, PB10 / PB11, 9600 |
| GPS | UART4, PC10 / PC11, 9600 |
| LoRa (E32) | UART5, PC12 / PD2, 9600 |
| SD kart / SD card | SPI1, PB3 / PB4 / PB5, CS PB6 |
| NTC | PA0, PA1, PC3 |
| Teker sensörleri / Wheel sensors | PC6, PC2 |
| Röleler / Relays | PC8, PC9 |

- 55 °C'de birinci, 70 °C'de iki röle birden çekiyor, 5 °C altında bırakıyor.
- 3 saniye veri gelmeyen modülün değerleri 0 oluyor.
- Kayıt `log.txt` dosyasına yapılıyor. SD kart takılı değilse sistem yine çalışıyor.

## English

Vehicle control unit for the previous AKS board. It collects battery, fuel cell, joulemeter and GPS data, shows it on a Nextion
display, writes it to an SD card and sends it over LoRa to [AKS_Receiver](../AKS_Receiver). It switches the
relays when the battery gets hot. The connection table above applies.

- One relay switches on at 55 °C, both at 70 °C, and they release 5 °C lower.
- Values of a module that is silent for 3 seconds become 0.
- The log goes to `log.txt`. The system keeps running without an SD card.
