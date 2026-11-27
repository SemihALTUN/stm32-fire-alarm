/**
 * @file    sensor_conv.c
 * @brief   ADC ham değer -> fiziksel değer dönüşümü ve sensör arıza tespiti.
 */
#include "sensor_conv.h"
#include "app_config.h"

uint16_t SensorConv_RawToMv(uint16_t raw)
{
    if (raw > ADC_MAX_RAW) { raw = ADC_MAX_RAW; }
    /* Yuvarlamalı tamsayı bölme */
    return (uint16_t)(((uint32_t)raw * ADC_VREF_MV + (ADC_MAX_RAW / 2u)) / ADC_MAX_RAW);
}

uint16_t SensorConv_MvToRaw(uint16_t mv)
{
    if (mv > ADC_VREF_MV) { mv = ADC_VREF_MV; }
    return (uint16_t)(((uint32_t)mv * ADC_MAX_RAW + (ADC_VREF_MV / 2u)) / ADC_VREF_MV);
}

static void process_temp(uint16_t raw, bool adc_ok, SensorData *out)
{
    out->temp_raw = raw;
    out->temp_mv  = SensorConv_RawToMv(raw);

    if (!adc_ok ||
        (out->temp_mv < TEMP_VALID_MIN_MV) ||
        (out->temp_mv > TEMP_VALID_MAX_MV))
    {
        out->temp_ok = false;
        out->temp_dC = 0;
        return;
    }

    out->temp_ok = true;
    /* 10 mV/°C  ->  1 mV = 0.1 °C */
    out->temp_dC = (int16_t)((int32_t)out->temp_mv - TEMP_OFFSET_MV);
}

static void process_smoke(uint16_t raw, bool adc_ok, SensorData *out)
{
    out->smoke_raw = raw;
    out->smoke_mv  = SensorConv_RawToMv(raw);

    if (!adc_ok ||
        (out->smoke_mv < SMOKE_VALID_MIN_MV) ||
        (out->smoke_mv > SMOKE_VALID_MAX_MV))
    {
        out->smoke_ok   = false;
        out->smoke_dPct = 0;
        return;
    }

    out->smoke_ok = true;

    uint32_t mv = out->smoke_mv;
    if (mv < SMOKE_ZERO_MV) { mv = SMOKE_ZERO_MV; }   /* tolerans bandı -> %0   */
    if (mv > SMOKE_FULL_MV) { mv = SMOKE_FULL_MV; }   /* tolerans bandı -> %100 */

    out->smoke_dPct = (uint16_t)(((mv - SMOKE_ZERO_MV) * 1000u + (SMOKE_FULL_MV - SMOKE_ZERO_MV) / 2u)
                                 / (SMOKE_FULL_MV - SMOKE_ZERO_MV));
}

void SensorConv_Process(uint16_t temp_raw, bool temp_adc_ok,
                        uint16_t smoke_raw, bool smoke_adc_ok,
                        SensorData *out)
{
    process_temp(temp_raw, temp_adc_ok, out);
    process_smoke(smoke_raw, smoke_adc_ok, out);
}
