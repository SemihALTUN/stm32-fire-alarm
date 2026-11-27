/**
 * @file    alarm_output.c
 * @brief   GPIO üzerinden LED / buzzer kontrolü.
 */
#include "alarm_output.h"
#include "main.h"

void AlarmOutput_Apply(SysState state, uint32_t tick_s)
{
    switch (state)
    {
        case SYS_ALARM:
            HAL_GPIO_WritePin(LED_GPIO_Port,    LED_Pin,    GPIO_PIN_SET);
            HAL_GPIO_WritePin(BUZZER_GPIO_Port, BUZZER_Pin, GPIO_PIN_SET);
            break;

        case SYS_FAULT:
            HAL_GPIO_WritePin(LED_GPIO_Port, LED_Pin,
                              ((tick_s & 1u) != 0u) ? GPIO_PIN_SET : GPIO_PIN_RESET);
            HAL_GPIO_WritePin(BUZZER_GPIO_Port, BUZZER_Pin, GPIO_PIN_RESET);
            break;

        case SYS_NORMAL:
        default:
            HAL_GPIO_WritePin(LED_GPIO_Port,    LED_Pin,    GPIO_PIN_RESET);
            HAL_GPIO_WritePin(BUZZER_GPIO_Port, BUZZER_Pin, GPIO_PIN_RESET);
            break;
    }
}
