/**
 * @file    fire_logic.h
 * @brief   Yangın algılama durum makinesi (NORMAL / ALARM / FAULT).
 *          HAL bağımsızdır; tüm karar mantığı burada toplanır ve PC'de test edilir.
 */
#ifndef FIRE_LOGIC_H
#define FIRE_LOGIC_H

#include <stdint.h>
#include <stdbool.h>
#include "sensor_conv.h"

typedef enum
{
    SYS_NORMAL = 0,
    SYS_ALARM,
    SYS_FAULT
} SysState;

/* Arıza ve alarm kaynağı bit maskeleri */
#define SRC_TEMP    0x01u
#define SRC_SMOKE   0x02u

typedef enum
{
    RESET_IGNORED = 0,      /* Alarm yoktu, yapılacak bir şey yok            */
    RESET_DONE,             /* Alarm sıfırlandı                              */
    RESET_REJECTED          /* Alarm koşulu devam ediyor, ALARM'da kalındı    */
} ResetResult;

typedef struct
{
    SysState state;
    uint8_t  temp_cnt;          /* Sıcaklık eşiğinin art arda aşılma sayısı   */
    uint8_t  smoke_cnt;         /* Duman eşiğinin art arda aşılma sayısı      */
    bool     alarm_latched;     /* Alarm kilitli (buton ile sıfırlanır)       */
    bool     condition_active;  /* Son ölçümde herhangi bir eşik aşıldı mı    */
    uint8_t  alarm_src;         /* Alarmı tetikleyen sensör(ler)              */
    uint8_t  fault_src;         /* Arızalı sensör(ler)                        */
} FireLogic;

void        FireLogic_Init(FireLogic *fl);

/** Her ölçüm periyodunda (1 sn) çağrılır, yeni durumu döndürür. */
SysState    FireLogic_Update(FireLogic *fl, const SensorData *d);

/** Reset butonuna basıldığında çağrılır. */
ResetResult FireLogic_Reset(FireLogic *fl);

const char *FireLogic_StateName(SysState s);

#endif /* FIRE_LOGIC_H */
