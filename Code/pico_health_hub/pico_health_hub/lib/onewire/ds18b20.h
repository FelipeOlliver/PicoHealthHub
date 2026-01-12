#ifndef DS18B20_H
#define DS18B20_H

#include "pico/stdlib.h"
#include "hardware/pio.h"

// Comandos do DS18B20
#define DS18B20_CMD_CONVERTT    0x44
#define DS18B20_CMD_RSCRATCH    0xBE
#define DS18B20_CMD_SKIPROM     0xCC

// Estrutura para gerenciar o driver
typedef struct {
    PIO pio;
    uint sm;
    uint offset;
    uint gpio;
} ds18b20_driver_t;

// Inicializa o driver OneWire no pino especificado
bool ds18b20_init(ds18b20_driver_t *driver, PIO pio, uint gpio);

// Realiza a leitura da temperatura (Bloqueante por ~750ms ou gerenciado via task)
// Retorna a temperatura em float (ex: 36.5) ou -999.0 em caso de erro
float ds18b20_read_temp(ds18b20_driver_t *driver);

#endif