#ifndef MODOS_H
#define MODOS_H
#include "interfaces.h"

typedef enum{ V_NADA, V_ACIERTO, V_FALLO } Veredicto;

void      modos_iniciar(Partida *p, Modo m, uint16_t pot);
void      modos_nuevo_estimulo(Partida *p);
void      modos_mostrar_estimulo(const Partida *p);
uint32_t  modos_ventana_ms(const Partida *p);
Veredicto modos_pulsacion(Partida *p, uint8_t boton, uint32_t reaccion_ms);
Veredicto modos_timeout(Partida *p);
bool      modos_terminada(const Partida *p, uint32_t t_jugado_ms);
void      modos_guardar(const Partida *p);

#endif
