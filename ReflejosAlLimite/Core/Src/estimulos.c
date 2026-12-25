#include "estimulos.h"

#define PROB_TRAMPA 30

static uint32_t estado=1;
static uint8_t anterior=0xFF;
static uint32_t aleatorio(void)
{
	estado ^= estado <<13;
	estado ^= estado<<17;
	estado ^= estado<<5;
	return estado;
}

void estimulos_semilla(uint32_t semilla)
{
	estado=semilla ? semilla:1;
	anterior=0xFF;
}

uint32_t estimulos_posicion(uint8_t n)
{
	uint8_t p;
	do{
		p=(uint8_t)(aleatorio() % n);
	}
	while(p==anterior);
	anterior=p;
	return p;
}

bool estimulos_es_trampa(void)
{
	return estimulos_entre(1,100)<=PROB_TRAMPA;
}
