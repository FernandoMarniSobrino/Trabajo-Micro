#include "main.h"
#include "fsm.h"
#include "modos.h"
#include "estimulos.h"

#define T_PREPARADO_MS      2000
#define T_FEEDBACK_MS        400
#define T_ESPERA_MIN_MS      500
#define T_ESPERA_MAX_MS     1500
#define T_RESULTADO_MS      5000
#define T_CLASIFICACION_MS  8000

typedef struct {
    bool      hay_pulsacion;
    Pulsacion btn;
    bool      ldr_flanco;
    uint32_t  ahora;
} Entradas;

static Estado   estado;
static uint32_t t_entrada;
static uint32_t t_inicio;
static Modo     modo_sel = MODO_INDIVIDUAL;
static Partida  partida;

static void entrar_menu(void){ leds_apagar(); oled_menu(modo_sel); }

static void entrar_preparado(void)
{
    modos_iniciar(&partida, modo_sel, adc_potenciometro());
    leds_apagar();
    buzzer_sonar(SON_INICIO);
    oled_jugando(&partida);
}

static uint32_t t_espera;

static void entrar_espera(void)
{
    leds_apagar();
    oled_jugando(&partida);
    t_espera = estimulos_entre(T_ESPERA_MIN_MS, T_ESPERA_MAX_MS);
}

static void entrar_estimulo(void)
{
    modos_nuevo_estimulo(&partida);
    botones_vaciar();
    modos_mostrar_estimulo(&partida);
}

static void entrar_acierto(void){ leds_apagar(); buzzer_sonar(SON_ACIERTO); }
static void entrar_fallo(void){ leds_apagar(); buzzer_sonar(SON_FALLO); }

static void entrar_resultado(void)
{
    leds_apagar();
    buzzer_sonar(SON_FIN);
    oled_resultado(&partida);
    if (partida.superado) modos_guardar(&partida);
}

static void entrar_clasificacion(void){ oled_clasificacion(partida.modo); }

static Estado trans_menu(const Entradas *e)
{
    if (e->hay_pulsacion && e->btn.id == BTN_MODE) {
        modo_sel = (Modo)((modo_sel + 1) % NUM_MODOS);
        oled_menu(modo_sel);
    }
    if ((e->hay_pulsacion && e->btn.id == BTN_START) || e->ldr_flanco) {
        estimulos_semilla(e->ahora ^ DWT->CYCCNT);  /* el instante es azar */
        return ST_PREPARADO;
    }
    return ST_MENU;
}

static Estado trans_preparado(const Entradas *e)
{
    if (e->ahora - t_entrada < T_PREPARADO_MS) return ST_PREPARADO;
    t_inicio = e->ahora;
    return ST_ESPERA;
}

static Estado trans_espera(const Entradas *e)
{
    if (modos_terminada(&partida, e->ahora - t_inicio) &&
        partida.modo == MODO_CONTRARRELOJ) return ST_RESULTADO;
    return (e->ahora - t_entrada >= t_espera) ? ST_ESTIMULO : ST_ESPERA;
}

static Estado segun_veredicto(Veredicto v)
{
    if (v == V_ACIERTO) return ST_ACIERTO;
    if (v == V_FALLO)   return ST_FALLO;
    return ST_ESTIMULO;
}

static Estado trans_estimulo(const Entradas *e)
{
    if (partida.modo == MODO_CONTRARRELOJ &&
        e->ahora - t_inicio >= partida.duracion_ms) return ST_RESULTADO;

    if (e->hay_pulsacion && e->btn.id < NUM_POS &&
        (int32_t)(e->btn.t_ms - t_entrada) >= 0)
        return segun_veredicto(
            modos_pulsacion(&partida, e->btn.id, e->btn.t_ms - t_entrada));

    if (e->ahora - t_entrada >= modos_ventana_ms(&partida))
        return segun_veredicto(modos_timeout(&partida));

    return ST_ESTIMULO;
}

static Estado trans_feedback(const Entradas *e)
{
    if (e->ahora - t_entrada < T_FEEDBACK_MS) return estado;
    return modos_terminada(&partida, e->ahora - t_inicio) ? ST_RESULTADO : ST_ESPERA;
}

static Estado trans_resultado(const Entradas *e)
{
    bool start = e->hay_pulsacion && e->btn.id == BTN_START;
    if (start || e->ahora - t_entrada >= T_RESULTADO_MS) {
        bool con_ranking = partida.modo == MODO_INDIVIDUAL ||
                           partida.modo == MODO_CONTRARRELOJ;
        return con_ranking ? ST_CLASIFICACION : ST_MENU;
    }
    return ST_RESULTADO;
}

static Estado trans_clasificacion(const Entradas *e)
{
    bool start = e->hay_pulsacion && e->btn.id == BTN_START;
    return (start || e->ahora - t_entrada >= T_CLASIFICACION_MS)
           ? ST_MENU : ST_CLASIFICACION;
}

static const struct {
    void   (*entrar)(void);
    Estado (*transicion)(const Entradas *);
} tabla[NUM_ESTADOS] = {
    [ST_MENU]          = { entrar_menu,          trans_menu          },
    [ST_PREPARADO]     = { entrar_preparado,     trans_preparado     },
    [ST_ESPERA]        = { entrar_espera,        trans_espera        },
    [ST_ESTIMULO]      = { entrar_estimulo,      trans_estimulo      },
    [ST_ACIERTO]       = { entrar_acierto,       trans_feedback      },
    [ST_FALLO]         = { entrar_fallo,         trans_feedback      },
    [ST_RESULTADO]     = { entrar_resultado,     trans_resultado     },
    [ST_CLASIFICACION] = { entrar_clasificacion, trans_clasificacion },
};

static void cambiar_a(Estado nuevo)
{
    estado = nuevo;
    tabla[estado].entrar();
    t_entrada = HAL_GetTick();
}

static Entradas leer_entradas(void)
{
    static bool ldr_antes = false;
    Entradas e = { 0 };
    e.hay_pulsacion = botones_leer(&e.btn);
    bool ldr = adc_ldr_tapado();
    e.ldr_flanco = ldr && !ldr_antes;
    ldr_antes = ldr;
    e.ahora = HAL_GetTick();
    return e;
}

void fsm_init(void)
{
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
    cambiar_a(ST_MENU);
}

void fsm_ejecutar(void)
{
    Entradas e = leer_entradas();
    Estado siguiente = tabla[estado].transicion(&e);
    if (siguiente != estado) cambiar_a(siguiente);
}

Estado fsm_estado(void){ return estado; }
