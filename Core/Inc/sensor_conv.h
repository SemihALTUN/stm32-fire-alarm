/**
 * @file    sensor_conv.h
 * @brief   Ham ADC değerlerinin fiziksel değere çevrilmesi ve geçerlilik kontrolü.
 *          HAL bağımsızdır (PC'de test edilebilir).
 */
#ifndef SENSOR_CONV_H
#define SENSOR_CONV_H

#include <stdint.h>
#include <stdbool.h>

typedef struct
{
    uint16_t temp_raw;      /* Ham ADC (0..4095)                 */
    uint16_t smoke_raw;
    uint16_t temp_mv;       /* Pin gerilimi (mV)                 */
    uint16_t smoke_mv;
    int16_t  temp_dC;       /* Sıcaklık, 0.1 °C                  */
    uint16_t smoke_dPct;    /* Duman, 0.1 %                      */
    bool     temp_ok;       /* false -> kopukluk/geçersiz veri   */
    bool     smoke_ok;
} SensorData;

/** Ham ADC değerini mV'a çevirir. */
uint16_t SensorConv_RawToMv(uint16_t raw);

/** mV değerini ham ADC değerine çevirir (simülasyon için). */
uint16_t SensorConv_MvToRaw(uint16_t mv);

/**
 * @brief Ham ölçümleri değerlendirip SensorData yapısını doldurur.
 * @param temp_adc_ok  ADC dönüşümü başarılı mı (zaman aşımı vb. -> false)
 * @param smoke_adc_ok ADC dönüşümü başarılı mı
 */
void SensorConv_Process(uint16_t temp_raw, bool temp_adc_ok,
                        uint16_t smoke_raw, bool smoke_adc_ok,
                        SensorData *out);

#endif /* SENSOR_CONV_H */
