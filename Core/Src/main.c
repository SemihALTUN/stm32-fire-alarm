/**
 * @file    main.c
 * @brief   Yangın Algılama ve Alarm Kontrol Sistemi - ana program
 * @target  STM32F401RE (NUCLEO-F401RE), STM32 HAL
 *
 * Çalışma akışı:
 *   TIM2 (1 Hz) kesmesi  -> g_sample_flag = 1         (ISR içinde iş yapılmaz)
 *   PC13 EXTI kesmesi    -> debounce + g_button_flag = 1
 *   Ana döngü:
 *     g_sample_flag  -> sensör oku -> durum makinesi -> LED/buzzer -> UART rapor
 *     g_button_flag  -> alarm reset isteği -> sonucu UART'a bildir
 */
#include "main.h"
#include <string.h>

#include "app_config.h"
#include "sensors.h"
#include "fire_logic.h"
#include "alarm_output.h"
#include "report.h"

/* ---------------- HAL tanıtıcıları ---------------- */
ADC_HandleTypeDef  hadc1;
TIM_HandleTypeDef  htim2;
UART_HandleTypeDef huart2;

/* ---------------- ISR <-> ana döngü bayrakları ---------------- */
static volatile uint8_t  g_sample_flag   = 0u;
static volatile uint8_t  g_button_flag   = 0u;
static volatile uint32_t g_last_btn_tick = 0u;

/* ---------------- Uygulama durumu ---------------- */
static FireLogic  g_logic;
static SensorData g_data;
static uint32_t   g_seconds = 0u;
static char       g_tx[160];

/* ---------------- Prototipler ---------------- */
static void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_ADC1_Init(void);
static void MX_TIM2_Init(void);
static void MX_USART2_UART_Init(void);

static void uart_send(const char *s, int len);
static void process_sample(void);
static void process_button(void);

int main(void)
{
    HAL_Init();
    SystemClock_Config();

    MX_GPIO_Init();
    MX_ADC1_Init();
    MX_TIM2_Init();
    MX_USART2_UART_Init();

    FireLogic_Init(&g_logic);
    AlarmOutput_Apply(SYS_NORMAL, 0u);

    {
        const char *banner = "\r\n=== Yangin Algilama ve Alarm Kontrol Sistemi ===\r\n"
#if SIMULATION
                             "Mod: SIMULASYON\r\n";
#else
                             "Mod: ADC\r\n";
#endif
        uart_send(banner, (int)strlen(banner));
    }

    if (HAL_TIM_Base_Start_IT(&htim2) != HAL_OK)
    {
        Error_Handler();
    }

    while (1)
    {
        if (g_sample_flag != 0u)
        {
            g_sample_flag = 0u;
            process_sample();
        }

        if (g_button_flag != 0u)
        {
            g_button_flag = 0u;
            process_button();
        }
    }
}

/* ======================================================================= */
/*                          Uygulama fonksiyonları                          */
/* ======================================================================= */

static void uart_send(const char *s, int len)
{
    if (len > 0)
    {
        if ((size_t)len >= sizeof g_tx) { len = (int)(sizeof g_tx - 1u); }
        (void)HAL_UART_Transmit(&huart2, (uint8_t *)s, (uint16_t)len, 100u);
    }
}

static void process_sample(void)
{
    bool     sim_button = false;
    SysState prev       = g_logic.state;
    uint8_t  prev_fault = g_logic.fault_src;
    int      n;

    Sensors_Read(g_seconds, &g_data, &sim_button);
    g_seconds++;

    (void)FireLogic_Update(&g_logic, &g_data);
    AlarmOutput_Apply(g_logic.state, g_seconds);

    /* Durum değişimi olayları */
    if (g_logic.state != prev)
    {
        if (g_logic.state == SYS_ALARM)
        {
            n = Report_FormatEvent(g_tx, sizeof g_tx, g_seconds, "ALARM", g_logic.alarm_src);
        }
        else if (g_logic.state == SYS_FAULT)
        {
            n = Report_FormatEvent(g_tx, sizeof g_tx, g_seconds, "FAULT", g_logic.fault_src);
        }
        else
        {
            n = Report_FormatEvent(g_tx, sizeof g_tx, g_seconds, "NORMAL", 0u);
        }
        uart_send(g_tx, n);
    }
    else if ((g_logic.state == SYS_ALARM) && (g_logic.fault_src != prev_fault) && (g_logic.fault_src != 0u))
    {
        /* Alarm sırasında oluşan arızayı da bildir */
        n = Report_FormatEvent(g_tx, sizeof g_tx, g_seconds, "FAULT DURING ALARM", g_logic.fault_src);
        uart_send(g_tx, n);
    }

    n = Report_FormatStatus(g_tx, sizeof g_tx, g_seconds, &g_data, &g_logic);
    uart_send(g_tx, n);

#if SIMULATION
    /* Simülasyonda senaryodaki buton basışları da işlenir (gerçek buton da çalışır) */
    if (sim_button)
    {
        process_button();
    }
#else
    (void)sim_button;
#endif
}

