#include "adc_filters.h"
#include <stdlib.h> // Para abs()

// Definições de Limiares (Thresholds) - Ajuste experimentalmente
#define THRESHOLD_SILENCE 50    // Amplitude muito baixa (silêncio/flatline)
#define THRESHOLD_NOISE 300     // Amplitude muito alta (ruído de manuseio)
#define MIN_PEAKS_FOR_RHYTHM 2  // Mínimo de picos num buffer para considerar ritmo

void filter_remove_dc_offset(uint16_t *input, int16_t *output, int length) {
    long sum = 0;
    
    // 1. Calcula a média (Componente DC)
    for (int i = 0; i < length; i++) {
        sum += input[i];
    }
    int16_t average = sum / length;

    // 2. Subtrai a média de cada amostra
    for (int i = 0; i < length; i++) {
        output[i] = input[i] - average;
    }
}

void filter_low_pass(int16_t *buffer, int length) {
    // Filtro de Média Móvel Exponencial (Simples e Rápido)
    // y[i] = alpha * x[i] + (1-alpha) * y[i-1]
    // Alpha = 0.2 (Suavização forte)
    
    float filtered = buffer[0];
    for (int i = 0; i < length; i++) {
        filtered = 0.2f * buffer[i] + 0.8f * filtered;
        buffer[i] = (int16_t)filtered;
    }
}

signal_status_t filter_analyze_signal(int16_t *buffer, int length) {
    long energy = 0;
    int peaks = 0;
    int16_t max_amp = 0;

    // 1. Análise de Energia e Picos
    for (int i = 1; i < length - 1; i++) {
        // Energia (Soma dos valores absolutos)
        energy += abs(buffer[i]);
        
        // Encontra amplitude máxima
        if (abs(buffer[i]) > max_amp) max_amp = abs(buffer[i]);

        // Detector de pico simples (Zero-crossing ou inflexão)
        // Se valor atual é maior que vizinhos e acima de um limiar mínimo
        if (buffer[i] > buffer[i-1] && buffer[i] > buffer[i+1] && buffer[i] > 100) {
            peaks++;
        }
    }
    
    energy /= length; // Energia média por amostra

    // 2. Lógica de Classificação (Simulação)

    // CASO 1: EMERGENCY (Flatline)
    // Se a energia for quase zero, o coração parou ou sensor desconectou.
    if (energy < THRESHOLD_SILENCE) {
        return SIGNAL_EMERGENCY; 
    }

    // CASO 2: ATTENTION (Ruído excessivo ou sinal confuso)
    // Se a amplitude for muito alta (saturação) ou energia alta sem picos definidos
    if (max_amp > 2000) { 
        return SIGNAL_ATTENTION; // Provavelmente barulho de roupa/dedo
    }

    // CASO 3: GOOD (Ritmo Cardíaco)
    // Se temos energia moderada e alguns picos definidos (batidas)
    if (energy > THRESHOLD_SILENCE && peaks >= MIN_PEAKS_FOR_RHYTHM) {
        return SIGNAL_GOOD;
    }

    // Padrão
    return SIGNAL_ATTENTION;
}