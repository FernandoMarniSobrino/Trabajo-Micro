/**
 * @file  oled.h
 * @brief Pantalla OLED SSD1306 de 128x64 por I2C y pantallas del juego.
 *
 * Se dibuja en una copia en RAM y OLED_Actualizar() la envia entera
 * (unos 25 ms a 400 kHz). Las OLED_PantallaX() ya la envian: llamarlas solo al
 * cambiar de estado, nunca mientras se espera la reaccion de un jugador.
 */
#ifndef OLED_H
#define OLED_H

#include <stdbool.h>
#include <stdint.h>
#include "ranking.h"

#define OLED_ANCHO  128U
#define OLED_ALTO   64U

/* --- Driver --- */

/** @brief Configura la pantalla y la borra. false si no responde. */
bool OLED_Init(void);
/** @brief Borra la copia en RAM (no envia nada). */
void OLED_Limpiar(void);
/** @brief Escribe texto en la copia en RAM. Cada letra ocupa 6x8 * escala. */
void OLED_Texto(uint8_t x, uint8_t y, const char *texto, uint8_t escala);
/** @brief Envia la copia en RAM a la pantalla. false si falla el bus. */
bool OLED_Actualizar(void);

/* --- Pantallas del juego (modo: 0 a 3) --- */

/** @brief Menu con los modos y el seleccionado marcado. */
void OLED_PantallaMenu(uint8_t modo);
/** @brief Ronda en curso y marcador. */
void OLED_PantallaRonda(uint8_t ronda, uint32_t puntos);
/** @brief Resultado final. puesto: el que devuelve Ranking_Insertar(). */
void OLED_PantallaResultado(uint8_t modo, uint32_t marca, int puesto);
/** @brief Clasificacion del modo. */
void OLED_PantallaRanking(uint8_t modo);

#endif /* OLED_H */
