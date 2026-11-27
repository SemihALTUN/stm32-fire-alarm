/**
 * @file    stm32f4xx_hal_msp.c
 * @brief   Çevre birimlerinin düşük seviye (saat, pin, NVIC) başlatılması.
 */
#include "main.h"

void HAL_MspInit(void)
{
    __HAL_RCC_SYSCFG_CLK_ENABLE();
    __HAL_RCC_PWR_CLK_ENABLE();
}

/* ADC1: PA0 (IN0, duman), PA1 (IN1, sıcaklık) analog giriş */
void HAL_ADC_MspInit(ADC_HandleTypeDef *hadc)
{
    GPIO_InitTypeDef io = {0};

    if (hadc->Instance == ADC1)
    {
        __HAL_RCC_ADC1_CLK_ENABLE();
        __HAL_RCC_GPIOA_CLK_ENABLE();

        io.Pin  = GPIO_PIN_0 | GPIO_PIN_1;
        io.Mode = GPIO_MODE_ANALOG;
        io.Pull = GPIO_NOPULL;
        HAL_GPIO_Init(GPIOA, &io);
    }
}

void HAL_ADC_MspDeInit(ADC_HandleTypeDef *hadc)
{
    if (hadc->Instance == ADC1)
    {
        __HAL_RCC_ADC1_CLK_DISABLE();
        HAL_GPIO_DeInit(GPIOA, GPIO_PIN_0 | GPIO_PIN_1);
    }
}

/* TIM2: kesme önceliği 1 (buton = 2, yani zamanlayıcı daha öncelikli) */
void HAL_TIM_Base_MspInit(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == TIM2)
    {
        __HAL_RCC_TIM2_CLK_ENABLE();
        HAL_NVIC_SetPriority(TIM2_IRQn, 1, 0);
        HAL_NVIC_EnableIRQ(TIM2_IRQn);
    }
}

void HAL_TIM_Base_MspDeInit(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == TIM2)
    {
        __HAL_RCC_TIM2_CLK_DISABLE();
        HAL_NVIC_DisableIRQ(TIM2_IRQn);
    }
}

/* USART2: PA2 TX, PA3 RX, AF7 */
void HAL_UART_MspInit(UART_HandleTypeDef *huart)
{
    GPIO_InitTypeDef io = {0};

    if (huart->Instance == USART2)
    {
        __HAL_RCC_USART2_CLK_ENABLE();
        __HAL_RCC_GPIOA_CLK_ENABLE();

        io.Pin       = GPIO_PIN_2 | GPIO_PIN_3;
        io.Mode      = GPIO_MODE_AF_PP;
        io.Pull      = GPIO_NOPULL;
        io.Speed     = GPIO_SPEED_FREQ_VERY_HIGH;
        io.Alternate = GPIO_AF7_USART2;
        HAL_GPIO_Init(GPIOA, &io);
    }
}

void HAL_UART_MspDeInit(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART2)
    {
        __HAL_RCC_USART2_CLK_DISABLE();
        HAL_GPIO_DeInit(GPIOA, GPIO_PIN_2 | GPIO_PIN_3);
    }
}
