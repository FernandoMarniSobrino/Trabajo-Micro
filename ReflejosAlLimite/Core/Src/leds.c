/**
 * @file  leds.c
 * @brief 6 LEDs bicolor (verde/rojo) de catodo comun, uno por posicion.
 *
 * Cada color tiene su pin y se enciende con un 1. En una posicion solo puede
 * haber un color encendido a la vez.
 */
#include "main.h"
#include "interfaces.h"

typedef struct {
    GPIO_TypeDef *puerto;
    uint16_t      pin;
} PinLed;

/* Indices: [posicion][color], con LED_VERDE = 0 y LED_ROJO = 1 */
static const PinLed leds[NUM_POS][2] = {
    { { GPIOD, GPIO_PIN_0 }, { GPIOD, GPIO_PIN_8  } },
    { { GPIOD, GPIO_PIN_1 }, { GPIOD, GPIO_PIN_9  } },
    { { GPIOD, GPIO_PIN_2 }, { GPIOD, GPIO_PIN_10 } },
    { { GPIOD, GPIO_PIN_3 }, { GPIOD, GPIO_PIN_11 } },
    { { GPIOD, GPIO_PIN_6 }, { GPIOC, GPIO_PIN_8  } },
    { { GPIOD, GPIO_PIN_7 }, { GPIOC, GPIO_PIN_9  } },
};

static void escribir(uint8_t pos, LedColor color, GPIO_PinState valor)
{
    HAL_GPIO_WritePin(leds[pos][color].puerto, leds[pos][color].pin, valor);
}

void leds_init(void)
{
    GPIO_InitTypeDef gpio = {0};

    __HAL_RCC_GPIOC_CLK_ENABLE();
    __HAL_RCC_GPIOD_CLK_ENABLE();
    leds_apagar();      /* antes de ser salidas, para que no parpadeen */

    gpio.Mode  = GPIO_MODE_OUTPUT_PP;
    gpio.Pull  = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_LOW;
    for (uint8_t pos = 0; pos < NUM_POS; pos++) {
        gpio.Pin = leds[pos][LED_VERDE].pin;
        HAL_GPIO_Init(leds[pos][LED_VERDE].puerto, &gpio);
        gpio.Pin = leds[pos][LED_ROJO].pin;
        HAL_GPIO_Init(leds[pos][LED_ROJO].puerto, &gpio);
    }
}

void leds_apagar(void)
{
    for (uint8_t pos = 0; pos < NUM_POS; pos++) {
        escribir(pos, LED_VERDE, GPIO_PIN_RESET);
        escribir(pos, LED_ROJO, GPIO_PIN_RESET);
    }
}

void leds_encender(uint8_t pos, LedColor color)
{
    if (pos >= NUM_POS) return;
    escribir(pos, (color == LED_VERDE) ? LED_ROJO : LED_VERDE, GPIO_PIN_RESET);
    escribir(pos, color, GPIO_PIN_SET);
}
