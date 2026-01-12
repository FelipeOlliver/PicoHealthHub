#ifndef ADC_FILTERS_H
#define ADC_FILTERS_H

#include <stdint.h>
#include <stdbool.h>

// Classificação do Sinal (Simulação Clínica)
typedef enum {
    SIGNAL_NOISE,       // Ruído ou sensor desconectado
    SIGNAL_GOOD,        // Batimento rítmico detectado
    SIGNAL_ATTENTION,   // Sinal fraco ou irregular
    SIGNAL_EMERGENCY    // "Flatline" (Ausência de pulso) ou Taquicardia extrema simulada
} signal_status_t;

/**
 * @brief Remove o componente DC (Centraliza o sinal no zero).
 * O ADC lê de 0 a 4095. O áudio oscila em torno de 2048.
 * Esta função traz a oscilação para +/- X.
 */
void filter_remove_dc_offset(uint16_t *input, int16_t *output, int length);

/**
 * @brief Aplica um filtro Passa-Baixa (Low Pass) simples.
 * Remove ruídos agudos (hiss) do microfone.
 */
void filter_low_pass(int16_t *buffer, int length);

/**
 * @brief Analisa o buffer processado e retorna o status clínico simulado.
 */
signal_status_t filter_analyze_signal(int16_t *buffer, int length);

#endif