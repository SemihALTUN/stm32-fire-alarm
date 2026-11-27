/**
 * @file    app_config.h
 * @brief   Uygulama genelindeki sabitler: eşikler, sensör modeli, zamanlama.
 *
 * Bu dosya HAL'e bağımlı DEĞİLDİR; hem STM32 üzerinde hem de PC'deki
 * birim testlerinde aynı değerler kullanılır.
 *
 * Tüm ölçümler sabit noktalı (fixed-point) tutulur:
 *   - Sıcaklık : 0.1 °C  (ör. 573  -> 57.3 °C)
 *   - Duman    : 0.1 %   (ör. 300  -> 30.0 %)
 * Böylece MCU üzerinde float ve printf-float ihtiyacı ortadan kalkar.
 */
#ifndef APP_CONFIG_H
#define APP_CONFIG_H

/* ---------------- Çalışma modu ---------------- */
/* 1: Sensör verileri yazılımsal senaryodan üretilir (donanım gerekmez).
 * 0: Gerçek ADC kanalları okunur.                                         */
#ifndef SIMULATION
#define SIMULATION              1
#endif

/* ---------------- ADC ---------------- */
#define ADC_VREF_MV             3300u   /* VDDA = 3.3 V                     */
#define ADC_MAX_RAW             4095u   /* 12-bit                           */
#define ADC_OVERSAMPLE          8u      /* Kanal başına ortalama örnek sayısı */
#define ADC_TIMEOUT_MS          10u     /* Dönüşüm zaman aşımı              */

/* ---------------- Sıcaklık sensörü (TMP36 tipi analog) ----------------
 * Vout = 500 mV + 10 mV/°C   ->  T[0.1 °C] = Vout[mV] - 500
 * Geçerli aralık: -40 °C (100 mV) ... +125 °C (1750 mV)
 * 100 mV altı  -> kablo kopuk (giriş pull-down ile 0 V'a çekilir)
 * 1800 mV üstü -> VCC'ye kısa devre / geçersiz veri                       */
#define TEMP_OFFSET_MV          500
#define TEMP_VALID_MIN_MV       100u
#define TEMP_VALID_MAX_MV       1800u

/* ---------------- Duman sensörü ("live-zero" analog çıkış) ------------
 * 300 mV = %0 duman, 3000 mV = %100 duman.
 * Sıfır noktasının 0 V olmaması sayesinde kopukluk (0 V) ile "temiz hava"
 * birbirinden ayrılabilir (endüstrideki 4-20 mA mantığının gerilim karşılığı).
 * 250 mV altı  -> kablo kopuk
 * 3050 mV üstü -> kısa devre / geçersiz veri                              */
#define SMOKE_ZERO_MV           300u
#define SMOKE_FULL_MV           3000u
#define SMOKE_VALID_MIN_MV      250u
#define SMOKE_VALID_MAX_MV      3050u

/* ---------------- Alarm eşikleri ---------------- */
#define TEMP_ALARM_DC           570     /* 57.0 °C (EN 54-5 A1 sınıfı ısı dedektörü aralığı 54-65 °C) */
#define SMOKE_ALARM_DPCT        300u    /* 30.0 %                               */
#define ALARM_CONFIRM_COUNT     3u      /* Art arda kaç ölçümde aşılırsa alarm  */

/* ---------------- Zamanlama ---------------- */
#define SAMPLE_PERIOD_MS        1000u   /* TIM2 periyodu (bilgi amaçlı)         */
#define BUTTON_DEBOUNCE_MS      200u    /* Buton titreşim filtresi              */

#endif /* APP_CONFIG_H */
