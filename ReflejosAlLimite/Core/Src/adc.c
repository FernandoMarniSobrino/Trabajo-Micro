/**
 * @file  adc.c
 * @brief Potenciometro (PA1, ADC1_IN1) y sensor de luz LDR (PA2, ADC1_IN2).
 *
 * LDR entre 3 V y PA2, y 10 kohm entre PA2 y GND: mas luz = lectura mayor.
 * Se considera tapado cuando la luz cae a menos de la mitad de la ambiente,
 * que se mide continuamente para no depender de la iluminacion de la sala.
 *
 * ADC1 se configura por registros porque el proyecto no incluye el driver HAL
 * del ADC.
 */
#include "main.h"
#include "interfaces.h"

#define CANAL_POT     1U
#define CANAL_LDR     2U
#define NUM_MUESTRAS  8U

#define T_LDR_MS        10U     /* tiempo entre lecturas de la LDR */
#define T_TAPADO_MAX_MS 3000U   /* si dura mas, es que ha cambiado la luz */
#define PCT_TAPAR       50U     /* % de la luz ambiente para darla por tapada */
#define PCT_DESTAPAR    70U     /* mayor que PCT_TAPAR para que no oscile */
#define MARGEN_MIN      150U    /* caida minima: evita falsos casi a oscuras */

static uint32_t ambiente_x256;  /* media de la luz ambiente, por 256 */
static bool     tapado;
static uint32_t t_ldr;
static uint32_t t_tapado;

/* Hace una conversion y espera el resultado (unos 20 us) */
static uint16_t leer_canal(uint32_t canal)
{
    ADC1->SQR3 = canal;
    ADC1->SR   = 0;
    ADC1->CR2 |= ADC_CR2_SWSTART;
    while ((ADC1->SR & ADC_SR_EOC) == 0U) { }
    return (uint16_t)ADC1->DR;
}

void adc_init(void)
{
    GPIO_InitTypeDef gpio = {0};

    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_ADC1_CLK_ENABLE();

    gpio.Pin  = GPIO_PIN_1 | GPIO_PIN_2;
    gpio.Mode = GPIO_MODE_ANALOG;
    gpio.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(GPIOA, &gpio);

    ADC1_COMMON->CCR = ADC_CCR_ADCPRE_0;            /* 96 MHz / 4 = 24 MHz */
    ADC1->CR1   = 0;                                /* 12 bits, un canal */
    ADC1->SQR1  = 0;                                /* una conversion */
    ADC1->SMPR2 = ADC_SMPR2_SMP1 | ADC_SMPR2_SMP2;  /* muestreo: 480 ciclos */
    ADC1->CR2   = ADC_CR2_ADON;
    HAL_Delay(1);                                   /* estabilizacion */

    ambiente_x256 = (uint32_t)leer_canal(CANAL_LDR) * 256U;
    tapado = false;
    t_ldr  = HAL_GetTick();
}

uint16_t adc_potenciometro(void)
{
    uint32_t suma = 0;
    for (uint8_t i = 0; i < NUM_MUESTRAS; i++) suma += leer_canal(CANAL_POT);
    return (uint16_t)(suma / NUM_MUESTRAS);
}

bool adc_ldr_tapado(void)
{
    uint32_t ahora = HAL_GetTick();
    if (ahora - t_ldr < T_LDR_MS) return tapado;
    t_ldr = ahora;

    uint32_t luz      = leer_canal(CANAL_LDR);
    uint32_t ambiente = ambiente_x256 / 256U;

    if (tapado) {
        if (luz * 100U > ambiente * PCT_DESTAPAR) {
            tapado = false;
        } else if (ahora - t_tapado >= T_TAPADO_MAX_MS) {
            ambiente_x256 = luz * 256U;     /* nueva luz ambiente */
            tapado = false;
        }
    } else if (luz * 100U < ambiente * PCT_TAPAR && ambiente - luz > MARGEN_MIN) {
        tapado   = true;
        t_tapado = ahora;
    } else {
        ambiente_x256 += luz - ambiente;    /* media lenta: unos 2,5 s */
    }
    return tapado;
}
