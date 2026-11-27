/**
 * @file    sim_host.c
 * @brief   Firmware'in ana döngüsünü PC'de taklit eder: aynı senaryo, aynı
 *          durum makinesi, aynı UART çıktı biçimi. Donanım olmadan sistemin
 *          davranışını göstermek için kullanılır.
 *          Derleme ve çalıştırma: test/ klasöründe `make sim`
 */
#include <stdio.h>
#include "sensor_conv.h"
#include "fire_logic.h"
#include "report.h"
#include "sim_scenario.h"

static char tx[160];

static void handle_button(FireLogic *fl, uint32_t t)
{
    ResetResult r = FireLogic_Reset(fl);
    const char *msg =
        (r == RESET_DONE)     ? ((fl->state == SYS_FAULT) ? "RESET OK -> FAULT" : "RESET OK -> NORMAL") :
        (r == RESET_REJECTED) ? "RESET REJECTED - alarm condition still active" :
                                "RESET IGNORED - no alarm";
    Report_FormatEvent(tx, sizeof tx, t, msg, 0u);
    fputs(tx, stdout);
}

int main(void)
{
    FireLogic  fl;
    SensorData d;

    FireLogic_Init(&fl);
    puts("=== Yangin Algilama ve Alarm Kontrol Sistemi (PC simulasyonu) ===");

    for (uint32_t i = 0; i < Sim_StepCount(); i++)
    {
        const SimStep *s = Sim_GetStep(i);
        uint32_t t = i + 1u;
        SysState prev = fl.state;

        SensorConv_Process(SensorConv_MvToRaw(s->temp_mv), true,
                           SensorConv_MvToRaw(s->smoke_mv), true, &d);
        (void)FireLogic_Update(&fl, &d);

        printf("\n# %s\n", s->note);

        if (fl.state != prev)
        {
            if (fl.state == SYS_ALARM)      Report_FormatEvent(tx, sizeof tx, t, "ALARM", fl.alarm_src);
            else if (fl.state == SYS_FAULT) Report_FormatEvent(tx, sizeof tx, t, "FAULT", fl.fault_src);
            else                            Report_FormatEvent(tx, sizeof tx, t, "NORMAL", 0u);
            fputs(tx, stdout);
        }

        Report_FormatStatus(tx, sizeof tx, t, &d, &fl);
        fputs(tx, stdout);

        if (s->button)
        {
            handle_button(&fl, t);
        }
    }
    return 0;
}
