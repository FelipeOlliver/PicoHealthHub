#ifndef MIC_DRIVER_H
#define MIC_DRIVER_H

#include "pico/stdlib.h"
#include "hardware/adc.h"
#include "hardware/dma.h"

// Configuração de Hardware
#define MIC_PIN 28
#define MIC_ADC_CHANNEL 2 // GPIO 28 corresponde ao ADC Canal 2

// Taxa de Amostragem (Sample Rate)
// Sons cardíacos são graves (20Hz a 200Hz). 
// 4kHz é suficiente para capturar com qualidade (Nyquist = 2kHz) sem encher a RAM.
#define MIC_SAMPLE_RATE 4000 
#define MIC_BUFFER_SIZE 1024 // 1024 amostras = ~250ms de áudio por bloco

/**
 * @brief Inicializa o ADC e o DMA para o microfone.
 */
void mic_init(void);

/**
 * @brief Inicia uma captura via DMA.
 * A função retorna imediatamente (não bloqueante).
 * @param buffer Ponteiro para o array onde os dados serão salvos.
 */
void mic_start_sampling(uint16_t *buffer);

/**
 * @brief Verifica se a amostragem atual terminou.
 * @return true se o buffer está cheio e pronto para processamento.
 */
bool mic_is_ready(void);

#endif