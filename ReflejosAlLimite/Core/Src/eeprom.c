/**
 * @file  eeprom.c
 * @brief Acceso a la memoria EEPROM I2C 24LC256.
 */
#include "eeprom.h"
#include "main.h"

/* Direccion 0x50 con A0, A1 y A2 a GND. El HAL la quiere desplazada un bit. */
#define EEPROM_DIR_I2C      (0x50U << 1)
#define EEPROM_TIMEOUT_MS   100U
#define EEPROM_GRABACION_MS 10U   /* el fabricante garantiza 5 ms como maximo */

extern I2C_HandleTypeDef hi2c1;

/* Comprueba que el bloque [dir, dir + n) cabe en la memoria. */
static bool RangoValido(uint16_t dir, uint16_t n)
{
    return ((uint32_t)dir + n) <= EEPROM_TAM_TOTAL;
}

/* Mientras graba, la memoria no responde. Se pregunta hasta que conteste. */
static bool EsperarGrabacion(void)
{
    uint32_t inicio = HAL_GetTick();

    do {
        if (HAL_I2C_IsDeviceReady(&hi2c1, EEPROM_DIR_I2C, 1, 2) == HAL_OK) {
            return true;
        }
    } while ((HAL_GetTick() - inicio) <= EEPROM_GRABACION_MS);

    return false;
}

bool EEPROM_Leer(uint16_t dir, uint8_t *datos, uint16_t n)
{
    if (!RangoValido(dir, n)) {
        return false;
    }
    if (n == 0U) {
        return true;
    }
    return HAL_I2C_Mem_Read(&hi2c1, EEPROM_DIR_I2C, dir, I2C_MEMADD_SIZE_16BIT,
                            datos, n, EEPROM_TIMEOUT_MS) == HAL_OK;
}

bool EEPROM_Escribir(uint16_t dir, const uint8_t *datos, uint16_t n)
{
    if (!RangoValido(dir, n)) {
        return false;
    }

    while (n > 0U) {
        /* Bytes que quedan hasta el final de la pagina actual. */
        uint16_t trozo = EEPROM_TAM_PAGINA - (dir % EEPROM_TAM_PAGINA);
        if (trozo > n) {
            trozo = n;
        }

        if (HAL_I2C_Mem_Write(&hi2c1, EEPROM_DIR_I2C, dir, I2C_MEMADD_SIZE_16BIT,
                              (uint8_t *)datos, trozo, EEPROM_TIMEOUT_MS) != HAL_OK) {
            return false;
        }
        if (!EsperarGrabacion()) {
            return false;
        }

        dir   += trozo;
        datos += trozo;
        n     -= trozo;
    }
    return true;
}
