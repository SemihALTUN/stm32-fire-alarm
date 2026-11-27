/**
 * @file    report.c
 * @brief   UART rapor satırlarının biçimlendirilmesi.
 *          Float kullanılmaz; 0.1 çözünürlüklü değerler tamsayıdan basılır.
 */
#include "report.h"
#include <stdio.h>

static const char *src_str(uint8_t mask)
{
    switch (mask & 0x03u)
    {
        case 0x01u: return "TEMP";
        case 0x02u: return "SMOKE";
        case 0x03u: return "TEMP+SMOKE";
        default:    return "-";
    }
}

int Report_FormatStatus(char *buf, size_t len, uint32_t t_s,
                        const SensorData *d, const FireLogic *fl)
{
    char temp_txt[16];
    char smoke_txt[16];

    if (d->temp_ok)
    {
        int16_t v   = d->temp_dC;
        const char *sign = (v < 0) ? "-" : "";
        int32_t a   = (v < 0) ? -(int32_t)v : (int32_t)v;
        (void)snprintf(temp_txt, sizeof temp_txt, "%s%ld.%ldC",
                       sign, (long)(a / 10), (long)(a % 10));
    }
    else
    {
        (void)snprintf(temp_txt, sizeof temp_txt, "ERR");
    }

    if (d->smoke_ok)
    {
        (void)snprintf(smoke_txt, sizeof smoke_txt, "%u.%u%%",
                       (unsigned)(d->smoke_dPct / 10u), (unsigned)(d->smoke_dPct % 10u));
    }
    else
    {
        (void)snprintf(smoke_txt, sizeof smoke_txt, "ERR");
    }

    return snprintf(buf, len,
                    "[t=%lus] TEMP=%s raw=%u | SMOKE=%s raw=%u | STATE=%s CNT=T%u/S%u FAULT=%s\r\n",
                    (unsigned long)t_s,
                    temp_txt,  (unsigned)d->temp_raw,
                    smoke_txt, (unsigned)d->smoke_raw,
                    FireLogic_StateName(fl->state),
                    (unsigned)fl->temp_cnt, (unsigned)fl->smoke_cnt,
                    src_str(fl->fault_src));
}

int Report_FormatEvent(char *buf, size_t len, uint32_t t_s, const char *msg,
                       uint8_t src_mask)
{
    if (src_mask != 0u)
    {
        return snprintf(buf, len, "[t=%lus] EVENT: %s (%s)\r\n",
                        (unsigned long)t_s, msg, src_str(src_mask));
    }
    return snprintf(buf, len, "[t=%lus] EVENT: %s\r\n", (unsigned long)t_s, msg);
}
