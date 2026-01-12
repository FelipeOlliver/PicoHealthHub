#ifndef OLED_DRIVER_H
#define OLED_DRIVER_H

#include "pico/stdlib.h"
#include "hardware/i2c.h"

// Dimensões do Display
#define SSD1306_HEIGHT 64
#define SSD1306_WIDTH  128

#define I2C_PORT i2c1
#define PIN_SDA 14
#define PIN_SCL 15

/**
 * @brief Inicializa o display OLED.
 * @param i2c_instance Instância do I2C (ex: i2c1)
 * @param sda_pin Pino SDA (ex: 14)
 * @param scl_pin Pino SCL (ex: 15)
 */
void oled_init(i2c_inst_t *i2c_instance, uint sda_pin, uint scl_pin);

/**
 * @brief Limpa o buffer interno (não atualiza a tela imediatamente).
 */
void oled_clear_buffer(void);

/**
 * @brief Escreve uma string no buffer.
 * @param x Posição X (0 a 127)
 * @param y Posição Y (0 a 63)
 * @param str Texto a ser escrito
 */
void oled_write_string(int16_t x, int16_t y, char *str);

/**
 * @brief Envia o buffer para o display (atualiza a imagem).
 */
void oled_show(void);

#endif