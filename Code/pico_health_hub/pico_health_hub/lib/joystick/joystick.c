#include "joystick.h"
#include "hardware/adc.h"
#include <stdlib.h> // Para abs()

// Definições de Hardware (Baseado no seu código)
#define PIN_JOYSTICK_X 27 // ADC1
#define PIN_JOYSTICK_Y 26 // ADC0

// Constantes de Calibração (Do seu código)
const int CENTER_X = 2150;
const int CENTER_Y = 1954;
const int DEAD_ZONE = 150;

// Função auxiliar de mapeamento (Arduino style)
static long map_val(long x, long in_min, long in_max, long out_min, long out_max) {
    return (x - in_min) * (out_max - out_min) / (in_max - in_min) + out_min;
}

void joystick_init(void) {
    adc_init();
    adc_gpio_init(PIN_JOYSTICK_X);
    adc_gpio_init(PIN_JOYSTICK_Y);
}

void joystick_read(joystick_data_t *result) {
    // IMPORTANTE: Se usar RTOS e Microfone, o ADC deve ser protegido por Mutex antes de chamar esta função!
    
    // Leitura do Eixo Y (ADC0 - GP26)
    adc_select_input(0); 
    result->raw_y = adc_read();

    // Leitura do Eixo X (ADC1 - GP27)
    adc_select_input(1);
    result->raw_x = adc_read();

    // --- Processamento do Eixo X ---
    if (abs((int)result->raw_x - CENTER_X) < DEAD_ZONE) {
        result->x = 0;
    } else {
        // Mapeia 0-4095 para -100 a 100
        result->x = map_val(result->raw_x, 0, 4095, -100, 100);
    }

    // --- Processamento do Eixo Y ---
    if (abs((int)result->raw_y - CENTER_Y) < DEAD_ZONE) {
        result->y = 0;
    } else {
        // Mapeia 0-4095 para 100 a -100 (Invertido, conforme seu código)
        result->y = map_val(result->raw_y, 0, 4095, 100, -100);
    }
}