# Yangın Algılama ve Alarm Kontrol Sistemi – STM32

[![tests](https://github.com/SemihALTUN/stm32-fire-alarm/actions/workflows/tests.yml/badge.svg)](https://github.com/SemihALTUN/stm32-fire-alarm/actions/workflows/tests.yml)
[![Canlı Simülatör](https://img.shields.io/badge/Canl%C4%B1%20Sim%C3%BClat%C3%B6r-taray%C4%B1c%C4%B1da%20dene-2ea043)](https://semihaltun.github.io/stm32-fire-alarm/)
![MCU](https://img.shields.io/badge/MCU-STM32F401RE-03234B)
![Dil](https://img.shields.io/badge/dil-C-555)

Bu proje Eleks Elektrik Elektronik "Gömülü Yazılım Mühendisi" teknik değerlendirmesi için hazırlandı.
STM32 üzerinde analog duman ve sıcaklık sensörlerini okuyup sistemin **NORMAL / ALARM / FAULT** durumunu belirleyen C yazılımıdır.

- **Hedef:** NUCLEO-F401RE (STM32F401RE, Cortex-M4, 84 MHz)
- **Kütüphane:** STM32 HAL
- **Donanım olmadan çalıştırma:** `SIMULATION` modu ile karta yüklenebilir. Ayrıca karar mantığı PC'de birim testleri ve simülasyonla doğrulanır.

---

## 🚀 Hızlı Başlangıç: Nasıl test edilir?

Sistemi üç farklı şekilde deneyebilirsiniz. İlk ikisi donanım gerektirmez.

### 1) Tarayıcıda canlı simülatör (kurulum yok)

👉 **https://semihaltun.github.io/stm32-fire-alarm/**

Sıcaklık ve duman değerlerini kaydırıcılarla değiştirin, sensör kablosunu "koparın", reset butonuna basın. LED, buzzer, art arda aşım sayacı ve UART çıktısı anlık olarak güncellenir. Simülatör, firmware'deki `fire_logic.c`, `sensor_conv.c` ve `report.c` dosyalarının JavaScript'e birebir aktarılmış hâlidir. Hazır senaryo çalıştırıldığında çıktısı C simülasyonuyla satır satır aynıdır.

<details>
<summary><b>Denenecek örnek adımlar</b></summary>

| Adım | Beklenen sonuç |
|---|---|
| Dumanı %40'a çekip 1 sn sonra geri %5'e alın | Sayaç 1 olur, sonra sıfırlanır. **Alarm oluşmaz** (yanlış alarm önleme) |
| Dumanı %40'ta 3 sn tutun | 3. ölçümde **ALARM**, LED yanar, buzzer çalar |
| Duman yüksekken **Reset**'e basın | `RESET REJECTED`: sistem alarmda kalır |
| Dumanı %5'e indirin | Alarm **kilitli kalır** |
| **Reset**'e basın | `RESET OK -> NORMAL` |
| Sıcaklık için **Kablo kopuk**'u seçin | **FAULT**, LED yanıp söner, buzzer kapalı |
| Duman kablosu kopukken sıcaklığı 60 °C'ye çekin | 3 ölçüm sonra **ALARM** (alarm, arızadan önceliklidir) |

</details>

### 2) PC'de birim testleri ve simülasyon (gcc + make)

```bash
git clone https://github.com/SemihALTUN/stm32-fire-alarm.git
cd stm32-fire-alarm/test
make test     # 18 test senaryosu, 56 kontrol
make sim      # firmware ile aynı mantık, aynı UART çıktısı
```

Testler her push'ta GitHub Actions üzerinde otomatik olarak çalışır (yukarıdaki **tests** rozeti).

<details>
<summary><b><code>make test</code> beklenen çıktısı</b></summary>

```
Fire logic unit tests
- conversion_temperature
- conversion_smoke
- open_and_short_are_invalid
- adc_timeout_is_invalid
- two_exceed_no_alarm
- three_consecutive_alarm
- interrupted_sequence_resets_counter
- temperature_alarm
- threshold_boundary
- alarm_latched_without_button
- reset_rejected_while_condition_active
- reset_accepted_after_condition_clears
- reset_ignored_when_no_alarm
- fault_and_recovery
- invalid_reading_breaks_alarm_count
- alarm_has_priority_over_fault
- reset_goes_to_fault_if_sensor_still_broken
- report_format

56 checks, 0 failed
```
</details>

<details>
<summary><b><code>make sim</code> beklenen çıktısından bir bölüm</b></summary>

```
# Tek seferlik duman sıçraması (alarm OLMAMALI)
[t=3s] TEMP=25.0C raw=931 | SMOKE=40.0% raw=1712 | STATE=NORMAL CNT=T0/S1 FAULT=-

# Duman eşiği aşıldı (3/3) -> ALARM
[t=7s] EVENT: ALARM (SMOKE)
[t=7s] TEMP=25.0C raw=931 | SMOKE=45.0% raw=1880 | STATE=ALARM CNT=T0/S3 FAULT=-

# Butona basıldı, duman devam ediyor -> reset REDDEDİLİR
[t=8s] EVENT: RESET REJECTED - alarm condition still active

# Sıcaklık sensörü kablosu koptu -> FAULT
[t=12s] EVENT: FAULT (TEMP)
[t=12s] TEMP=ERR raw=0 | SMOKE=5.0% raw=540 | STATE=FAULT CNT=T0/S0 FAULT=TEMP
```
Tam çıktı: [`docs/sim_output.txt`](docs/sim_output.txt)
</details>

### 3) NUCLEO-F401RE kartında

Projeyi STM32CubeIDE ile içe aktarıp karta yükleyin ve seri terminali **115200 8N1** ayarıyla açın. `app_config.h` içinde `SIMULATION 1` iken sensör bağlamadan senaryo çalışır, karttaki mavi buton (B1) reset butonu olarak kullanılır. Ayrıntılar [6. bölümde](#6-derleme-ve-çalıştırma).

---

## 1. Gereksinim karşılama tablosu

| Gereksinim | Karşılandığı yer |
|---|---|
| Analog verilerin ADC ile okunması | `sensors.c`: ADC1 IN0/IN1, 8 örnek ortalama |
| 1 sn'de bir güncelleme (Timer) | TIM2 1 Hz kesmesi, `main.c` |
| Eşik değerlendirmesi | `fire_logic.c`, eşikler `app_config.h` |
| Normal / Alarm / Fault durumları | `fire_logic.c` durum makinesi |
| Art arda 3 ölçüm kuralı | `ALARM_CONFIRM_COUNT = 3`, sensör başına ayrı sayaç |
| LED ve buzzer (GPIO) | `alarm_output.c`: PA5, PB0 |
| Kopukluk ve geçersiz veri → Fault | `sensor_conv.c`: aralık dışı gerilim, ADC zaman aşımı |
| UART ile veri ve durum gönderimi | `report.c` + USART2 115200 8N1 |
| Buton ile reset, koşul sürerse alarmda kalma | `FireLogic_Reset()`, PC13 EXTI + debounce |

---

## 2. Mimari

```
Core/
├── Inc/ , Src/
│   ├── main.c               Başlatma, ana döngü, HAL callback'leri, çevre birimi init
│   ├── stm32f4xx_it.c       ISR'lar (yalnızca HAL işleyicisini çağırır)
│   ├── stm32f4xx_hal_msp.c  Pin, saat ve NVIC ayarları
│   ├── sensors.c            ADC okuma veya simülasyon            (HAL)
│   ├── alarm_output.c       LED / buzzer sürme                   (HAL)
│   ├── sensor_conv.c        ham ADC -> °C / %, geçerlilik         (saf C)
│   ├── fire_logic.c         durum makinesi                        (saf C)
│   ├── report.c             UART metin biçimi                     (saf C)
│   ├── sim_scenario.c       test senaryosu                        (saf C)
│   └── app_config.h         eşikler ve sabitler
test/
├── test_fire_logic.c        birim testleri (PC, gcc)
├── sim_host.c               firmware döngüsünün PC simülasyonu
└── Makefile
docs/sim_output.txt          örnek simülasyon çıktısı
```

**Tasarım ilkeleri**
- **Donanım soyutlama:** Karar mantığı (`fire_logic`, `sensor_conv`, `report`) HAL'e bağımlı değildir. Bu sayede PC'de test edilebilir ve başka bir MCU'ya taşınabilir.
- **ISR'lar kısa tutulur:** TIM2 ve EXTI kesmeleri yalnızca `volatile` bir bayrak kaldırır. ADC okuma, UART gönderimi gibi işler ana döngüde yapılır.
- **Float kullanılmaz:** Değerler 0.1 çözünürlükle tamsayı olarak tutulur (`temp_dC`, `smoke_dPct`). FPU ve `printf` float desteğine ihtiyaç kalmaz, kod boyutu küçülür.

### Çalışma akışı

```mermaid
sequenceDiagram
    participant TIM2 as TIM2 ISR (1 Hz)
    participant EXTI as EXTI ISR (PC13)
    participant Main as Ana döngü
    TIM2->>Main: g_sample_flag = 1
    Main->>Main: Sensors_Read (ADC x2, 8 örnek ort.)
    Main->>Main: FireLogic_Update
    Main->>Main: AlarmOutput_Apply (LED/Buzzer)
    Main->>Main: UART rapor + olay satırı
    EXTI->>Main: debounce (200 ms) -> g_button_flag = 1
    Main->>Main: FireLogic_Reset -> UART bildirim
```

---

## 3. Durum makinesi

```mermaid
stateDiagram-v2
    [*] --> NORMAL
    NORMAL --> ALARM : eşik art arda 3 ölçüm aşıldı
    FAULT  --> ALARM : sağlam sensör eşiği 3 kez aştı
    NORMAL --> FAULT : sensör kopuk / geçersiz
    FAULT  --> NORMAL : tüm sensörler tekrar geçerli
    ALARM  --> ALARM : buton + koşul sürüyor (reset reddedilir)
    ALARM  --> NORMAL : buton + koşul yok + sensörler sağlam
    ALARM  --> FAULT : buton + koşul yok + sensör arızalı
```

**Kurallar**
1. **Yanlış alarm önleme:** Her sensörün kendi sayacı vardır. Eşik art arda 3 ölçümde (3 sn) aşılırsa alarm oluşur. Araya tek bir normal ölçüm girerse sayaç sıfırlanır.
2. **Kilitli (latched) alarm:** Koşul ortadan kalksa bile alarm, butona basılana kadar sürer. Yangın panellerinde olayın operatör tarafından onaylanması beklenir.
3. **Reset:** Butona basıldığında son ölçüm dikkate alınır. Eşik hâlâ aşılıyorsa reset reddedilir ve sistem ALARM'da kalır. Kabul edilirse sayaçlar sıfırlanır ve yeni bir alarm için yine 3 ölçüm gerekir.
4. **Öncelik ALARM > FAULT > NORMAL:** Bir sensör arızalıyken diğeri yangın algılarsa alarm verilir, çünkü yangını kaçırmak arızayı geç bildirmekten daha tehlikelidir. Arıza bilgisi alarm sırasında da UART'ta `FAULT=` alanında raporlanmaya devam eder.
5. **FAULT kilitli değildir:** Sensör tekrar geçerli veri verdiğinde sistem kendiliğinden NORMAL'e döner. Geçersiz ölçüm alarm sayacına katkı yapmaz ve sayacı sıfırlar.

| Durum | LED (PA5) | Buzzer (PB0) |
|---|---|---|
| NORMAL | Kapalı | Kapalı |
| ALARM | Sürekli yanık | Açık |
| FAULT | 1 sn aralıkla yanıp söner | Kapalı |

---

## 4. Sensör modeli, eşikler ve arıza tespiti

| | Sıcaklık (**PA1 / IN1**) | Duman (**PA0 / IN0**) |
|---|---|---|
| Sensör modeli | TMP36 tipi: 500 mV + 10 mV/°C | "Live-zero" analog çıkış: 300 mV = %0, 3000 mV = %100 |
| Dönüşüm | `T[0.1 °C] = mV − 500` | `% = (mV − 300) / 2700 × 100` |
| Geçerli aralık | 100 – 1800 mV (−40 … +130 °C) | 250 – 3050 mV |
| **Alarm eşiği** | **≥ 57.0 °C** | **≥ %30.0** |
| Kopukluk | < 100 mV | < 250 mV |
| Kısa devre / geçersiz | > 1800 mV | > 3050 mV |

**Eşiklerin gerekçesi**
- **57 °C:** EN 54-5 A1 sınıfı sabit sıcaklık dedektörlerinin tetikleme aralığı 54–65 °C'dir. 57 °C bu aralıkta yer alır.
- **%30 duman:** Simüle edilmiş ölçekte seçilmiş örnek bir değerdir. Gerçek üründe sensörün kalibrasyon eğrisine göre belirlenmelidir. Tüm eşikler `app_config.h` dosyasından değiştirilebilir.

**Arıza tespiti nasıl çalışır?**
- Her iki sensör girişinde, sensör ile pin arasında yüksek değerli bir **pull-down direnci** (ör. 100 kΩ) olduğu varsayılır. Kablo koptuğunda pin 0 V'a çekilir ve geçerli aralığın altına düşer.
- Sıfır noktası 0 V'ta olmayan sensörler seçildi (TMP36'da −40 °C = 100 mV, duman sensöründe %0 = 300 mV). Böylece "kopuk kablo" ile "çok düşük ama geçerli ölçüm" birbirinden ayrılabilir. Bu, endüstrideki 4–20 mA mantığının gerilim karşılığıdır.
- VCC'ye kısa devre ya da aralık dışı değer → geçersiz veri.
- ADC dönüşümü zaman aşımına uğrarsa (`HAL_ADC_PollForConversion` hata dönerse) ölçüm geçersiz sayılır.

---

## 5. Çevre birimi konfigürasyonu (STM32CubeMX)

| Birim | Ayar |
|---|---|
| **RCC** | HSI 16 MHz → PLL (M=16, N=336, P=4) → SYSCLK 84 MHz. APB1 = 42 MHz, APB2 = 84 MHz |
| **ADC1** | 12-bit, PCLK2/4 (21 MHz), scan kapalı, tek dönüşüm, yazılım tetikleme, örnekleme 480 çevrim. IN0 (PA0), IN1 (PA1) |
| **TIM2** | Dahili saat 84 MHz, PSC = 8399, ARR = 9999 → 1 Hz. Update kesmesi açık, NVIC önceliği 1 |
| **USART2** | 115200, 8N1, asenkron, PA2 (TX) / PA3 (RX), AF7. ST-Link sanal COM portu |
| **GPIO** | PA5 çıkış PP (LED), PB0 çıkış PP (buzzer), PC13 EXTI düşen kenar (buton). EXTI15_10 önceliği 2 |
| **SYS** | Debug: Serial Wire, timebase: SysTick |

**Pin yerleşimi (STM32CubeMX)**

![Pinout](docs/images/pinout.png)

**Saat ağacı – SYSCLK 84 MHz**

![Clock](docs/images/clock.png)

**TIM2 – 1 Hz örnekleme zamanlayıcısı**

![TIM2](docs/images/tim2.png)

**NVIC – TIM2 ve EXTI15_10 kesmeleri**

![NVIC](docs/images/nvic.png)

ADC'de scan/DMA yerine her okumada kanal değiştirilerek polling yapılır. 1 Hz örnekleme için bu yöntem yeterli ve deterministiktir. Örnekleme hızı artarsa scan + DMA'ya geçmek daha uygun olur (bkz. Geliştirmeler).

---

## 6. Derleme ve çalıştırma

### a) STM32CubeIDE (firmware)
Repo, STM32CubeMX 6.19 ile oluşturulmuş ve STM32CubeIDE 2.3 ile derlenmiş tam bir projedir (`stm32-fire-alarm.ioc` dahil).
1. CubeIDE'de *File → STM32 Project Create/Import → Import STM32 Project → STM32CubeMX/STM32CubeIDE Project* ile repo klasörünü içe aktarın.
2. `test/` klasörü yalnızca PC testleri içindir ve firmware derlemesinden hariç tutulmuştur (*Resource Configurations → Exclude from Build*).
3. Derleyip karta yükleyin (Debug yapılandırması: 0 hata, 0 uyarı, yaklaşık 19 KB Flash). Seri terminali (PuTTY, Tera Term ya da CubeIDE Serial Console) **115200 8N1** ayarıyla açın.

![Build](docs/images/build.png)

> Not: `.ioc` dosyasından kod yeniden üretilirse `main.c`, `stm32f4xx_it.c` ve `stm32f4xx_hal_msp.c` dosyalarının bu repodaki hâlleri korunmalıdır.

`app_config.h` içinde:
- `SIMULATION 1` → sensör gerekmez, senaryo karta gömülü çalışır (karttaki B1 butonu da çalışır).
- `SIMULATION 0` → PA0 ve PA1'deki gerçek analog sensörler okunur.

### b) PC'de test ve simülasyon (donanım gerekmez)
```bash
cd test
make test   # 18 test senaryosu, 56 kontrol
make sim    # firmware ile aynı mantık ve aynı UART çıktısı
```

---

## 7. UART çıktı biçimi

```
[t=7s] EVENT: ALARM (SMOKE)
[t=7s] TEMP=25.0C raw=931 | SMOKE=45.0% raw=1880 | STATE=ALARM CNT=T0/S3 FAULT=-
[t=8s] EVENT: RESET REJECTED - alarm condition still active
[t=12s] EVENT: FAULT (TEMP)
[t=12s] TEMP=ERR raw=0 | SMOKE=5.0% raw=540 | STATE=FAULT CNT=T0/S0 FAULT=TEMP
```
- Her saniye bir **durum satırı** gönderilir: ölçülen değer, ham ADC değeri, durum, art arda aşım sayaçları (T = sıcaklık, S = duman) ve arızalı sensör.
- Durum değiştiğinde ve buton işlendiğinde ek olarak bir **olay satırı** gönderilir.

Senaryonun tamamı: [`docs/sim_output.txt`](docs/sim_output.txt). Senaryoda şunlar test edilir: tek seferlik sıçramanın alarm üretmemesi, 3 ölçümde alarm, koşul sürerken reset'in reddi, kilitli alarm, kablo kopukluğu, kısa devre ve bir sensör arızalıyken alarm önceliği.

---

## 8. Varsayımlar ve olası geliştirmeler

**Varsayımlar**
- Sensör çıkışları 0–3.3 V aralığındadır ve gerekirse gerilim bölücü ve RC filtre ile şartlandırılmıştır.
- Buzzer aktif tiptedir ve PB0'dan bir NPN transistör üzerinden sürülür.
- Buton aktif LOW'dur (Nucleo B1, kart üzerinde pull-up mevcut).

**Olası geliştirmeler**
- **Watchdog (IWDG):** Yazılım kilitlenmesine karşı. Güvenlik sistemlerinde zorunlu kabul edilir.
- **ADC scan + DMA** ve donanım oversampling ile CPU yükünü azaltmak.
- **Takılı sensör (stuck-at) tespiti:** Değer uzun süre hiç değişmiyorsa arıza saymak.
- **UART'ı DMA veya kesme ile göndermek:** Bloklayan `HAL_UART_Transmit` 1 Hz için yeterlidir, ancak daha yoğun trafikte ana döngüyü bekletir.
- **Bekleme sırasında `__WFI()` ile düşük güç modu.**
- **Eşiklerin UART komutlarıyla değiştirilip Flash'a kaydedilmesi.**
- **Sıcaklık artış hızı (rate-of-rise) algılama:** EN 54-5 R sınıfı dedektörlerdeki gibi.
