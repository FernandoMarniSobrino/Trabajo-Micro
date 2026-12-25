/**
 * @file  eeprom.h
 * @brief Acceso a la memoria EEPROM I2C 24LC256 (32 KB, paginas de 64 bytes).
 */
#ifndef EEPROM_H
#define EEPROM_H

#include <stdbool.h>
#include <stdint.h>

#define EEPROM_TAM_PAGINA  64U
#define EEPROM_TAM_TOTAL   32768U

/**
 * @brief  Lee n bytes a partir de la direccion dir.
 * @return true si la lectura es correcta; false si falla el bus o se sale de rango.
 */
bool EEPROM_Leer(uint16_t dir, uint8_t *datos, uint16_t n);

/**
 * @brief  Escribe n bytes a partir de dir, troceando por paginas si hace falta.
 * @return true si todo se ha grabado; false si falla el bus o se sale de rango.
 * @note   Bloquea hasta 5 ms por pagina. No llamar desde una interrupcion.
 */
bool EEPROM_Escribir(uint16_t dir, const uint8_t *datos, uint16_t n);

#endif /* EEPROM_H */
