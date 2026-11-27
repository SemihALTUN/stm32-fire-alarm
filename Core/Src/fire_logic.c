/**
 * @file    fire_logic.c
 * @brief   Yangın algılama durum makinesi.
 *
 * Kurallar:
 *  1) Bir sensörün eşiği ALARM_CONFIRM_COUNT (3) ölçüm ART ARDA aşılırsa alarm
 *     oluşur. Araya tek bir normal ölçüm girerse o sensörün sayacı sıfırlanır
 *     (anlık parazit / yanlış alarm önleme).
 *  2) Alarm kilitlenir (latched): koşul ortadan kalksa bile operatör butona
 *     basana kadar ALARM durumunda kalınır.
 *  3) Butona basıldığında son ölçümde eşik hâlâ aşılıyorsa reset reddedilir,
 *     sistem ALARM'da kalır.
 *  4) Bir sensör kopuk / geçersizse FAULT oluşur. Geçersiz ölçüm alarm
 *     sayacına katkı yapmaz ve sayacı sıfırlar.
 *  5) Öncelik: ALARM > FAULT > NORMAL. Bir sensör arızalıyken diğer sensör
 *     yangın algılarsa alarm verilir (yangını kaçırmak, arızayı geç
 *     bildirmekten daha tehlikelidir). Arıza bilgisi ALARM sırasında da
 *     fault_src üzerinden raporlanmaya devam eder.
 *  6) FAULT kilitli değildir: sensör tekrar geçerli veri verdiğinde kendiliğinden
 *     NORMAL'e dönülür.
 */
#include "fire_logic.h"
#include "app_config.h"

static uint8_t sat_inc(uint8_t v)
{
    return (v < 0xFFu) ? (uint8_t)(v + 1u) : v;
}

static SysState resolve_state(const FireLogic *fl)
{
    if (fl->alarm_latched)   { return SYS_ALARM; }
    if (fl->fault_src != 0u) { return SYS_FAULT; }
    return SYS_NORMAL;
}

void FireLogic_Init(FireLogic *fl)
{
    fl->state            = SYS_NORMAL;
    fl->temp_cnt         = 0u;
    fl->smoke_cnt        = 0u;
    fl->alarm_latched    = false;
    fl->condition_active = false;
    fl->alarm_src        = 0u;
    fl->fault_src        = 0u;
}

SysState FireLogic_Update(FireLogic *fl, const SensorData *d)
{
    bool temp_over  = false;
    bool smoke_over = false;

    fl->fault_src = 0u;

    /* --- Sıcaklık --- */
    if (!d->temp_ok)
    {
        fl->fault_src |= SRC_TEMP;
        fl->temp_cnt   = 0u;
    }
    else if (d->temp_dC >= TEMP_ALARM_DC)
    {
        temp_over    = true;
        fl->temp_cnt = sat_inc(fl->temp_cnt);
    }
    else
    {
        fl->temp_cnt = 0u;
    }

    /* --- Duman --- */
    if (!d->smoke_ok)
    {
        fl->fault_src |= SRC_SMOKE;
        fl->smoke_cnt  = 0u;
    }
    else if (d->smoke_dPct >= SMOKE_ALARM_DPCT)
    {
        smoke_over    = true;
        fl->smoke_cnt = sat_inc(fl->smoke_cnt);
    }
    else
    {
        fl->smoke_cnt = 0u;
    }

    fl->condition_active = temp_over || smoke_over;

    /* --- Alarm onayı (art arda N ölçüm) --- */
    if (fl->temp_cnt >= ALARM_CONFIRM_COUNT)
    {
        fl->alarm_latched = true;
        fl->alarm_src    |= SRC_TEMP;
    }
    if (fl->smoke_cnt >= ALARM_CONFIRM_COUNT)
    {
        fl->alarm_latched = true;
        fl->alarm_src    |= SRC_SMOKE;
    }

    fl->state = resolve_state(fl);
    return fl->state;
}

ResetResult FireLogic_Reset(FireLogic *fl)
{
    if (!fl->alarm_latched)
    {
        return RESET_IGNORED;
    }

    if (fl->condition_active)
    {
        /* Alarm koşulu devam ediyor -> ALARM'da kal */
        return RESET_REJECTED;
    }

    fl->alarm_latched = false;
    fl->alarm_src     = 0u;
    fl->temp_cnt      = 0u;
    fl->smoke_cnt     = 0u;
    fl->state         = resolve_state(fl);   /* arıza varsa FAULT, yoksa NORMAL */
    return RESET_DONE;
}

const char *FireLogic_StateName(SysState s)
{
    switch (s)
    {
        case SYS_NORMAL: return "NORMAL";
        case SYS_ALARM:  return "ALARM";
        case SYS_FAULT:  return "FAULT";
        default:         return "UNKNOWN";
    }
}
