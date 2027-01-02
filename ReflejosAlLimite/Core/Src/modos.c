#include <string.h>
#include "modos.h"
#include "estimulos.h"

#define RONDAS_INDIVIDUAL 10
#define RONDAS_DOS_JUG 7
#define RONDAS_TRAMPA 10
#define PENALIZACION_MS 500
#define TIMEOUT_MS 3000

static uint32_t escalar(uint16_t pot, uint32_t min, uint32_t max)
{
	return min+((max-min)*pot)/4095u;
}

static uint32_t ventana = 1500;

void modos_iniciar(Partida *p, Modo m, uint16_t pot)
{
	static const uint8_t rondas[NUM_MODOS]= {RONDAS_INDIVIDUAL, RONDAS_DOS_JUG, RONDAS_TRAMPA,0};
	memset(p,0,sizeof *p);
	p->modo=m;
	p->total_rondas=rondas[m];
	p->superado=true;
	p->duracion_ms=escalar(pot,15000,60000);
	ventana=2000-escalar(pot,0,1400);
}

void modos_nuevo_estimulo(Partida *p){
	p->posicion=estimulos_posicion(p->modo==MODO_DOS_JUG ? 3:NUM_POS);
	p->es_trampa=(p->modo==MODO_TRAMPA) && estimulos_es_trampa();
	p->ronda++;
}

void modos_mostrar_estimulo(const Partida *p){
	leds_apagar();
	leds_encender(p->posicion,p->es_trampa ? LED_ROJO : LED_VERDE);
	if(p->modo==MODO_DOS_JUG)
		leds_encender(p->posicion + 3,LED_VERDE);
}

uint32_t modos_ventana_ms(const Partida *p){
	return(p->modo==MODO_INDIVIDUAL) ? TIMEOUT_MS : ventana;
}

static Veredicto pulsacion_individual(Partida *p, uint8_t boton, uint32_t t){
	if(boton != p->posicion){
		p->t_total_ms += PENALIZACION_MS;
		p->intentos++;
		buzzer_sonar(SON_FALLO);
		return V_NADA;
	}
	p->t_total_ms += t;
	p->intentos++;
	p->aciertos++;
	return V_ACIERTO;
}

static Veredicto pulsacion_dos_jug(Partida *p, uint8_t boton){
	uint8_t jugador=boton/3;
	if(boton % 3== p->posicion){
		p->puntos[jugador]++;
		return V_ACIERTO;
	}
	p->puntos[1-jugador]++;
	return V_FALLO;
}

static Veredicto pulsacion_trampa(Partida *p, uint8_t boton, uint32_t t){
	p->intentos++;
	if(p->es_trampa || boton != p->posicion){
		p->superado=false;
		return V_FALLO;
	}
	p->t_total_ms += t;
	p->aciertos++;
	return V_ACIERTO;
}

static Veredicto pulsacion_contrarreloj(Partida *p, uint8_t boton){
	p->intentos++;
	if(boton != p->posicion){
		return V_FALLO;
	}
	p->aciertos++;
	return V_ACIERTO;
}

Veredicto modos_pulsacion(Partida *p, uint8_t boton, uint32_t reaccion_ms){
	if(boton >= NUM_POS) return V_NADA;
	switch(p->modo){
	case MODO_INDIVIDUAL: return pulsacion_individual(p,boton,reaccion_ms);
	case MODO_DOS_JUG: return pulsacion_dos_jug(p,boton);
	case MODO_TRAMPA: return pulsacion_trampa(p,boton,reaccion_ms);
	case MODO_CONTRARRELOJ: return pulsacion_contrarreloj(p,boton);
	default: return V_NADA;
	}
}

Veredicto modos_timeout(Partida *p){
	switch(p->modo){
	case MODO_INDIVIDUAL:
		p->t_total_ms += TIMEOUT_MS;
		p->intentos++;
		return V_FALLO;
	case MODO_TRAMPA:
		if(p->es_trampa) return V_ACIERTO;
		p->intentos++;
		p->superado=false;
		return V_FALLO;
	case MODO_CONTRARRELOJ:
		p->intentos++;
		return V_FALLO;
	default:
		return V_FALLO;
	}
}

bool modos_terminada(const Partida *p, uint32_t t_jugado_ms){
	if(p->modo == MODO_CONTRARRELOJ) return t_jugado_ms >= p->duracion_ms;
	if(p->modo == MODO_TRAMPA && !p->superado) return true;
	return p->ronda >= p->total_rondas;
}

void modos_guardar(const Partida *p){
	if(p->modo == MODO_INDIVIDUAL) ranking_guardar(p->modo, p->t_total_ms);
	if(p->modo == MODO_CONTRARRELOJ) ranking_guardar(p->modo, p->aciertos);
}

