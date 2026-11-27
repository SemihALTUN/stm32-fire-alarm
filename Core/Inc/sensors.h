/**
 * @file    sensors.h
 * @brief   Sensör okuma katmanı: gerçek ADC veya simülasyon.
 */
#ifndef SENSORS_H
#define SENSORS_H

#include <stdint.h>
#include <stdbool.h>
#include "sensor_conv.h"

/**
 * @brief Duman ve sıcaklık sensörlerini okuyup değerlendirir.
 * @param step  Ölçüm sırası (simülasyonda senaryo adımı olarak kullanılır)
 * @param out   Sonuç
 * @param sim_button  Simülasyonda bu adımda butona basılmış sayılıyorsa true
 *                    yazılır (gerçek modda her zaman false). NULL olabilir.
 */
void Sensors_Read(uint32_t step, SensorData *out, bool *sim_button);

#endif /* SENSORS_H */
