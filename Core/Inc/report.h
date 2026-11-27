/**
 * @file    report.h
 * @brief   UART'a gönderilecek metin satırlarının biçimlendirilmesi (HAL bağımsız).
 */
#ifndef REPORT_H
#define REPORT_H

#include <stddef.h>
#include <stdint.h>
#include "sensor_conv.h"
#include "fire_logic.h"

/**
 * Periyodik durum satırı. Örnek:
 * [t=12s] TEMP=25.0C raw=930 | SMOKE=5.0% raw=540 | STATE=NORMAL CNT=T0/S0 FAULT=-
 * @return yazılan karakter sayısı
 */
int Report_FormatStatus(char *buf, size_t len, uint32_t t_s,
                        const SensorData *d, const FireLogic *fl);

/** Olay satırı. Örnek: "[t=8s] EVENT: ALARM (SMOKE)" */
int Report_FormatEvent(char *buf, size_t len, uint32_t t_s, const char *msg,
                       uint8_t src_mask);

#endif /* REPORT_H */
