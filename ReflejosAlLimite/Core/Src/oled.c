/**
 * @file  oled.c
 * @brief Pantalla OLED SSD1306 de 128x64 por I2C y pantallas del juego.
 */
#include "oled.h"
#include "main.h"
#include "fuente.h"
#include <stdio.h>
#include <string.h>

/* Direccion 0x3C (algunos modulos usan 0x3D). */
#define OLED_DIR_I2C     (0x3CU << 1)
#define OLED_TIMEOUT_MS  200U
#define CTRL_COMANDO     0x00U   /* lo que sigue son comandos */
#define CTRL_DATOS       0x40U   /* lo que sigue son pixeles */

#define ANCHO_LETRA      6U      /* 5 columnas + 1 de separacion */
#define LETRAS_LINEA     22U     /* 21 letras + '\0' */

extern I2C_HandleTypeDef hi2c1;

/* >>> CONFIGURAR: nombre de cada modo (18 letras como maximo, sin tildes) <<< */
static const char *const nombre_modo[RANKING_MODOS] = {
    "MODO 1", "MODO 2", "MODO 3", "MODO 4"
};

/* Copia de la pantalla: cada byte son 8 pixeles en vertical (bit 0 arriba). */
static uint8_t buffer[OLED_ANCHO * OLED_ALTO / 8U];

/* ------------------------------ Driver ------------------------------ */

static bool EnviarComandos(const uint8_t *comandos, uint16_t n)
{
    return HAL_I2C_Mem_Write(&hi2c1, OLED_DIR_I2C, CTRL_COMANDO, I2C_MEMADD_SIZE_8BIT,
                             (uint8_t *)comandos, n, OLED_TIMEOUT_MS) == HAL_OK;
}

static void EncenderPixel(uint16_t x, uint16_t y)
{
    if ((x < OLED_ANCHO) && (y < OLED_ALTO)) {
        buffer[x + ((y / 8U) * OLED_ANCHO)] |= (uint8_t)(1U << (y % 8U));
    }
}

/* Dibuja un cuadrado de escala x escala por cada pixel de la letra. */
static void DibujarLetra(uint16_t x, uint16_t y, char c, uint8_t escala)
{
    if ((c >= 'a') && (c <= 'z')) {
        c = (char)(c - 'a' + 'A');          /* la fuente solo tiene mayusculas */
    }
    if ((c < FUENTE_PRIMERA) || (c > FUENTE_ULTIMA)) {
        c = '?';
    }

    const uint8_t *columnas = fuente[c - FUENTE_PRIMERA];

    for (uint16_t px = 0; px < FUENTE_ANCHO * escala; px++) {
        for (uint16_t py = 0; py < 8U * escala; py++) {
            if ((columnas[px / escala] >> (py / escala)) & 1U) {
                EncenderPixel(x + px, y + py);
            }
        }
    }
}

bool OLED_Init(void)
{
    static const uint8_t inicio[] = {
        0xAE,         /* apagar mientras se configura */
        0xD5, 0x80,   /* frecuencia del oscilador */
        0xA8, 0x3F,   /* 64 lineas */
        0xD3, 0x00,   /* sin desplazamiento vertical */
        0x40,         /* linea inicial 0 */
        0x8D, 0x14,   /* activar la bomba de carga (alimentacion a 3,3 V) */
        0x20, 0x00,   /* direccionamiento horizontal */
        0xA1, 0xC8,   /* orientacion (0xA0 y 0xC0 para girarla 180 grados) */
        0xDA, 0x12,   /* pines COM para 128x64 */
        0x81, 0xCF,   /* contraste */
        0xD9, 0xF1,   /* precarga */
        0xDB, 0x40,   /* nivel VCOMH */
        0xA4, 0xA6,   /* mostrar la RAM, sin invertir */
        0xAF          /* encender */
    };

    OLED_Limpiar();
    return EnviarComandos(inicio, sizeof(inicio)) && OLED_Actualizar();
}

void OLED_Limpiar(void)
{
    memset(buffer, 0, sizeof(buffer));
}

