/**
 * @file    main.h
 * @brief   Pin tanımları ve ortak HAL tanıtıcıları (NUCLEO-F401RE).
 */
#ifndef MAIN_H
#define MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32f4xx_hal.h"

/* ---------------- Pin atamaları ----------------
 * PA0  : ADC1_IN0  -> Duman sensörü (analog)
 * PA1  : ADC1_IN1  -> Sıcaklık sensörü (analog)
 * PA5  : GPIO out  -> Alarm LED'i (Nucleo üzerindeki LD2)
 * PB0  : GPIO out  -> Buzzer (aktif buzzer, NPN transistör üzerinden)
 * PC13 : EXTI      -> Alarm reset butonu (Nucleo üzerindeki B1, aktif LOW)
 * PA2/PA3 : USART2 TX/RX -> ST-Link sanal COM portu, 115200 8N1
 */
#define SMOKE_ADC_CHANNEL   ADC_CHANNEL_0
#define TEMP_ADC_CHANNEL    ADC_CHANNEL_1

#define LED_Pin             GPIO_PIN_5
#define LED_GPIO_Port       GPIOA
#define BUZZER_Pin          GPIO_PIN_0
#define BUZZER_GPIO_Port    GPIOB
#define BTN_Pin             GPIO_PIN_13
#define BTN_GPIO_Port       GPIOC
#define BTN_EXTI_IRQn       EXTI15_10_IRQn

extern ADC_HandleTypeDef  hadc1;
extern TIM_HandleTypeDef  htim2;
extern UART_HandleTypeDef huart2;

void Error_Handler(void);

#ifdef __cplusplus
}
#endif

#endif /* MAIN_H */