static void process_button(void)
{
    int n;
    ResetResult r = FireLogic_Reset(&g_logic);

    switch (r)
    {
        case RESET_DONE:
            AlarmOutput_Apply(g_logic.state, g_seconds);
            n = Report_FormatEvent(g_tx, sizeof g_tx, g_seconds,
                                   (g_logic.state == SYS_FAULT) ? "RESET OK -> FAULT"
                                                                : "RESET OK -> NORMAL", 0u);
            break;
        case RESET_REJECTED:
            n = Report_FormatEvent(g_tx, sizeof g_tx, g_seconds,
                                   "RESET REJECTED - alarm condition still active", 0u);
            break;
        case RESET_IGNORED:
        default:
            n = Report_FormatEvent(g_tx, sizeof g_tx, g_seconds, "RESET IGNORED - no alarm", 0u);
            break;
    }
    uart_send(g_tx, n);
}

/* ======================================================================= */
/*                              HAL geri çağrıları                          */
/* ======================================================================= */

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == TIM2)
    {
        g_sample_flag = 1u;
    }
}

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    if (GPIO_Pin == BTN_Pin)
    {
        uint32_t now = HAL_GetTick();
        if ((now - g_last_btn_tick) >= BUTTON_DEBOUNCE_MS)
        {
            g_last_btn_tick = now;
            g_button_flag   = 1u;
        }
    }
}

/* ======================================================================= */
/*                      Çevre birimi konfigürasyonları                      */
/*  (STM32CubeMX ile üretilen ayarlarla birebir aynıdır, bkz. README.md)     */
/* ======================================================================= */

/**
 * Sistem saati: HSI 16 MHz -> PLL -> SYSCLK 84 MHz
 * AHB = 84 MHz, APB1 = 42 MHz (TIM2 saati x2 = 84 MHz), APB2 = 84 MHz
 */
static void SystemClock_Config(void)
{
    RCC_OscInitTypeDef osc = {0};
    RCC_ClkInitTypeDef clk = {0};

    __HAL_RCC_PWR_CLK_ENABLE();
    __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE2);

    osc.OscillatorType      = RCC_OSCILLATORTYPE_HSI;
    osc.HSIState            = RCC_HSI_ON;
    osc.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
    osc.PLL.PLLState        = RCC_PLL_ON;
    osc.PLL.PLLSource       = RCC_PLLSOURCE_HSI;
    osc.PLL.PLLM            = 16;
    osc.PLL.PLLN            = 336;
    osc.PLL.PLLP            = RCC_PLLP_DIV4;
    osc.PLL.PLLQ            = 7;
    if (HAL_RCC_OscConfig(&osc) != HAL_OK)
    {
        Error_Handler();
    }

    clk.ClockType      = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK |
                         RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
    clk.SYSCLKSource   = RCC_SYSCLKSOURCE_PLLCLK;
    clk.AHBCLKDivider  = RCC_SYSCLK_DIV1;
    clk.APB1CLKDivider = RCC_HCLK_DIV2;
    clk.APB2CLKDivider = RCC_HCLK_DIV1;
    if (HAL_RCC_ClockConfig(&clk, FLASH_LATENCY_2) != HAL_OK)
    {
        Error_Handler();
    }
}

/**
 * ADC1: 12-bit, tek kanal, yazılım tetiklemeli, tek dönüşüm.
 * ADC saati = PCLK2/4 = 21 MHz (F401 için maks. 36 MHz).
 * Kanal seçimi her okumada sensors.c içinde yapılır.
 */
static void MX_ADC1_Init(void)
{
    ADC_ChannelConfTypeDef cfg = {0};

    hadc1.Instance                   = ADC1;
    hadc1.Init.ClockPrescaler        = ADC_CLOCK_SYNC_PCLK_DIV4;
    hadc1.Init.Resolution            = ADC_RESOLUTION_12B;
    hadc1.Init.ScanConvMode          = DISABLE;
    hadc1.Init.ContinuousConvMode    = DISABLE;
    hadc1.Init.DiscontinuousConvMode = DISABLE;
    hadc1.Init.ExternalTrigConvEdge  = ADC_EXTERNALTRIGCONVEDGE_NONE;
    hadc1.Init.ExternalTrigConv      = ADC_SOFTWARE_START;
    hadc1.Init.DataAlign             = ADC_DATAALIGN_RIGHT;
    hadc1.Init.NbrOfConversion       = 1;
    hadc1.Init.DMAContinuousRequests = DISABLE;
    hadc1.Init.EOCSelection          = ADC_EOC_SINGLE_CONV;
    if (HAL_ADC_Init(&hadc1) != HAL_OK)
    {
        Error_Handler();
    }

    cfg.Channel      = SMOKE_ADC_CHANNEL;
    cfg.Rank         = 1;
    cfg.SamplingTime = ADC_SAMPLETIME_480CYCLES;
    if (HAL_ADC_ConfigChannel(&hadc1, &cfg) != HAL_OK)
    {
        Error_Handler();
    }
}

