/**
 * @file  ranking.c
 * @brief Clasificacion de los mejores jugadores de cada modo.
 *
 * Cada modo ocupa una pagina de la EEPROM (direccion = modo * 64), con una
 * cabecera que permite saber si el contenido es valido.
 */
#include "ranking.h"
#include "eeprom.h"
#include <stddef.h>
#include <string.h>

#define NUMERO_MAGICO  0x5E1FU
#define VERSION_TABLA  1U

/* >>> CONFIGURAR: criterio de cada modo de juego <<< */
static const Orden_t orden_modo[RANKING_MODOS] = {
    ORDEN_PUNTOS, ORDEN_PUNTOS, ORDEN_PUNTOS, ORDEN_PUNTOS
};

typedef struct {
    uint16_t  magico;
    uint8_t   version;
    uint8_t   orden;                /* si cambia el criterio, la tabla no vale */
    uint32_t  suma;                 /* comprobacion de las entradas */
    Entrada_t entradas[RANKING_N];
} Tabla_t;

_Static_assert(sizeof(Tabla_t) <= EEPROM_TAM_PAGINA, "La tabla no cabe en una pagina");

static Tabla_t tablas[RANKING_MODOS];

/* Suma de comprobacion: detecta datos corruptos o escrituras a medias. */
static uint32_t CalcularSuma(const Tabla_t *t)
{
    const uint8_t *p = (const uint8_t *)t->entradas;
    uint32_t suma = 0U;

    for (size_t i = 0; i < sizeof(t->entradas); i++) {
        suma = (suma * 31U) + p[i];
    }
    return suma;
}

static bool TablaValida(uint8_t modo)
{
    const Tabla_t *t = &tablas[modo];

    return (t->magico == NUMERO_MAGICO) && (t->version == VERSION_TABLA) &&
           (t->orden == (uint8_t)orden_modo[modo]) && (t->suma == CalcularSuma(t));
}

static bool Guardar(uint8_t modo)
{
    Tabla_t *t = &tablas[modo];

    t->magico  = NUMERO_MAGICO;
    t->version = VERSION_TABLA;
    t->orden   = (uint8_t)orden_modo[modo];
    t->suma    = CalcularSuma(t);
    return EEPROM_Escribir((uint16_t)(modo * EEPROM_TAM_PAGINA),
                           (const uint8_t *)t, sizeof(*t));
}

static bool Vaciar(uint8_t modo)
{
    memset(&tablas[modo], 0, sizeof(tablas[modo]));
    return Guardar(modo);
}

/* true si la marca nueva supera a la del puesto. En empate gana la mas antigua. */
static bool EsMejor(uint8_t modo, uint32_t nueva, const Entrada_t *puesto)
{
    if (puesto->nombre[0] == '\0') {
        return true;
    }
    return (orden_modo[modo] == ORDEN_TIEMPO) ? (nueva < puesto->marca)
                                              : (nueva > puesto->marca);
}

bool Ranking_Init(void)
{
    bool ok = true;

    for (uint8_t modo = 0; modo < RANKING_MODOS; modo++) {
        if (!EEPROM_Leer((uint16_t)(modo * EEPROM_TAM_PAGINA),
                         (uint8_t *)&tablas[modo], sizeof(tablas[modo]))) {
            /* Fallo del bus: tabla vacia solo en RAM, sin tocar lo guardado. */
            memset(&tablas[modo], 0, sizeof(tablas[modo]));
            ok = false;
        } else if (!TablaValida(modo)) {
            ok = Vaciar(modo) && ok;
        }
    }
    return ok;
}

int Ranking_Insertar(uint8_t modo, const Entrada_t *e)
{
    if ((modo >= RANKING_MODOS) || (e == NULL) || (e->nombre[0] == '\0')) {
        return -1;
    }

    Entrada_t *tabla = tablas[modo].entradas;
    uint8_t puesto = 0U;

    while ((puesto < RANKING_N) && !EsMejor(modo, e->marca, &tabla[puesto])) {
        puesto++;
    }
    if (puesto == RANKING_N) {
        return -1;
    }

    /* Se baja un puesto a los siguientes; el ultimo sale de la tabla. */
    for (uint8_t i = RANKING_N - 1U; i > puesto; i--) {
        tabla[i] = tabla[i - 1U];
    }
    tabla[puesto] = *e;
    tabla[puesto].nombre[3] = '\0';

    (void)Guardar(modo);   /* si falla, la marca sigue visible hasta apagar */
    return (int)puesto + 1;
}

const Entrada_t *Ranking_Obtener(uint8_t modo)
{
    return (modo < RANKING_MODOS) ? tablas[modo].entradas : NULL;
}

Orden_t Ranking_Orden(uint8_t modo)
{
    return (modo < RANKING_MODOS) ? orden_modo[modo] : ORDEN_PUNTOS;
}

bool Ranking_Borrar(void)
{
    bool ok = true;

    for (uint8_t modo = 0; modo < RANKING_MODOS; modo++) {
        ok = Vaciar(modo) && ok;
    }
    return ok;
}
