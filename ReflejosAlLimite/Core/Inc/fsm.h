#ifndef FSM_H
#define FSM_H

typedef enum {
    ST_MENU, ST_PREPARADO, ST_ESPERA, ST_ESTIMULO,
    ST_ACIERTO, ST_FALLO, ST_RESULTADO, ST_CLASIFICACION,
    NUM_ESTADOS
} Estado;

void   fsm_init(void);
void   fsm_ejecutar(void);
Estado fsm_estado(void);

#endif
