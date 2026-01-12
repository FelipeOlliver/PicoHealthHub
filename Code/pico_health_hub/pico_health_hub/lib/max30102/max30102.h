#ifndef MAX30102_H
#define MAX30102_H

#include "pico/stdlib.h"
#include "hardware/i2c.h"

// Endereço padrão do Sensor
#define MAX30102_ADDR 0x57

// --- Mapeamento de Registradores (Register Map) ---
#define REG_INTR_STATUS_1    0x00
#define REG_INTR_STATUS_2    0x01
#define REG_INTR_ENABLE_1    0x02
#define REG_INTR_ENABLE_2    0x03
#define REG_FIFO_WR_PTR      0x04
#define REG_OVF_COUNTER      0x05
#define REG_FIFO_RD_PTR      0x06
#define REG_FIFO_DATA        0x07
#define REG_FIFO_CONFIG      0x08
#define REG_MODE_CONFIG      0x09
#define REG_SPO2_CONFIG      0x0A
#define REG_LED1_PA          0x0C // Pulse Amplitude LED Vermelho
#define REG_LED2_PA          0x0D // Pulse Amplitude LED IR
#define REG_PILOT_PA         0x10
#define REG_MULTI_LED_CTRL1  0x11
#define REG_MULTI_LED_CTRL2  0x12
#define REG_TEMP_INTR        0x1F
#define REG_TEMP_FRAC        0x20
#define REG_TEMP_CONFIG      0x21
#define REG_PROX_INT_THRESH  0x30
#define REG_REV_ID           0xFE
#define REG_PART_ID          0xFF

// Valor esperado no registrador PART_ID
#define MAX30102_EXPECTED_PART_ID 0x15

// Limiar para detectar dedo (ajustável)
#define FINGER_ON_THRESHOLD 50000 

// Estrutura para retornar os dados
typedef struct {
    uint32_t red;
    uint32_t ir;
} max30102_data_t;

// Protótipos das funções
bool max30102_init(i2c_inst_t *i2c_port, uint sda_pin, uint scl_pin);
void max30102_reset(void);
uint8_t max30102_read_register(uint8_t reg);
void max30102_write_register(uint8_t reg, uint8_t value);

// Função principal para ler o buffer FIFO (Retorna true se leu dados válidos)
bool max30102_read_fifo(max30102_data_t *data);

#endif