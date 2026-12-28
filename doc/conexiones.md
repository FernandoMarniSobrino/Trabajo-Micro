# Conexiones de entradas y salidas

Pines libres de la STM32F411E-DISCO: no coinciden con el audio, los sensores, el USB ni los LEDs de la placa.
Cada módulo configura los suyos en su función `_init()`. En el `.ioc` hay que dejarlos sin usar.

## Pulsadores (`botones.c`)

Cada pulsador va entre su pin y GND. No hace falta resistencia: se usa la de pull-up interna.

| Pulsador | Pin | Interrupción |
|---|---|---|
| Posición 0 | PE7 | EXTI7 |
| Posición 1 | PE8 | EXTI8 |
| Posición 2 | PE9 | EXTI9 |
| Posición 3 | PE10 | EXTI10 |
| Posición 4 | PE11 | EXTI11 |
| Posición 5 | PE12 | EXTI12 |
| START | PE13 | EXTI13 |
| MODE | PE14 | EXTI14 |

En el modo de dos jugadores, el jugador 1 usa las posiciones 0 a 2 y el jugador 2, las posiciones 3 a 5.

## LEDs bicolor (`leds.c`)

De cátodo común: la pata común va a GND y cada color, a su pin con una resistencia de 330 Ω.

| Posición | Verde | Rojo |
|---|---|---|
| 0 | PD0 | PD8 |
| 1 | PD1 | PD9 |
| 2 | PD2 | PD10 |
| 3 | PD3 | PD11 |
| 4 | PD6 | PC8 |
| 5 | PD7 | PC9 |

## Zumbador (`buzzer.c`)

Zumbador pasivo con un transistor NPN (por ejemplo, 2N2222), porque un pin no da corriente suficiente.

- PB0 (TIM3_CH3) → resistencia de 1 kΩ → base
- Emisor → GND
- Colector → terminal negativo del zumbador; el positivo, a 5 V
- Si el zumbador es magnético, diodo 1N4148 en paralelo con él, con el cátodo a 5 V

## Entradas analógicas (`adc.c`)

| Sensor | Pin | Conexión |
|---|---|---|
| Potenciómetro de 10 kΩ | PA1 (ADC1_IN1) | Extremos a 3 V y GND, cursor al pin |
| LDR | PA2 (ADC1_IN2) | LDR entre 3 V y el pin, y 10 kΩ entre el pin y GND |

**Alimentar los dos con 3 V, nunca con 5 V**: con la entrada en modo analógico, el pin no admite 5 V.
