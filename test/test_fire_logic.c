/**
 * @file    test_fire_logic.c
 * @brief   HAL bağımsız modüller için PC üzerinde çalışan birim testleri.
 *          Derleme: test/ klasöründe `make test`
 */
#include <stdio.h>
#include <string.h>
#include "app_config.h"
#include "sensor_conv.h"
#include "fire_logic.h"
#include "report.h"

static int g_run = 0, g_fail = 0;

#define CHECK(cond) do { g_run++; if (!(cond)) { g_fail++; \
    printf("  FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond); } } while (0)

#define TEST(name) static void name(void)
#define RUN(name)  do { printf("- %s\n", #name); name(); } while (0)

/* Yardımcı: mV değerlerinden SensorData üret */
static SensorData mk(uint16_t temp_mv, uint16_t smoke_mv)
{
    SensorData d;
    SensorConv_Process(SensorConv_MvToRaw(temp_mv), true,
                       SensorConv_MvToRaw(smoke_mv), true, &d);
    return d;
}

#define T_NORMAL   750u    /* 25 °C  */
#define T_HOT      1100u   /* 60 °C  */
#define S_NORMAL   435u    /* %5     */
#define S_HIGH     1515u   /* %45    */

/* ------------------------------------------------------------------ */

TEST(conversion_temperature)
{
    SensorData d = mk(750u, S_NORMAL);
    CHECK(d.temp_ok);
    CHECK(d.temp_dC >= 245 && d.temp_dC <= 255);      /* ~25.0 °C */

    d = mk(300u, S_NORMAL);                            /* -20 °C   */
    CHECK(d.temp_ok);
    CHECK(d.temp_dC >= -205 && d.temp_dC <= -195);
}

TEST(conversion_smoke)
{
    SensorData d = mk(T_NORMAL, 300u);
    CHECK(d.smoke_ok);
    CHECK(d.smoke_dPct <= 2u);                          /* ~%0   */

    d = mk(T_NORMAL, 3000u);
    CHECK(d.smoke_ok);
    CHECK(d.smoke_dPct >= 998u && d.smoke_dPct <= 1000u); /* ~%100 */

    d = mk(T_NORMAL, 260u);                             /* tolerans bandı */
    CHECK(d.smoke_ok);
    CHECK(d.smoke_dPct == 0u);
}

TEST(open_and_short_are_invalid)
{
    SensorData d = mk(0u, S_NORMAL);       /* sıcaklık kopuk  */
    CHECK(!d.temp_ok);
    CHECK(d.smoke_ok);

    d = mk(3300u, S_NORMAL);               /* sıcaklık kısa devre */
    CHECK(!d.temp_ok);

    d = mk(T_NORMAL, 0u);                  /* duman kopuk */
    CHECK(!d.smoke_ok);

    d = mk(T_NORMAL, 3300u);               /* duman kısa devre */
    CHECK(!d.smoke_ok);
}

TEST(adc_timeout_is_invalid)
{
    SensorData d;
    SensorConv_Process(SensorConv_MvToRaw(T_NORMAL), false,
                       SensorConv_MvToRaw(S_NORMAL), true, &d);
    CHECK(!d.temp_ok);
    CHECK(d.smoke_ok);
}

TEST(two_exceed_no_alarm)
{
    FireLogic fl; FireLogic_Init(&fl);
    SensorData hi = mk(T_NORMAL, S_HIGH);
    CHECK(FireLogic_Update(&fl, &hi) == SYS_NORMAL);
    CHECK(FireLogic_Update(&fl, &hi) == SYS_NORMAL);
    CHECK(fl.smoke_cnt == 2u);
}

TEST(three_consecutive_alarm)
{
    FireLogic fl; FireLogic_Init(&fl);
    SensorData hi = mk(T_NORMAL, S_HIGH);
    (void)FireLogic_Update(&fl, &hi);
    (void)FireLogic_Update(&fl, &hi);
    CHECK(FireLogic_Update(&fl, &hi) == SYS_ALARM);
    CHECK(fl.alarm_src == SRC_SMOKE);
}

TEST(interrupted_sequence_resets_counter)
{
    FireLogic fl; FireLogic_Init(&fl);
    SensorData hi = mk(T_NORMAL, S_HIGH);
    SensorData lo = mk(T_NORMAL, S_NORMAL);
    (void)FireLogic_Update(&fl, &hi);
    (void)FireLogic_Update(&fl, &hi);
    (void)FireLogic_Update(&fl, &lo);          /* araya normal ölçüm */
    CHECK(fl.smoke_cnt == 0u);
    (void)FireLogic_Update(&fl, &hi);
    CHECK(FireLogic_Update(&fl, &hi) == SYS_NORMAL);
}

TEST(temperature_alarm)
{
    FireLogic fl; FireLogic_Init(&fl);
    SensorData hot = mk(T_HOT, S_NORMAL);
    (void)FireLogic_Update(&fl, &hot);
    (void)FireLogic_Update(&fl, &hot);
    CHECK(FireLogic_Update(&fl, &hot) == SYS_ALARM);
    CHECK(fl.alarm_src == SRC_TEMP);
}

TEST(threshold_boundary)
{
    /* Tam eşik değeri (57.0 °C = 1070 mV) alarm sayılır, 56.9 sayılmaz */
    FireLogic fl; FireLogic_Init(&fl);
    SensorData at;
    SensorConv_Process(0u, true, SensorConv_MvToRaw(S_NORMAL), true, &at);
    at.temp_ok = true; at.temp_dC = TEMP_ALARM_DC;
    SensorData below = at; below.temp_dC = TEMP_ALARM_DC - 1;

    (void)FireLogic_Update(&fl, &below);
    CHECK(fl.temp_cnt == 0u);
    (void)FireLogic_Update(&fl, &at);
    CHECK(fl.temp_cnt == 1u);
}

TEST(alarm_latched_without_button)
{
    FireLogic fl; FireLogic_Init(&fl);
    SensorData hi = mk(T_NORMAL, S_HIGH);
    SensorData lo = mk(T_NORMAL, S_NORMAL);
    for (int i = 0; i < 3; i++) { (void)FireLogic_Update(&fl, &hi); }
    for (int i = 0; i < 5; i++) { CHECK(FireLogic_Update(&fl, &lo) == SYS_ALARM); }
}

TEST(reset_rejected_while_condition_active)
{
    FireLogic fl; FireLogic_Init(&fl);
    SensorData hi = mk(T_NORMAL, S_HIGH);
    for (int i = 0; i < 3; i++) { (void)FireLogic_Update(&fl, &hi); }
    CHECK(FireLogic_Reset(&fl) == RESET_REJECTED);
    CHECK(fl.state == SYS_ALARM);
}

TEST(reset_accepted_after_condition_clears)
{
    FireLogic fl; FireLogic_Init(&fl);
    SensorData hi = mk(T_NORMAL, S_HIGH);
    SensorData lo = mk(T_NORMAL, S_NORMAL);
    for (int i = 0; i < 3; i++) { (void)FireLogic_Update(&fl, &hi); }
    (void)FireLogic_Update(&fl, &lo);
    CHECK(FireLogic_Reset(&fl) == RESET_DONE);
    CHECK(fl.state == SYS_NORMAL);
    CHECK(fl.alarm_src == 0u);
    /* Reset sonrası yeniden alarm için tekrar 3 ölçüm gerekir */
    (void)FireLogic_Update(&fl, &hi);
    (void)FireLogic_Update(&fl, &hi);
    CHECK(fl.state == SYS_NORMAL);
}

TEST(reset_ignored_when_no_alarm)
{
    FireLogic fl; FireLogic_Init(&fl);
    SensorData lo = mk(T_NORMAL, S_NORMAL);
    (void)FireLogic_Update(&fl, &lo);
    CHECK(FireLogic_Reset(&fl) == RESET_IGNORED);
}

TEST(fault_and_recovery)
{
    FireLogic fl; FireLogic_Init(&fl);
    SensorData open = mk(0u, S_NORMAL);
    SensorData ok   = mk(T_NORMAL, S_NORMAL);
    CHECK(FireLogic_Update(&fl, &open) == SYS_FAULT);
    CHECK(fl.fault_src == SRC_TEMP);
    CHECK(FireLogic_Update(&fl, &ok) == SYS_NORMAL);
    CHECK(fl.fault_src == 0u);
}

TEST(invalid_reading_breaks_alarm_count)
{
    FireLogic fl; FireLogic_Init(&fl);
    SensorData hi  = mk(T_NORMAL, S_HIGH);
    SensorData bad = mk(T_NORMAL, 0u);
    (void)FireLogic_Update(&fl, &hi);
    (void)FireLogic_Update(&fl, &hi);
    CHECK(FireLogic_Update(&fl, &bad) == SYS_FAULT);
    CHECK(fl.smoke_cnt == 0u);
    CHECK(FireLogic_Update(&fl, &hi) == SYS_NORMAL);
}

TEST(alarm_has_priority_over_fault)
{
    FireLogic fl; FireLogic_Init(&fl);
    SensorData hot_smoke_open = mk(T_HOT, 0u);
    (void)FireLogic_Update(&fl, &hot_smoke_open);
    (void)FireLogic_Update(&fl, &hot_smoke_open);
    CHECK(FireLogic_Update(&fl, &hot_smoke_open) == SYS_ALARM);
    CHECK(fl.fault_src == SRC_SMOKE);    /* arıza bilgisi kaybolmaz */
}

TEST(reset_goes_to_fault_if_sensor_still_broken)
{
    FireLogic fl; FireLogic_Init(&fl);
    SensorData hot_smoke_open = mk(T_HOT, 0u);
    SensorData cool_smoke_open = mk(T_NORMAL, 0u);
    for (int i = 0; i < 3; i++) { (void)FireLogic_Update(&fl, &hot_smoke_open); }
    (void)FireLogic_Update(&fl, &cool_smoke_open);
    CHECK(FireLogic_Reset(&fl) == RESET_DONE);
    CHECK(fl.state == SYS_FAULT);
}

TEST(report_format)
{
    char buf[160];
    FireLogic fl; FireLogic_Init(&fl);
    SensorData d = mk(T_NORMAL, S_NORMAL);
    (void)FireLogic_Update(&fl, &d);
    int n = Report_FormatStatus(buf, sizeof buf, 5u, &d, &fl);
    CHECK(n > 0 && n < (int)sizeof buf);
    CHECK(strstr(buf, "STATE=NORMAL") != NULL);
    CHECK(strstr(buf, "[t=5s]") != NULL);

    d = mk(0u, S_NORMAL);
    (void)FireLogic_Update(&fl, &d);
    (void)Report_FormatStatus(buf, sizeof buf, 6u, &d, &fl);
    CHECK(strstr(buf, "TEMP=ERR") != NULL);
    CHECK(strstr(buf, "FAULT=TEMP") != NULL);
}

int main(void)
{
    printf("Fire logic unit tests\n");
    RUN(conversion_temperature);
    RUN(conversion_smoke);
    RUN(open_and_short_are_invalid);
    RUN(adc_timeout_is_invalid);
    RUN(two_exceed_no_alarm);
    RUN(three_consecutive_alarm);
    RUN(interrupted_sequence_resets_counter);
    RUN(temperature_alarm);
    RUN(threshold_boundary);
    RUN(alarm_latched_without_button);
    RUN(reset_rejected_while_condition_active);
    RUN(reset_accepted_after_condition_clears);
    RUN(reset_ignored_when_no_alarm);
    RUN(fault_and_recovery);
    RUN(invalid_reading_breaks_alarm_count);
    RUN(alarm_has_priority_over_fault);
    RUN(reset_goes_to_fault_if_sensor_still_broken);
    RUN(report_format);

    printf("\n%d checks, %d failed\n", g_run, g_fail);
    return (g_fail == 0) ? 0 : 1;
}