void OLED_Texto(uint8_t x, uint8_t y, const char *texto, uint8_t escala)
{
    uint16_t cursor = x;

    while ((*texto != '\0') && (cursor < OLED_ANCHO)) {
        DibujarLetra(cursor, y, *texto, escala);
        cursor += (uint16_t)(ANCHO_LETRA * escala);
        texto++;
    }
}

bool OLED_Actualizar(void)
{
    static const uint8_t ventana[] = {
        0x21, 0, OLED_ANCHO - 1U,          /* columnas 0 a 127 */
        0x22, 0, (OLED_ALTO / 8U) - 1U     /* paginas 0 a 7 */
    };

    return EnviarComandos(ventana, sizeof(ventana)) &&
           (HAL_I2C_Mem_Write(&hi2c1, OLED_DIR_I2C, CTRL_DATOS, I2C_MEMADD_SIZE_8BIT,
                              buffer, sizeof(buffer), OLED_TIMEOUT_MS) == HAL_OK);
}

/* ------------------------ Pantallas del juego ------------------------ */

static void TextoCentrado(uint8_t y, const char *texto, uint8_t escala)
{
    size_t ancho = strlen(texto) * ANCHO_LETRA * escala;
    uint8_t x = (ancho < OLED_ANCHO) ? (uint8_t)((OLED_ANCHO - ancho) / 2U) : 0U;

    OLED_Texto(x, y, texto, escala);
}

static const char *Unidad(uint8_t modo)
{
    return (Ranking_Orden(modo) == ORDEN_TIEMPO) ? "MS" : "PTS";
}

void OLED_PantallaMenu(uint8_t modo)
{
    OLED_Limpiar();
    TextoCentrado(0, "REFLEJOS AL LIMITE", 1);
    for (uint8_t i = 0; i < RANKING_MODOS; i++) {
        uint8_t y = (uint8_t)(14U + (i * 10U));
        if (i == modo) {
            OLED_Texto(4, y, ">", 1);
        }
        OLED_Texto(16, y, nombre_modo[i], 1);
    }
    TextoCentrado(56, "START PARA JUGAR", 1);
    (void)OLED_Actualizar();
}

void OLED_PantallaRonda(uint8_t ronda, uint32_t puntos)
{
    char linea[LETRAS_LINEA];

    OLED_Limpiar();
    snprintf(linea, sizeof(linea), "RONDA %u", (unsigned)ronda);
    TextoCentrado(4, linea, 2);
    TextoCentrado(30, "PUNTOS", 1);
    snprintf(linea, sizeof(linea), "%lu", (unsigned long)puntos);
    TextoCentrado(44, linea, 2);
    (void)OLED_Actualizar();
}

void OLED_PantallaResultado(uint8_t modo, uint32_t marca, int puesto)
{
    char linea[LETRAS_LINEA];

    OLED_Limpiar();
    TextoCentrado(0, "RESULTADO", 1);
    snprintf(linea, sizeof(linea), "%lu %s", (unsigned long)marca, Unidad(modo));
    TextoCentrado(20, linea, (strlen(linea) <= 10U) ? 2 : 1);
    if (puesto > 0) {
        snprintf(linea, sizeof(linea), "PUESTO %d", puesto);
        TextoCentrado(48, linea, 1);
    } else {
        TextoCentrado(48, "FUERA DEL RANKING", 1);
    }
    (void)OLED_Actualizar();
}

void OLED_PantallaRanking(uint8_t modo)
{
    const Entrada_t *tabla = Ranking_Obtener(modo);
    char linea[LETRAS_LINEA];

    if (tabla == NULL) {
        return;
    }

    OLED_Limpiar();
    TextoCentrado(0, nombre_modo[modo], 1);
    for (uint8_t i = 0; i < RANKING_N; i++) {
        if (tabla[i].nombre[0] == '\0') {
            snprintf(linea, sizeof(linea), "%u. ---", i + 1U);
        } else {
            snprintf(linea, sizeof(linea), "%u. %-3s %6lu %s", i + 1U, tabla[i].nombre,
                     (unsigned long)tabla[i].marca, Unidad(modo));
        }
        OLED_Texto(8, (uint8_t)(14U + (i * 10U)), linea, 1);
    }
    (void)OLED_Actualizar();
}
