# AKS_Receiver

**Türkçe** · [English](#english)

Araç kontrol sisteminin pist kenarındaki tarafı. [AKS_Transmitter](../AKS_Transmitter)'dan gelen LoRa
paketini alır, kontrol eder ve USB üzerinden bilgisayara yazar.
[Vehicle_Control_Unit](../Vehicle_Control_Unit) de aynı paketi yolluyor, onunla da çalışır.

| Bağlantı | STM32F446RE (Nucleo) |
|---|---|
| LoRa (E32) | USART1, PA9 / PA10, 9600 |
| Bilgisayar / PC | USART2, ST-Link USB, 115200 |
| LED | PA5 (LD2) |

- LoRa paketi 88 bayt: `$` ile başlar, `#` ile biter, alanlar `*` ile ayrılır. Bozuk paket atılıyor.
- Bilgisayara 98 bayt gidiyor: aynı paket ve sonunda çözülmüş yakıt pili değerleri.
- Her düzgün pakette LD2 yanıp sönüyor.

## English

The trackside half of the vehicle control system. It receives the LoRa packet from
[AKS_Transmitter](../AKS_Transmitter), checks it and writes it to the PC over USB.
[Vehicle_Control_Unit](../Vehicle_Control_Unit) sends the same packet, so it works with that too. The
connection table above applies.

- The LoRa packet is 88 bytes: starts with `$`, ends with `#`, fields are separated by `*`. Broken packets
  are dropped.
- 98 bytes go to the PC: the same packet plus the decoded fuel cell values.
- LD2 toggles on every valid packet.
