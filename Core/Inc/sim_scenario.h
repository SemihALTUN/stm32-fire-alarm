/**
 * @file    sim_scenario.h
 * @brief   Donanım olmadan test için sensör senaryosu (HAL bağımsız).
 *          Hem STM32'de (SIMULATION=1) hem de PC'deki sim_host'ta kullanılır.
 */
#ifndef SIM_SCENARIO_H
#define SIM_SCENARIO_H

#include <stdint.h>
#include <stdbool.h>

typedef struct
{
    uint16_t temp_mv;       /* Sıcaklık sensörü pin gerilimi            */
    uint16_t smoke_mv;      /* Duman sensörü pin gerilimi               */
    bool     button;        /* Bu adımda reset butonuna basılmış say    */
    const char *note;       /* Senaryo açıklaması (yalnızca PC çıktısı) */
} SimStep;

/** Adım sayısı */
uint32_t Sim_StepCount(void);

/** idx. adımı döndürür; senaryo sonunda başa sarar. */
const SimStep *Sim_GetStep(uint32_t idx);

#endif /* SIM_SCENARIO_H */
