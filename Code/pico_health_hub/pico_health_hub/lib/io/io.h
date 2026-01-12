#ifndef IO_DRIVER_H
#define IO_DRIVER_H

#include "pico/stdlib.h"
#include "hardware/pwm.h"
#include "hardware/gpio.h"

// ======================= DEFINIÇÕES DE PINOS =======================
// Ajuste conforme seu esquemático
#define PIN_BUZZER  21
#define PIN_LED_R   13
#define PIN_LED_G   11
#define PIN_LED_B   12
#define PIN_BUTTON_A 5  // Botão A da BitDogLab
#define PIN_BUTTON_B 6  // Botão B (Opcional, se quiser usar)

// ======================= DEFINIÇÕES DE CORES =======================
typedef enum {
    LED_COLOR_OFF = -1,
    LED_COLOR_WHITE = 0,
    LED_COLOR_RED   = 1,
    LED_COLOR_BLUE  = 2,
    LED_COLOR_GREEN = 3,
    LED_COLOR_YELLOW = 4, // Exemplo extra: Vermelho + Verde
    LED_COLOR_PURPLE = 5  // Exemplo extra: Vermelho + Azul
} led_color_t;

// ======================= PROTÓTIPOS DE FUNÇÕES =======================

/**
 * @brief Inicializa todos os GPIOs (LEDs, Botões, Buzzer).
 * Configura PWM para LEDs e Buzzer, e Pull-up para botões.
 */
void io_init(void);

/**
 * @brief Define a cor do LED RGB.
 * @param color Enum led_color_t (ex: LED_COLOR_RED)
 */
void io_set_led(led_color_t color);

/**
 * @brief Emite um bipe curto no buzzer.
 * Nota: Usa sleep_ms, cuidado ao usar dentro de Tasks críticas.
 */
void io_beep(void);

/**
 * @brief Emite três bipes (sucesso/alerta).
 */
void io_beep_triple(void);

/**
 * @brief Verifica se o botão foi pressionado (com debounce simples).
 * @param pin Pino do botão (ex: PIN_BUTTON_A)
 * @return true se pressionado, false caso contrário.
 */
bool io_button_is_pressed(uint pin);

/**
 * @brief Configura uma interrupção para o botão.
 * @param gpio Pino do botão
 * @param callback Função a ser chamada quando o botão for apertado
 */
void io_set_button_irq(uint gpio, gpio_irq_callback_t callback);

#endif