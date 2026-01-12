#include "io.h"

// Variáveis internas para controle de slices PWM
static uint slice_buzzer;
static uint slice_led_r;
static uint slice_led_g;
static uint slice_led_b;

void io_init(void) {
    // --- Configuração do Buzzer (PWM) ---
    gpio_set_function(PIN_BUZZER, GPIO_FUNC_PWM);
    slice_buzzer = pwm_gpio_to_slice_num(PIN_BUZZER);
    // Configura para tom audível (aprox 2-4kHz dependendo do clkdiv)
    pwm_set_clkdiv(slice_buzzer, 10.0f); 
    pwm_set_wrap(slice_buzzer, 12500);
    pwm_set_chan_level(slice_buzzer, PWM_CHAN_B, 6250); // 50% Duty Cycle
    pwm_set_enabled(slice_buzzer, false); // Começa desligado

    // --- Configuração do LED RGB (PWM) ---
    gpio_set_function(PIN_LED_R, GPIO_FUNC_PWM);
    gpio_set_function(PIN_LED_G, GPIO_FUNC_PWM);
    gpio_set_function(PIN_LED_B, GPIO_FUNC_PWM);

    slice_led_r = pwm_gpio_to_slice_num(PIN_LED_R);
    slice_led_g = pwm_gpio_to_slice_num(PIN_LED_G);
    slice_led_b = pwm_gpio_to_slice_num(PIN_LED_B);

    // Habilita os PWMs dos LEDs
    pwm_set_enabled(slice_led_r, true);
    pwm_set_enabled(slice_led_g, true);
    pwm_set_enabled(slice_led_b, true);

    // Começa com LED apagado (Duty cycle 0)
    io_set_led(LED_COLOR_OFF);

    // --- Configuração dos Botões (Input + Pull-up) ---
    gpio_init(PIN_BUTTON_A);
    gpio_set_dir(PIN_BUTTON_A, GPIO_IN);
    gpio_pull_up(PIN_BUTTON_A);

    gpio_init(PIN_BUTTON_B);
    gpio_set_dir(PIN_BUTTON_B, GPIO_IN);
    gpio_pull_up(PIN_BUTTON_B);
}

void io_set_led(led_color_t color) {
    uint16_t r = 0, g = 0, b = 0;

    // Definição das misturas de cores (0 = apagado, 65535 = brilho máx)
    switch (color) {
        case LED_COLOR_OFF:   r = 0;     g = 0;     b = 0;     break;
        case LED_COLOR_WHITE: r = 65535; g = 65535; b = 65535; break;
        case LED_COLOR_RED:   r = 65535; g = 0;     b = 0;     break;
        case LED_COLOR_BLUE:  r = 0;     g = 0;     b = 65535; break;
        case LED_COLOR_GREEN: r = 0;     g = 65535; b = 0;     break;
        case LED_COLOR_YELLOW:r = 65535; g = 65535; b = 0;     break;
        case LED_COLOR_PURPLE:r = 65535; g = 0;     b = 65535; break;
        default: break;
    }

    // Atualiza os níveis PWM
    pwm_set_gpio_level(PIN_LED_R, r);
    pwm_set_gpio_level(PIN_LED_G, g);
    pwm_set_gpio_level(PIN_LED_B, b);
}

void io_beep(void) {
    pwm_set_enabled(slice_buzzer, true);
    sleep_ms(200); 
    pwm_set_enabled(slice_buzzer, false);
}

void io_beep_triple(void) {
    for(int i=0; i<3; i++) {
        io_beep();
        sleep_ms(100);
    }
}

bool io_button_is_pressed(uint pin) {
    // Lógica invertida porque é Pull-up (Pressionado = 0)
    if (!gpio_get(pin)) {
        sleep_ms(50); // Debounce simples
        if (!gpio_get(pin)) {
            return true;
        }
    }
    return false;
}

void io_set_button_irq(uint gpio, gpio_irq_callback_t callback) {
    // Configura interrupção na borda de descida (Pressionar)
    gpio_set_irq_enabled_with_callback(gpio, GPIO_IRQ_EDGE_FALL, true, callback);
}