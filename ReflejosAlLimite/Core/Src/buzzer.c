/**
 * @file  buzzer.c
 * @brief Zumbador pasivo con PWM (TIM3_CH3 en PB0) a traves de un transistor.
 *
 * Cada sonido es una lista de notas. buzzer_sonar() empieza la primera y
 * buzzer_actualizar(), llamada en cada vuelta del bucle principal, pasa a la
 * siguiente cuando toca. Asi no se bloquea el juego mientras suena.
 *
 * TIM3 se configura por registros porque el proyecto no incluye el driver HAL
 * de temporizadores.
 */
#include <stddef.h>
#include "main.h"
#include "interfaces.h"

#define F_CONTADOR_HZ  1000000U     /* el contador avanza cada 1 us */

typedef struct {
    uint16_t hz;        /* 0 = silencio */
    uint16_t ms;        /* 0 = fin del sonido */
} Nota;

static const Nota son_inicio[]  = { {523, 100}, {659, 100}, {784, 150}, {0, 0} };
static const Nota son_acierto[] = { {1047, 60}, {1568, 90}, {0, 0} };
static const Nota son_fallo[]   = { {196, 250}, {0, 0} };
static const Nota son_fin[]     = { {784, 120}, {0, 40}, {784, 120}, {1047, 300}, {0, 0} };

static const Nota *const sonidos[] = {
    [SON_INICIO]  = son_inicio,
    [SON_ACIERTO] = son_acierto,
    [SON_FALLO]   = son_fallo,
    [SON_FIN]     = son_fin,
};

static const Nota *nota;        /* nota que suena; NULL = en silencio */
static uint32_t    t_nota;      /* instante en que empezo */

/* Pone la frecuencia con un ciclo de trabajo del 50 %. Con hz = 0, silencio:
   la salida se queda a 0 y el transistor no conduce. */
static void tono(uint16_t hz)
{
    if (hz == 0U) {
        TIM3->CCR3 = 0;
        return;
    }
    uint32_t periodo = F_CONTADOR_HZ / hz;
    TIM3->ARR  = periodo - 1U;
    TIM3->CCR3 = periodo / 2U;
}

static void empezar_nota(const Nota *n)
{
    if (n->ms == 0U) {
        nota = NULL;
        tono(0);
        return;
    }
    nota   = n;
    t_nota = HAL_GetTick();
    tono(n->hz);
}

void buzzer_init(void)
{
    GPIO_InitTypeDef gpio = {0};

    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_TIM3_CLK_ENABLE();

    /* APB1 va dividido, asi que el reloj de TIM3 es el doble de PCLK1 */
    TIM3->PSC   = 2U * HAL_RCC_GetPCLK1Freq() / F_CONTADOR_HZ - 1U;
    TIM3->ARR   = 999;
    TIM3->CCR3  = 0;
    TIM3->CCMR2 = TIM_CCMR2_OC3M_2 | TIM_CCMR2_OC3M_1 | TIM_CCMR2_OC3PE; /* PWM 1 */
    TIM3->CCER  = TIM_CCER_CC3E;
    TIM3->EGR   = TIM_EGR_UG;                   /* carga PSC, ARR y CCR3 */
    TIM3->CR1   = TIM_CR1_ARPE | TIM_CR1_CEN;

    gpio.Pin       = GPIO_PIN_0;
    gpio.Mode      = GPIO_MODE_AF_PP;
    gpio.Pull      = GPIO_NOPULL;
    gpio.Speed     = GPIO_SPEED_FREQ_LOW;
    gpio.Alternate = GPIO_AF2_TIM3;
    HAL_GPIO_Init(GPIOB, &gpio);
}

void buzzer_sonar(Sonido s)
{
    empezar_nota(sonidos[s]);
}

void buzzer_actualizar(void)
{
    if (nota != NULL && HAL_GetTick() - t_nota >= nota->ms) {
        empezar_nota(nota + 1);
    }
}
