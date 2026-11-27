/**
 * @file    sensors.c
 * @brief   ADC1 üzerinden sensör okuma (HAL) veya simülasyon.
 *
 * ADC tek kanal / yazılım tetiklemeli modda çalışır. Her okuma öncesi kanal
 * HAL_ADC_ConfigChannel ile seçilir ve ADC_OVERSAMPLE adet örneğin ortalaması
 * alınır (gürültü azaltma). Dönüşüm zaman aşımına uğrarsa ölçüm geçersiz
 * sayılır ve üst katmanda FAULT oluşur.
 */
#include <stddef.h>
#include "sensors.h"
#include "app_config.h"
#include "main.h"

#if SIMULATION
#include "sim_scenario.h"
#endif

#if !SIMULATION
static bool adc_read_channel(uint32_t channel, uint16_t *out)
{
    ADC_ChannelConfTypeDef cfg = {0};
    uint32_t sum = 0u;

    cfg.Channel      = channel;
    cfg.Rank         = 1u;
    cfg.SamplingTime = ADC_SAMPLETIME_480CYCLES;   /* yüksek empedanslı sensörler için uzun örnekleme */

    if (HAL_ADC_ConfigChannel(&hadc1, &cfg) != HAL_OK)
    {
        *out = 0u;
        return false;
    }

    for (uint32_t i = 0u; i < ADC_OVERSAMPLE; i++)
    {
        if (HAL_ADC_Start(&hadc1) != HAL_OK)
        {
            *out = 0u;
            return false;
        }
        if (HAL_ADC_PollForConversion(&hadc1, ADC_TIMEOUT_MS) != HAL_OK)
        {
            (void)HAL_ADC_Stop(&hadc1);
            *out = 0u;
            return false;
        }
        sum += HAL_ADC_GetValue(&hadc1);
        (void)HAL_ADC_Stop(&hadc1);
    }

    *out = (uint16_t)(sum / ADC_OVERSAMPLE);
    return true;
}
#endif

void Sensors_Read(uint32_t step, SensorData *out, bool *sim_button)
{
    uint16_t temp_raw  = 0u;
    uint16_t smoke_raw = 0u;
    bool     temp_ok;
    bool     smoke_ok;

#if SIMULATION
    const SimStep *s = Sim_GetStep(step);
    temp_raw  = SensorConv_MvToRaw(s->temp_mv);
    smoke_raw = SensorConv_MvToRaw(s->smoke_mv);
    temp_ok   = true;
    smoke_ok  = true;
    if (sim_button != NULL) { *sim_button = s->button; }
#else
    (void)step;
    temp_ok  = adc_read_channel(TEMP_ADC_CHANNEL,  &temp_raw);
    smoke_ok = adc_read_channel(SMOKE_ADC_CHANNEL, &smoke_raw);
    if (sim_button != NULL) { *sim_button = false; }
#endif

    SensorConv_Process(temp_raw, temp_ok, smoke_raw, smoke_ok, out);
}
