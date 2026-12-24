# AKS_GSM

**Türkçe** · [English](#english)

Yeni AKS kartının kodu, FreeRTOS ile. Modülleri RS-485'ten okur, SD karta kaydeder ve SIM800C ile
[telemetri sunucusuna](https://github.com/k4chinas/Tez_Projesi) yollar.

| Bağlantı | STM32F413VG |
|---|---|
| JM, BMS, yakıt pili / fuel cell (RS-485) | UART7, UART8, UART9, 115200; yön / direction PD7, PD10, PE9 |
| GPS (NEO-6M) | UART4, PD1 / PD0, 9600 |
| SIM800C | PA9, PA10, PWRKEY PB2, 19200 |
| SD kart / SD card | SPI5, PE12 / PE13 / PE14, CS PE15 |
| Teker sensörleri / Wheel sensors | PB9, PA15 |
| NTC | PC4, PC5, PB1 |
| Analog girişler / Analog inputs | PA0-PA3, PC0-PC3 |
| Röleler / Relays | PD11, PD12, PD13 |

| Task | Görevi | What it does |
|---|---|---|
| `modulTask` | JM, BMS ve yakıt pilini sırayla sorar | Polls JM, BMS and fuel cell in turn |
| `gpsTask` | NMEA satırlarını çözer | Parses the NMEA sentences |
| `sensorTask` | 100 ms'de bir NTC, analog girişler ve teker hızı | NTCs, analog inputs and wheel speed every 100 ms |
| `gsmTask` | SIM800C'yi ağa bağlar, saniyede bir JSON yollar | Connects the SIM800C, sends JSON once a second |
| `sdTask` | Saniyede bir `LOG.CSV` dosyasına satır ekler | Adds a line to `LOG.CSV` once a second |

**Çalıştırmadan önce** `main.c` başında `SERVER_IP`, `SERVER_PORT` ve `APN` değiştirilmeli.

- RS-485 kanallarının sırası `moduller.c` başındaki tabloda.
- Kartta iki kristalin yeri karışık olduğu için işlemci dahili osilatörle (HSI) 100 MHz'de çalışıyor.
- SIM800C'nin TX ve RX hatları kartta çapraz değil. Kod bu haliyle çalışacak şekilde yazıldı, hatlar
  düzeltilirse `gsm_uart.h` içindeki `GSM_HAT_CAPRAZ` 1 yapılır.
- Röleler kapalı başlıyor. `sensor.h` içindeki `ROLE_KORUMA` 1 yapılırsa batarya ısınınca çekiyorlar.
- RS-485 kanal 4 ve 5, Nextion, CAN ve butonlar henüz kullanılmıyor.

## English

Firmware of the new vehicle control board, with FreeRTOS. It reads the modules over RS-485, logs to an SD
card and sends the data to the [telemetry server](https://github.com/k4chinas/Tez_Projesi) through a
SIM800C. The connection and task tables above apply.

**Before running,** change `SERVER_IP`, `SERVER_PORT` and `APN` at the top of `main.c`.

- The order of the RS-485 channels is in the table at the top of `moduller.c`.
- The two crystals are swapped on the board, so the MCU runs at 100 MHz from its internal oscillator (HSI).
- The TX and RX lines of the SIM800C are not crossed on the board. The code works around it. If the lines
  get fixed, set `GSM_HAT_CAPRAZ` to 1 in `gsm_uart.h`.
- The relays start off. With `ROLE_KORUMA` set to 1 in `sensor.h` they switch on when the battery gets hot.
- RS-485 channels 4 and 5, Nextion, CAN and the buttons are not used yet.
