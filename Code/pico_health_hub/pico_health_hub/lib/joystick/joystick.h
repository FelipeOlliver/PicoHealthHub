#ifndef JOYSTICK_H
#define JOYSTICK_H

#include "pico/stdlib.h"

// Estrutura para facilitar o retorno dos dois eixos
typedef struct {
    int16_t x; // Valor de -100 a 100
    int16_t y; // Valor de -100 a 100
    uint16_t raw_x; // Valor bruto (opcional, para debug)
    uint16_t raw_y; // Valor bruto (opcional, para debug)
} joystick_data_t;

/**
 * @brief Inicializa o ADC e os pinos do Joystick.
 */
void joystick_init(void);

/**
 * @brief Lê os valores do joystick, aplica deadzone e mapeamento.
 * @param result Ponteiro para a estrutura onde os dados serão salvos.
 */
void joystick_read(joystick_data_t *result);

#endif