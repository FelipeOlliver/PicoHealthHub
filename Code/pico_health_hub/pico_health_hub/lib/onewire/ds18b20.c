#include "ds18b20.h"
#include "onewire.pio.h" // Este arquivo é gerado automaticamente pelo CMake
#include <stdio.h>

// --- Funções Auxiliares do OneWire (Nível PIO) ---

static void ow_send_byte(ds18b20_driver_t *d, uint8_t data) {
    // Escreve 8 bits na FIFO do PIO
    pio_sm_put_blocking(d->pio, d->sm, data);
    // Espera o PIO terminar de processar os 8 bits
    // (O PIO empurra 8 bits de volta no RX FIFO como confirmação de escrita/leitura)
    uint8_t temp;
    for(int i=0; i<8; i++) {
        temp = pio_sm_get_blocking(d->pio, d->sm);
    }
}

static uint8_t ow_read_byte(ds18b20_driver_t *d) {
    // Para ler, enviamos 0xFF (tudo 1) para liberar a linha, 
    // o PIO vai amostrar o que o sensor responder.
    pio_sm_put_blocking(d->pio, d->sm, 0xFF);
    
    uint8_t byte = 0;
    for(int i=0; i<8; i++) {
        // O bit vem deslocado, precisamos reconstruir
        uint32_t bit = pio_sm_get_blocking(d->pio, d->sm);
        byte |= (bit >> 31) << i; // O PIO retorna o valor no bit mais alto ou baixo dependendo da config
        // Nota: O código PIO acima retorna o valor lido. 
        // Simplificação: Vamos assumir que o driver PIO cuida do shift, 
        // mas aqui estamos reconstruindo caso o PIO retorne bit a bit.
        // Na prática, com autopush do PIO, poderíamos ler o byte inteiro.
        
        // CORREÇÃO PARA O PROGRAMA PIO SIMPLES:
        // O programa PIO acima faz push a cada bit lido se configurado autopush.
        // Vamos usar uma abordagem simplificada de leitura:
        if (bit) byte |= (1<<i);
    }
    return byte;
}

static bool ow_reset(ds18b20_driver_t *d) {
    // Executa a instrução de reset (pula para o label 'reset' no PIO)
    pio_sm_exec(d->pio, d->sm, pio_encode_jmp(d->offset + onewire_offset_reset));
    
    // Espera a resposta de presença (Presence Pulse)
    // O PIO dá push de 1 bit (0=Detectado, 1=Não Detectado)
    uint32_t ret = pio_sm_get_blocking(d->pio, d->sm);
    return (ret == 0); // Retorna true se sensor detectado
}

// --- Funções de Alto Nível do Sensor ---

bool ds18b20_init(ds18b20_driver_t *driver, PIO pio, uint gpio) {
    driver->pio = pio;
    driver->gpio = gpio;
    
    // Tenta alocar uma State Machine livre
    int sm = pio_claim_unused_sm(pio, true);
    if (sm < 0) return false;
    driver->sm = sm;

    // Carrega o programa PIO na memória
    uint offset = pio_add_program(pio, &onewire_program);
    driver->offset = offset;

    // Inicializa o programa
    onewire_program_init(pio, sm, offset, gpio);
    return true;
}

float ds18b20_read_temp(ds18b20_driver_t *driver) {
    // 1. Reset e verificação de presença
    if (!ow_reset(driver)) return -999.0;

    // 2. Selecionar sensor (SKIP ROM - assume apenas 1 sensor no bus)
    ow_send_byte(driver, DS18B20_CMD_SKIPROM);

    // 3. Iniciar conversão
    ow_send_byte(driver, DS18B20_CMD_CONVERTT);

    // 4. Aguardar conversão (750ms para 12 bits)
    // Num RTOS, isso deve ser vTaskDelay. Num loop simples, sleep_ms.
    // Como estamos numa lib, o ideal é quem chama gerenciar isso, 
    // mas aqui faremos um sleep para simplificar a API síncrona.
    sleep_ms(750);

    // 5. Reset novamente para leitura
    if (!ow_reset(driver)) return -999.0;

    // 6. Enviar comandos de leitura
    ow_send_byte(driver, DS18B20_CMD_SKIPROM);
    ow_send_byte(driver, DS18B20_CMD_RSCRATCH);

    // 7. Ler os dois primeiros bytes (LSB e MSB da temperatura)
    // O sensor envia 9 bytes, mas só precisamos dos 2 primeiros para temp.
    uint8_t temp_lsb = ow_read_byte(driver);
    uint8_t temp_msb = ow_read_byte(driver);

    // 8. Converter para float
    int16_t raw_temp = (temp_msb << 8) | temp_lsb;
    float temp_c = (float)raw_temp / 16.0;

    return temp_c;
}