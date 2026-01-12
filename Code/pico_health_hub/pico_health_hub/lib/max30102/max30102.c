#include "max30102.h"
#include <stdio.h>

static i2c_inst_t *i2c_instance;

// --- Funções de Baixo Nível ---

void max30102_write_register(uint8_t reg, uint8_t value) {
    uint8_t data[2] = {reg, value};
    i2c_write_blocking(i2c_instance, MAX30102_ADDR, data, 2, false);
}

uint8_t max30102_read_register(uint8_t reg) {
    uint8_t value;
    i2c_write_blocking(i2c_instance, MAX30102_ADDR, &reg, 1, true);
    i2c_read_blocking(i2c_instance, MAX30102_ADDR, &value, 1, false);
    return value;
}

// Leitura em bloco (Burst Read) para o FIFO
static void max30102_read_registers(uint8_t reg, uint8_t *buffer, uint16_t len) {
    i2c_write_blocking(i2c_instance, MAX30102_ADDR, &reg, 1, true);
    i2c_read_blocking(i2c_instance, MAX30102_ADDR, buffer, len, false);
}

void max30102_reset(void) {
    max30102_write_register(REG_MODE_CONFIG, 0x40); // Bit de Reset
}

// --- Função de Inicialização ---

bool max30102_init(i2c_inst_t *i2c_port, uint sda_pin, uint scl_pin) {
    i2c_instance = i2c_port;

    // Inicializa I2C se ainda não estiver (geralmente feito no main, mas garante aqui)
    // i2c_init(i2c_instance, 400 * 1000); // 400kHz
    gpio_set_function(sda_pin, GPIO_FUNC_I2C);
    gpio_set_function(scl_pin, GPIO_FUNC_I2C);
    gpio_pull_up(sda_pin);
    gpio_pull_up(scl_pin);

    // 1. Verificar se o sensor está conectado (Part ID)
    uint8_t part_id = max30102_read_register(REG_PART_ID);
    if (part_id != MAX30102_EXPECTED_PART_ID) {
        printf("[MAX30102] Erro: Part ID lido 0x%02X, esperado 0x%02X\n", part_id, MAX30102_EXPECTED_PART_ID);
        // Nota: Em alguns clones chineses, o ID pode vir diferente. Se for o caso, comente o return false.
        // return false; 
    }

    // 2. Resetar o sensor
    max30102_reset();
    sleep_ms(100);

    // 3. Limpar registradores de interrupção (lendo-os)
    max30102_read_register(REG_INTR_STATUS_1);
    max30102_read_register(REG_INTR_STATUS_2);

    // 4. Configurar FIFO
    // SMP_AVE (Média) = 4 amostras (0x02) | FIFO_ROLLOVER_EN = 1 (0x10)
    // Valor total: 01010000b = 0x50 ou 0x4F (ajuste fino)
    max30102_write_register(REG_FIFO_CONFIG, 0x5F); 
    
    max30102_write_register(REG_FIFO_WR_PTR, 0x00);
    max30102_write_register(REG_OVF_COUNTER, 0x00);
    max30102_write_register(REG_FIFO_RD_PTR, 0x00);

    // 5. Configurar Modo (SpO2 - Red + IR)
    max30102_write_register(REG_MODE_CONFIG, 0x03);

    // 6. Configurar SpO2
    // Range do ADC = 4096nA | Taxa de Amostragem = 100Hz (0x02) | Pulse Width = 411us (0x03)
    // Valor: 0x27
    max30102_write_register(REG_SPO2_CONFIG, 0x27);

    // 7. Configurar Corrente dos LEDs (Crucial para evitar ruído)
    // 0x24 = ~7.2mA. Aumente se o sinal for fraco, diminua se saturar.
    max30102_write_register(REG_LED1_PA, 0x24); // LED Vermelho
    max30102_write_register(REG_LED2_PA, 0x24); // LED Infravermelho

    printf("[MAX30102] Inicializado com sucesso.\n");
    return true;
}

// --- Leitura de Dados ---

bool max30102_read_fifo(max30102_data_t *data) {
    // Lê os ponteiros de escrita e leitura
    uint8_t ptr_wr = max30102_read_register(REG_FIFO_WR_PTR);
    uint8_t ptr_rd = max30102_read_register(REG_FIFO_RD_PTR);

    // Se ponteiros iguais, não há novos dados
    if (ptr_wr == ptr_rd) {
        return false;
    }

    // O registrador FIFO_DATA (0x07) permite burst read
    // Precisamos ler 6 bytes para pegar 1 amostra (3 bytes Red, 3 bytes IR)
    uint8_t buffer[6];
    max30102_read_registers(REG_FIFO_DATA, buffer, 6);

    // Decodifica os 3 bytes do LED Vermelho (MSB, Middle, LSB)
    // O sensor envia 18 bits válidos, precisamos mascarar 0x03 no primeiro byte
    data->red = ((buffer[0] & 0x03) << 16) | (buffer[1] << 8) | buffer[2];

    // Decodifica os 3 bytes do LED IR
    data->ir = ((buffer[3] & 0x03) << 16) | (buffer[4] << 8) | buffer[5];

    return true;
}