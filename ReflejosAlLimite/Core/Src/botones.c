/**
 * @file  botones.c
 * @brief 8 pulsadores por interrupcion (EXTI), con antirrebote y cola.
 *
 * Los pulsadores van a GND con la resistencia de pull-up interna: pulsado = 0.
 *
 * El juego mide reflejos, asi que la pulsacion se acepta en el primer flanco y
 * se guarda su instante. El antirrebote se aplica al soltar: el boton no vuelve
 * a estar listo hasta llevar T_REBOTE_MS a 1 sin cambios.
 */
#include "main.h"
#include "interfaces.h"

#define NUM_BOTONES  8U
#define T_REBOTE_MS  30U
#define TAM_COLA     16U

/* El indice es el id: 0 a 5 = posiciones, 6 = BTN_START, 7 = BTN_MODE */
static const uint16_t pines[NUM_BOTONES] = {
    GPIO_PIN_7,  GPIO_PIN_8,  GPIO_PIN_9,  GPIO_PIN_10,
    GPIO_PIN_11, GPIO_PIN_12, GPIO_PIN_13, GPIO_PIN_14
};

/* Compartidas entre la interrupcion y el bucle principal */
static volatile bool     pulsado[NUM_BOTONES];
static volatile uint32_t t_flanco[NUM_BOTONES];   /* ultimo cambio del pin */

static volatile Pulsacion cola[TAM_COLA];
static volatile uint8_t   escritura;    /* solo la cambia la interrupcion */
static volatile uint8_t   lectura;      /* solo la cambia el bucle principal */

void botones_init(void)
{
    GPIO_InitTypeDef gpio = {0};

    __HAL_RCC_GPIOE_CLK_ENABLE();
    gpio.Mode = GPIO_MODE_IT_RISING_FALLING;
    gpio.Pull = GPIO_PULLUP;
    for (uint8_t i = 0; i < NUM_BOTONES; i++) {
        gpio.Pin = pines[i];
        HAL_GPIO_Init(GPIOE, &gpio);
        /* Se dan por pulsados: quedan listos tras T_REBOTE_MS sueltos */
        pulsado[i]  = true;
        t_flanco[i] = HAL_GetTick();
        __HAL_GPIO_EXTI_CLEAR_IT(pines[i]);
    }

    HAL_NVIC_SetPriority(EXTI9_5_IRQn, 0, 1);
    HAL_NVIC_EnableIRQ(EXTI9_5_IRQn);
    HAL_NVIC_SetPriority(EXTI15_10_IRQn, 0, 1);
    HAL_NVIC_EnableIRQ(EXTI15_10_IRQn);
}

static void encolar(uint8_t id, uint32_t t_ms)
{
    uint8_t siguiente = (uint8_t)((escritura + 1U) % TAM_COLA);
    if (siguiente == lectura) return;       /* cola llena: se descarta */
    cola[escritura].id   = id;
    cola[escritura].t_ms = t_ms;
    escritura = siguiente;
}

/* La llama el HAL desde la interrupcion en cada cambio de un pulsador */
void HAL_GPIO_EXTI_Callback(uint16_t pin)
{
    uint32_t ahora = HAL_GetTick();
    for (uint8_t i = 0; i < NUM_BOTONES; i++) {
        if (pines[i] != pin) continue;
        t_flanco[i] = ahora;
        if (!pulsado[i]) {      /* estaba suelto: es una pulsacion nueva */
            pulsado[i] = true;
            encolar(i, ahora);
        }
    }
}

void EXTI9_5_IRQHandler(void)
{
    for (uint8_t i = 0; i < 3U; i++) HAL_GPIO_EXTI_IRQHandler(pines[i]);
}

void EXTI15_10_IRQHandler(void)
{
    for (uint8_t i = 3; i < NUM_BOTONES; i++) HAL_GPIO_EXTI_IRQHandler(pines[i]);
}

/* Marca como sueltos los botones que ya han dejado de rebotar */
static void revisar_sueltos(void)
{
    for (uint8_t i = 0; i < NUM_BOTONES; i++) {
        __disable_irq();        /* que no llegue un flanco a mitad */
        if (pulsado[i] &&
            HAL_GPIO_ReadPin(GPIOE, pines[i]) == GPIO_PIN_SET &&
            HAL_GetTick() - t_flanco[i] >= T_REBOTE_MS) {
            pulsado[i] = false;
        }
        __enable_irq();
    }
}

bool botones_leer(Pulsacion *p)
{
    revisar_sueltos();
    if (lectura == escritura) return false;
    p->id   = cola[lectura].id;
    p->t_ms = cola[lectura].t_ms;
    lectura = (uint8_t)((lectura + 1U) % TAM_COLA);
    return true;
}

void botones_vaciar(void)
{
    lectura = escritura;
}
