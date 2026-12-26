#ifndef ESTIMULOS_H
#define ESTIMULOS_H
#include <stdbool.h>
#include <stdint.h>

void     estimulos_semilla(uint32_t semilla);
uint32_t estimulos_entre(uint32_t min, uint32_t max);
uint8_t  estimulos_posicion(uint8_t n);
bool     estimulos_es_trampa(void);

#endif
