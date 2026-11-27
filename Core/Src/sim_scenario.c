/**
 * @file    sim_scenario.c
 * @brief   1 saniyelik adımlarla ilerleyen test senaryosu.
 *
 * Gerilim referansları (app_config.h):
 *   Sıcaklık: mV = 500 + 10*T      -> 25 °C = 750 mV, 60 °C = 1100 mV
 *   Duman   : mV = 300 + 27*%       -> %5 = 435 mV, %40 = 1380 mV, %45 = 1515 mV
 */
#include "sim_scenario.h"
#include <stddef.h>

#define T25   750u
#define T30   800u
#define T60   1100u
#define S05   435u
#define S40   1380u
#define S45   1515u

static const SimStep k_steps[] =
{
    /* temp  smoke  btn    açıklama                                            */
    { T25,  S05,  false, "Normal ortam" },
    { T25,  S05,  false, "Normal ortam" },
    { T25,  S40,  false, "Tek seferlik duman sıçraması (alarm OLMAMALI)" },
    { T25,  S05,  false, "Normale dönüş, sayaç sıfırlanır" },
    { T25,  S45,  false, "Duman eşiği aşıldı (1/3)" },
    { T25,  S45,  false, "Duman eşiği aşıldı (2/3)" },
    { T25,  S45,  false, "Duman eşiği aşıldı (3/3) -> ALARM" },
    { T25,  S45,  true,  "Butona basıldı, duman devam ediyor -> reset REDDEDİLİR" },
    { T25,  S05,  false, "Duman kalktı, alarm kilitli kalır" },
    { T25,  S05,  true,  "Butona basıldı -> reset KABUL, NORMAL" },
    { T25,  S05,  false, "Normal ortam" },
    { 0u,   S05,  false, "Sıcaklık sensörü kablosu koptu -> FAULT" },
    { 0u,   S05,  false, "Sıcaklık sensörü hâlâ kopuk" },
    { T25,  S05,  false, "Sensör geri geldi -> NORMAL" },
    { T25,  3300u,false, "Duman sensörü VCC'ye kısa devre -> FAULT" },
    { T25,  S05,  false, "Normale dönüş" },
    { T60,  S05,  false, "Sıcaklık 60 °C (1/3)" },
    { T60,  S05,  false, "Sıcaklık 60 °C (2/3)" },
    { T60,  0u,   false, "Sıcaklık 60 °C (3/3) + duman sensörü kopuk -> ALARM öncelikli" },
    { T30,  S05,  true,  "Sıcaklık düştü, butona basıldı -> reset KABUL" },
    { T25,  S05,  false, "Normal ortam" },
};

uint32_t Sim_StepCount(void)
{
    return (uint32_t)(sizeof k_steps / sizeof k_steps[0]);
}

const SimStep *Sim_GetStep(uint32_t idx)
{
    return &k_steps[idx % Sim_StepCount()];
}
