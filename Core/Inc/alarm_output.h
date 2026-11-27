/**
 * @file    alarm_output.h
 * @brief   LED ve buzzer çıkışlarının sistem durumuna göre sürülmesi.
 */
#ifndef ALARM_OUTPUT_H
#define ALARM_OUTPUT_H

#include <stdint.h>
#include "fire_logic.h"

/**
 * NORMAL : LED kapalı, buzzer kapalı
 * ALARM  : LED sürekli yanık, buzzer açık
 * FAULT  : LED 1 Hz yanıp söner (her ölçümde toggle), buzzer kapalı
 */
void AlarmOutput_Apply(SysState state, uint32_t tick_s);

#endif /* ALARM_OUTPUT_H */
