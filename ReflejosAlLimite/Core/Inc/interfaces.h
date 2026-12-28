#ifndef INTERFACES_H
#define INTERFACES_H
#include <stdbool.h>
#include <stdint.h>

#define NUM_POS 6
#define BTN_START 6
#define BTN_MODE 7

typedef enum {MODO_INDIVIDUAL, MODO_DOS_JUG, MODO_TRAMPA, MODO_CONTRARRELOJ, NUM_MODOS} Modo;
typedef enum {LED_VERDE, LED_ROJO} LedColor;
typedef enum {SON_INICIO, SON_ACIERTO, SON_FALLO, SON_FIN} Sonido;

typedef struct {uint8_t id; uint32_t t_ms;} Pulsacion;
typedef struct {Modo modo; uint8_t ronda, total_rondas;  uint8_t posicion; bool es_trampa; uint32_t t_total_ms; uint16_t aciertos, intentos; uint8_t puntos[2]; uint32_t duracion_ms; bool superado;
}Partida;

void botones_init(void);
bool botones_leer(Pulsacion *p);
void botones_vaciar(void);
void leds_init(void);
void leds_apagar(void);
void leds_encender(uint8_t pos, LedColor color);
void buzzer_init(void);
void buzzer_sonar(Sonido s);
void buzzer_actualizar(void);
void adc_init(void);
uint16_t adc_potenciometro(void);
bool adc_ldr_tapado(void);

void oled_init(void);
void oled_menu(Modo m);
void oled_jugando(const Partida *p);
void oled_resultado(const Partida *p);
void oled_clasificacion(Modo m);
void ranking_init(void);
void ranking_guardar(Modo m, uint32_t valor);

#endif



