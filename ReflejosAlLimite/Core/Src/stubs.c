#include "main.h"
#include "interfaces.h"

__weak void botones_init(void) {}
__weak bool botones_leer(Pulsacion *p)
{
    static bool antes = false;
    static uint32_t t_cambio = 0;
    bool ahora = HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_0) == GPIO_PIN_SET;
    if (ahora == antes || HAL_GetTick() - t_cambio < 30) return false;
    antes = ahora;
    t_cambio = HAL_GetTick();
    if (!ahora) return false;
    p->id = BTN_START;
    p->t_ms = t_cambio;
    return true;
}

__weak void botones_vaciar(void) {}
__weak void leds_apagar(void)
{
    HAL_GPIO_WritePin(GPIOD, GPIO_PIN_12 | GPIO_PIN_13 | GPIO_PIN_14 | GPIO_PIN_15,
                      GPIO_PIN_RESET);
}

__weak void leds_encender(uint8_t pos, LedColor color)
{
    (void)color;
    HAL_GPIO_WritePin(GPIOD, (uint16_t)(GPIO_PIN_12 << (pos % 4)), GPIO_PIN_SET);
}

__weak void buzzer_sonar(Sonido s){ (void)s; }
__weak void buzzer_actualizar(void) {}
__weak uint16_t adc_potenciometro(void){ return 2048; }
__weak bool adc_ldr_tapado(void){ return false; }
__weak void oled_init(void) {}
__weak void oled_menu(Modo m){ (void)m; }
__weak void oled_jugando(const Partida *p){ (void)p; }
__weak void oled_resultado(const Partida *p){ (void)p; }
__weak void oled_clasificacion(Modo m){ (void)m; }
__weak void ranking_init(void) {}
__weak void ranking_guardar(Modo m, uint32_t v){ (void)m; (void)v; }