/**
 * TIM2: 84 MHz / (8399+1) = 10 kHz sayaç, (9999+1) sayımda taşma -> 1 Hz kesme.
 */
static void MX_TIM2_Init(void)
{
    TIM_ClockConfigTypeDef  clk = {0};
    TIM_MasterConfigTypeDef mst = {0};

    htim2.Instance               = TIM2;
    htim2.Init.Prescaler         = 8399;
    htim2.Init.CounterMode       = TIM_COUNTERMODE_UP;
    htim2.Init.Period            = 9999;
    htim2.Init.ClockDivision     = TIM_CLOCKDIVISION_DIV1;
    htim2.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
    if (HAL_TIM_Base_Init(&htim2) != HAL_OK)
    {
        Error_Handler();
    }

    clk.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
    if (HAL_TIM_ConfigClockSource(&htim2, &clk) != HAL_OK)
    {
        Error_Handler();
    }

    mst.MasterOutputTrigger = TIM_TRGO_RESET;
    mst.MasterSlaveMode     = TIM_MASTERSLAVEMODE_DISABLE;
    if (HAL_TIMEx_MasterConfigSynchronization(&htim2, &mst) != HAL_OK)
    {
        Error_Handler();
    }
}

/** USART2: 115200 baud, 8N1, TX+RX (ST-Link VCP). */
static void MX_USART2_UART_Init(void)
{
    huart2.Instance          = USART2;
    huart2.Init.BaudRate     = 115200;
    huart2.Init.WordLength   = UART_WORDLENGTH_8B;
    huart2.Init.StopBits     = UART_STOPBITS_1;
    huart2.Init.Parity       = UART_PARITY_NONE;
    huart2.Init.Mode         = UART_MODE_TX_RX;
    huart2.Init.HwFlowCtl    = UART_HWCONTROL_NONE;
    huart2.Init.OverSampling = UART_OVERSAMPLING_16;
    if (HAL_UART_Init(&huart2) != HAL_OK)
    {
        Error_Handler();
    }
}

/**
 * GPIO:
 *  PA5  çıkış push-pull (LED)
 *  PB0  çıkış push-pull (buzzer)
 *  PC13 giriş, düşen kenar kesmesi (buton, kart üzerinde harici pull-up var)
 */
static void MX_GPIO_Init(void)
{
    GPIO_InitTypeDef io = {0};

    __HAL_RCC_GPIOC_CLK_ENABLE();
    __HAL_RCC_GPIOH_CLK_ENABLE();
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();

    HAL_GPIO_WritePin(LED_GPIO_Port,    LED_Pin,    GPIO_PIN_RESET);
    HAL_GPIO_WritePin(BUZZER_GPIO_Port, BUZZER_Pin, GPIO_PIN_RESET);

    io.Pin   = BTN_Pin;
    io.Mode  = GPIO_MODE_IT_FALLING;
    io.Pull  = GPIO_NOPULL;
    HAL_GPIO_Init(BTN_GPIO_Port, &io);

    io.Pin   = LED_Pin;
    io.Mode  = GPIO_MODE_OUTPUT_PP;
    io.Pull  = GPIO_NOPULL;
    io.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(LED_GPIO_Port, &io);

    io.Pin   = BUZZER_Pin;
    HAL_GPIO_Init(BUZZER_GPIO_Port, &io);

    HAL_NVIC_SetPriority(BTN_EXTI_IRQn, 2, 0);
    HAL_NVIC_EnableIRQ(BTN_EXTI_IRQn);
}

void Error_Handler(void)
{
    __disable_irq();
    /* Güvenli durum: buzzer ve LED açık -> arıza fark edilsin */
    HAL_GPIO_WritePin(LED_GPIO_Port,    LED_Pin,    GPIO_PIN_SET);
    HAL_GPIO_WritePin(BUZZER_GPIO_Port, BUZZER_Pin, GPIO_PIN_SET);
    while (1)
    {
    }
}

#ifdef USE_FULL_ASSERT
void assert_failed(uint8_t *file, uint32_t line)
{
    (void)file;
    (void)line;
}
#endif
