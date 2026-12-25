/**
 * @file  ranking.h
 * @brief Clasificacion de los mejores jugadores de cada modo, guardada en EEPROM.
 */
#ifndef RANKING_H
#define RANKING_H

#include <stdbool.h>
#include <stdint.h>

#define RANKING_MODOS  4U   /* modos de juego: 0 a 3 */
#define RANKING_N      5U   /* puestos por modo */

/* Criterio de clasificacion de un modo. */
typedef enum {
    ORDEN_PUNTOS,           /* gana la marca mayor */
    ORDEN_TIEMPO            /* gana la marca menor (ms) */
} Orden_t;

typedef struct {
    char     nombre[4];     /* 3 iniciales + '\0'. Puesto vacio: nombre[0] == '\0' */
    uint32_t marca;         /* puntos o milisegundos, segun el modo */
} Entrada_t;

/**
 * @brief  Carga las clasificaciones. Si una no es valida (primer arranque), la vacia.
 * @return true si la EEPROM responde. Si es false se puede jugar, pero sin guardar.
 */
bool Ranking_Init(void);

/**
 * @brief  Inserta una marca en su puesto y guarda la tabla del modo.
 * @return Puesto conseguido (1 a RANKING_N), o -1 si no entra o el modo no existe.
 */
int Ranking_Insertar(uint8_t modo, const Entrada_t *e);

/** @brief Tabla ordenada del modo (RANKING_N entradas), o NULL si no existe. */
const Entrada_t *Ranking_Obtener(uint8_t modo);

/** @brief Indica si el modo se clasifica por puntos o por tiempo. */
Orden_t Ranking_Orden(uint8_t modo);

/** @brief Vacia las clasificaciones de todos los modos. false si no se guarda. */
bool Ranking_Borrar(void);

#endif /* RANKING_H */
