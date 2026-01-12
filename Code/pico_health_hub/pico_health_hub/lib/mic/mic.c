#include "mic.h"

static int dma_channel;
static dma_channel_config dma_cfg;

void mic_init(void) {
    // 1. Configura GPIO e ADC
    adc_init();
    adc_gpio_init(MIC_PIN);
    adc_select_input(MIC_ADC_CHANNEL);

    // Configura o FIFO do ADC
    adc_fifo_setup(
        true,    // Habilita FIFO
        true,    // Habilita request de dados para o DMA (DREQ)
        1,       // Threshold (1 amostra)
        false,   // Sem bit de erro
        false    // Não faz downscale para 8 bits (queremos 12 bits)
    );

    // Configura a velocidade de amostragem
    // Clock base = 48MHz. Divisor = 48M / SampleRate
    float clk_div = 48000000.0f / MIC_SAMPLE_RATE;
    adc_set_clkdiv(clk_div);

    // 2. Configura DMA
    dma_channel = dma_claim_unused_channel(true);
    dma_cfg = dma_channel_get_default_config(dma_channel);

    channel_config_set_transfer_data_size(&dma_cfg, DMA_SIZE_16); // 12 bits cabem em 16 bits
    channel_config_set_read_increment(&dma_cfg, false); // Lê sempre do mesmo registro (ADC FIFO)
    channel_config_set_write_increment(&dma_cfg, true); // Escreve incrementalmente no buffer
    channel_config_set_dreq(&dma_cfg, DREQ_ADC); // Pace controlado pelo ADC
}

void mic_start_sampling(uint16_t *buffer) {
    // Limpa FIFO antigo
    adc_fifo_drain();
    adc_run(false);

    // Configura o DMA para escrever no buffer passado
    dma_channel_configure(
        dma_channel,
        &dma_cfg,
        buffer,          // Destino (RAM)
        &adc_hw->fifo,   // Origem (ADC)
        MIC_BUFFER_SIZE, // Quantidade de amostras
        true             // Inicia imediatamente
    );

    // Inicia o ADC
    adc_run(true);
}

bool mic_is_ready(void) {
    // Verifica se o DMA terminou o trabalho
    if (!dma_channel_is_busy(dma_channel)) {
        adc_run(false); // Para o ADC para economizar energia
        return true;
    }
    return false;
}