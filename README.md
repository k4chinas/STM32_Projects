# STM32 Projects

**Türkçe** · [English](#english)

Shell Eco-marathon için hazırlanan yakıt pilli aracın STM32 kodları. `Sistemler` klasöründe araçta çalışan
kartların kodları, `Moduller` klasöründe sensör ve modüllerin tek başına denendiği projeler var.
Bağlantı pinleri ve ayarlar her projenin kendi README dosyasında.

### Sistemler / Systems

| Proje | Kart | Ne yapıyor | What it does |
|---|---|---|---|
| [AKS_Transmitter](Sistemler/AKS_Transmitter) | STM32F103RC | Araçtaki verileri toplar, LoRa ile yollar | Collects the car data and sends it over LoRa |
| [AKS_Receiver](Sistemler/AKS_Receiver) | STM32F446RE (Nucleo) | LoRa paketini alır, bilgisayara yazar | Receives the LoRa packet and writes it to the PC |
| [AKS_GSM](Sistemler/AKS_GSM) | STM32F413VG | Yeni AKS kartı: RS-485, SD kart, GSM (FreeRTOS) | New control board: RS-485, SD card, GSM (FreeRTOS) |
| [Vehicle_Control_Unit](Sistemler/Vehicle_Control_Unit) | STM32F103RC | Nextion ekranlı ve SD kartlı araç kontrol ünitesi | Vehicle control unit with Nextion display and SD card |
| [MCU_RTOS](Sistemler/MCU_RTOS) | STM32F446RE | BLDC motor sürücü, six-step (FreeRTOS) | BLDC motor driver, six-step (FreeRTOS) |
| [MCU_PI_FOC](Sistemler/MCU_PI_FOC) | STM32F446RE | Aynı motor için FOC ve adaptif hız PI | FOC with adaptive speed PI for the same motor |

### Modüller / Modules

| Proje | Kart | Ne yapıyor | What it does |
|---|---|---|---|
| [GPS-NEO8M](Moduller/GPS-NEO8M) | STM32F407VG | GPS, UART + DMA | GPS, UART + DMA |
| [SIM800C-0](Moduller/SIM800C-0) | STM32F407VG | GPS ve IMU verisini GSM ile sunucuya yollar | Sends GPS and IMU data to a server over GSM |
| [MPU9250](Moduller/MPU9250) | STM32F407VG | İvme, jiroskop, sıcaklık (I2C) | Accelerometer, gyroscope, temperature (I2C) |
| [MPU-6050](Moduller/MPU-6050) | STM32F407VG | İvme, jiroskop, roll / pitch açısı (I2C) | Accelerometer, gyroscope, roll / pitch (I2C) |
| [GY-271](Moduller/GY-271) | STM32F407VG | QMC5883L pusula (I2C) | QMC5883L compass (I2C) |
| [GY-63](Moduller/GY-63) | STM32F407VG | MS5611 basınç ve yükseklik (SPI) | MS5611 pressure and altitude (SPI) |

## Nasıl açılır

1. Depoyu indirin (*Code > Download ZIP*) ve bir klasöre çıkarın.
2. STM32CubeIDE'de *File > Import > General > Existing Projects into Workspace* ile bu klasörü seçin.
   Projeler listede çıkar, istediğinizi işaretleyin.
3. Projenin README dosyasındaki ayarları kendi kartınıza göre değiştirin, sonra *Build*.
4. ST-Link'i takıp *Run* deyin. İlk seferde CubeIDE çalıştırma ayarını kendisi oluşturur.

Telemetri sunucusu, MATLAB ve sürüş stratejisi kodları ayrı depoda:
[Tez_Projesi](https://github.com/k4chinas/Tez_Projesi).

## English

STM32 firmware of a fuel cell car built for the Shell Eco-marathon. `Sistemler` (systems) holds the code of
the boards in the car, `Moduller` (modules) holds small projects for trying single sensors and modules.
The project tables above are in both languages. Pins and settings are in the README of each project.

**How to open**

1. Download the repository (*Code > Download ZIP*) and extract it.
2. In STM32CubeIDE choose *File > Import > General > Existing Projects into Workspace* and select the folder.
   Tick the projects you want.
3. Change the settings listed in the README of the project to match your board, then *Build*.
4. Connect an ST-Link and press *Run*. CubeIDE creates the run configuration the first time.

The code comments are in Turkish. The telemetry server, MATLAB and driving strategy code is in a separate
repository: [Tez_Projesi](https://github.com/k4chinas/Tez_Projesi).
