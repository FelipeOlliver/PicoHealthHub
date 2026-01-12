/**
 * PICO HEALTH HUB - Firmware Principal
 * Autor: Felipe de Oliveira Gomes
 * Data: Jan/2026
 */

#include <stdio.h>
#include <string.h>
#include "pico/stdlib.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"

// --- Bibliotecas do Projeto ---
#include "io.h"              // Botões, LEDs, Buzzer
#include "oled_driver.h"     // Display OLED
#include "max30102.h"        // Oxímetro
#include "ds18b20.h"         // Temperatura (OneWire)
#include "uart_pressure.h"   // Pressão Arterial
#include "joystick.h"        // Navegação
#include "mic.h"             // Hardware Microfone
#include "adc_filters.h"         // Filtros DSP
#include "wifi_connect.h"    // Conexão Wi-Fi
#include "mqtt_client.h"     // Cliente MQTT

// --- Definições de Hardware Compartilhado ---
#define I2C_PORT i2c1
#define I2C_SDA  14
#define I2C_SCL  15

#define ONEWIRE_PIO  pio0
#define ONEWIRE_GPIO 2

// --- Estruturas e Globais ---
typedef enum {
    STATE_INIT,
    STATE_USER_SELECT,
    STATE_MEASURE_TEMP,
    STATE_MEASURE_SPO2,
    STATE_MEASURE_PRESSURE,
    STATE_MEASURE_STETH,
    STATE_SHOW_SUMMARY,
    STATE_SEND_DATA
} app_state_t;

typedef struct {
    float temp;
    int spo2;
    int bpm;
    int sys;
    int dia;
    signal_status_t lung_status;
} health_data_t;

// Variáveis Globais de Controle
health_data_t current_data = {0};
SemaphoreHandle_t xI2cMutex;
SemaphoreHandle_t xAdcMutex;
QueueHandle_t xInputQueue; // Recebe comandos: 1=Next/Select, -1=Back

// Driver OneWire Global
ds18b20_driver_t ds18b20;

// --- Protótipos das Tasks ---
void vTaskApp(void *pvParameters);      // Lógica Principal (Flow)
void vTaskInput(void *pvParameters);    // Joystick e Botões
void vTaskNetwork(void *pvParameters);  // Wi-Fi e MQTT

// --- Helpers de UI ---
void ui_show_message(const char *line1, const char *line2);
void ui_show_header(const char *title);

// ============================================================================
// MAIN
// ============================================================================
int main() {
    stdio_init_all();
    sleep_ms(2000); // Aguarda serial

    // 1. Inicializa Hardware Básico
    io_init();
    io_set_led(LED_COLOR_BLUE); // Indicando Boot
    
    // Inicializa I2C Compartilhado
    i2c_init(I2C_PORT, 400 * 1000);
    gpio_set_function(I2C_SDA, GPIO_FUNC_I2C);
    gpio_set_function(I2C_SCL, GPIO_FUNC_I2C);
    gpio_pull_up(I2C_SDA);
    gpio_pull_up(I2C_SCL);

    // 2. Cria Objetos do RTOS
    xI2cMutex = xSemaphoreCreateMutex();
    xAdcMutex = xSemaphoreCreateMutex();
    xInputQueue = xQueueCreate(5, sizeof(int)); // Fila de inteiros simples

    // 3. Inicializa Drivers que precisam ser configurados antes das tasks
    // OneWire (PIO)
    if (!ds18b20_init(&ds18b20, ONEWIRE_PIO, ONEWIRE_GPIO)) {
        printf("Erro ao iniciar OneWire!\n");
    }
    
    // Display OLED
    oled_init(I2C_PORT, I2C_SDA, I2C_SCL);
    ui_show_message("PICO HEALTH HUB", "Inicializando...");

    // Oxímetro
    // Nota: O init do MAX30102 usa I2C, idealmente proteger, mas aqui no main é single thread ainda
    max30102_init(I2C_PORT, I2C_SDA, I2C_SCL);

    // Pressão (UART)
    bp_init();

    // Microfone e Joystick (ADC)
    // joystick_init(); // O mic_init já configura o ADC, cuidado com conflito de init repetido

    // 4. Criação das Tasks
    xTaskCreate(vTaskApp, "App_Task", 2048, NULL, 2, NULL);         // Prioridade Alta
    xTaskCreate(vTaskInput, "Input_Task", 1024, NULL, 2, NULL);     // Prioridade Alta (Responsividade)
    xTaskCreate(vTaskNetwork, "Net_Task", 2048, NULL, 1, NULL);     // Prioridade Baixa

    printf("Iniciando Scheduler...\n");
    vTaskStartScheduler();

    while(1);
}

// ============================================================================
// TASK: INPUT (Joystick e Botões)
// ============================================================================
void vTaskInput(void *pvParameters) {
    joystick_init(); // Garante ADC configurado
    joystick_data_t joy;
    int cmd;

    while(true) {
        // Leitura do Botão A (Seleção/Próximo)
        if (io_button_is_pressed(PIN_BUTTON_A)) {
            cmd = 1;
            xQueueSend(xInputQueue, &cmd, 0);
            io_beep();
            vTaskDelay(pdMS_TO_TICKS(500)); // Debounce longo
        }

        // Leitura do Joystick (Protegido por Mutex pois compartilha ADC com Mic)
        if (xSemaphoreTake(xAdcMutex, pdMS_TO_TICKS(50)) == pdTRUE) {
            joystick_read(&joy);
            xSemaphoreGive(xAdcMutex);

            // Detecta movimento para direita (Next)
            if (joy.x > 80) {
                cmd = 1; 
                xQueueSend(xInputQueue, &cmd, 0);
                vTaskDelay(pdMS_TO_TICKS(400));
            }
        }

        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

// ============================================================================
// TASK: NETWORK (Wi-Fi e MQTT)
// ============================================================================
void vTaskNetwork(void *pvParameters) {
    // Tenta conectar Wi-Fi (Bloqueante na inicialização)
    if (!wifi_init_station()) {
        printf("Wifi Falhou!\n");
        vTaskDelete(NULL);
    }
    
    mqtt_service_init();

    while(true) {
        if (!mqtt_service_is_connected()) {
            mqtt_service_connect();
            vTaskDelay(pdMS_TO_TICKS(5000));
        }
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

// ============================================================================
// TASK: APP (Máquina de Estados Principal)
// ============================================================================
void vTaskApp(void *pvParameters) {
    app_state_t state = STATE_INIT;
    int input_cmd;
    char buf[32];

    while(true) {
        switch(state) {
            // ----------------------------------------------------------------
            case STATE_INIT:
                io_set_led(LED_COLOR_WHITE);
                ui_show_message("BEM VINDO", "Aperte A p/ Inicio");
                
                // Espera comando
                if (xQueueReceive(xInputQueue, &input_cmd, portMAX_DELAY)) {
                    state = STATE_USER_SELECT;
                }
                break;

            // ----------------------------------------------------------------
            case STATE_USER_SELECT:
                io_set_led(LED_COLOR_BLUE);
                ui_show_header("USUARIO");
                // Simulação de menu
                oled_write_string(0, 24, "> Paciente 01");
                oled_write_string(0, 36, "  Paciente 02");
                
                xSemaphoreTake(xI2cMutex, portMAX_DELAY);
                oled_show();
                xSemaphoreGive(xI2cMutex);

                if (xQueueReceive(xInputQueue, &input_cmd, portMAX_DELAY)) {
                    state = STATE_MEASURE_TEMP;
                }
                break;

            // ----------------------------------------------------------------
            case STATE_MEASURE_TEMP:
                io_set_led(LED_COLOR_YELLOW);
                ui_show_message("TEMPERATURA", "Posicione Sensor...");
                vTaskDelay(pdMS_TO_TICKS(2000)); // Tempo para ler a msg

                ui_show_message("TEMPERATURA", "Lendo...");
                
                // Leitura do DS18B20 (Demora ~750ms)
                float t = ds18b20_read_temp(&ds18b20);
                
                if (t > -100.0) {
                    current_data.temp = t;
                    sprintf(buf, "%.1f C", t);
                    ui_show_message("TEMPERATURA", buf);
                    io_beep();
                    io_set_led(LED_COLOR_GREEN);
                } else {
                    ui_show_message("TEMPERATURA", "Erro Sensor!");
                    io_set_led(LED_COLOR_RED);
                }
                
                vTaskDelay(pdMS_TO_TICKS(2000)); // Mostra resultado
                state = STATE_MEASURE_SPO2;
                break;

            // ----------------------------------------------------------------
            case STATE_MEASURE_SPO2:
                io_set_led(LED_COLOR_YELLOW);
                ui_show_message("OXIMETRIA", "Coloque o Dedo");
                
                // Lógica simples: Tenta ler até achar dedo
                max30102_data_t ox_data;
                int stable_count = 0;
                
                // Loop de leitura (com timeout ou cancelamento por botão)
                for(int i=0; i<100; i++) { // ~10 segundos de tentativa
                    xSemaphoreTake(xI2cMutex, portMAX_DELAY);
                    bool read_ok = max30102_read_fifo(&ox_data);
                    xSemaphoreGive(xI2cMutex);

                    if(read_ok && ox_data.ir > 50000) { // Dedo detectado
                        stable_count++;
                        if(stable_count > 20) { // Estabilizou
                            // Simulação de cálculo (biblioteca de algoritmo complexa omitida aqui)
                            current_data.spo2 = 98; 
                            current_data.bpm = 75;
                            
                            ui_show_message("OXIMETRIA", "Sucesso!");
                            io_set_led(LED_COLOR_GREEN);
                            io_beep();
                            break;
                        }
                    }
                    vTaskDelay(pdMS_TO_TICKS(100));
                }
                
                vTaskDelay(pdMS_TO_TICKS(1000));
                state = STATE_MEASURE_PRESSURE;
                break;

            // ----------------------------------------------------------------
            case STATE_MEASURE_PRESSURE:
                io_set_led(LED_COLOR_PURPLE);
                ui_show_message("PRESSAO", "Aperte START");
                
                // Espera usuário confirmar início
                xQueueReceive(xInputQueue, &input_cmd, portMAX_DELAY);

                ui_show_message("PRESSAO", "Medindo (UART)...");
                
                bp_reading_t bp_read_data;
                // Tenta ler da fila da UART (Timeout 10s)
                if (bp_read(&bp_read_data, 10000)) {
                    current_data.sys = bp_read_data.systolic;
                    current_data.dia = bp_read_data.diastolic;
                    
                    sprintf(buf, "%d / %d", current_data.sys, current_data.dia);
                    ui_show_message("RESULTADO", buf);
                    io_set_led(LED_COLOR_GREEN);
                    io_beep();
                } else {
                    ui_show_message("PRESSAO", "Timeout/Erro");
                    io_set_led(LED_COLOR_RED);
                }
                
                vTaskDelay(pdMS_TO_TICKS(3000));
                state = STATE_MEASURE_STETH;
                break;

            // ----------------------------------------------------------------
            case STATE_MEASURE_STETH:
                io_set_led(LED_COLOR_YELLOW);
                ui_show_message("ESTETOSCOPIO", "Gravando 5s...");
                
                uint16_t *mic_buf = malloc(MIC_BUFFER_SIZE * sizeof(uint16_t));
                int16_t *dsp_buf = malloc(MIC_BUFFER_SIZE * sizeof(int16_t));
                
                if (mic_buf && dsp_buf) {
                    // Trava ADC para uso exclusivo do Mic
                    xSemaphoreTake(xAdcMutex, portMAX_DELAY);
                    
                    mic_start_sampling(mic_buf);
                    while(!mic_is_ready()) { vTaskDelay(10); } // Espera DMA
                    
                    xSemaphoreGive(xAdcMutex);

                    // Processamento
                    ui_show_message("ESTETOSCOPIO", "Analisando...");
                    filter_remove_dc_offset(mic_buf, dsp_buf, MIC_BUFFER_SIZE);
                    filter_low_pass(dsp_buf, MIC_BUFFER_SIZE);
                    current_data.lung_status = filter_analyze_signal(dsp_buf, MIC_BUFFER_SIZE);
                    
                    if(current_data.lung_status == SIGNAL_GOOD) 
                         ui_show_message("PULMAO", "Normal");
                    else 
                         ui_show_message("PULMAO", "Atencao");
                    
                    free(mic_buf);
                    free(dsp_buf);
                }
                
                vTaskDelay(pdMS_TO_TICKS(3000));
                state = STATE_SHOW_SUMMARY;
                break;

            // ----------------------------------------------------------------
            case STATE_SHOW_SUMMARY:
                io_set_led(LED_COLOR_WHITE);
                xSemaphoreTake(xI2cMutex, portMAX_DELAY);
                oled_clear_buffer();
                oled_write_string(0, 0,  "RESUMO FINAL:");
                sprintf(buf, "T:%.1f S:%d", current_data.temp, current_data.spo2);
                oled_write_string(0, 16, buf);
                sprintf(buf, "BP:%d/%d", current_data.sys, current_data.dia);
                oled_write_string(0, 32, buf);
                oled_write_string(0, 48, "[A] Enviar Nuvem");
                oled_show();
                xSemaphoreGive(xI2cMutex);

                xQueueReceive(xInputQueue, &input_cmd, portMAX_DELAY);
                state = STATE_SEND_DATA;
                break;

            // ----------------------------------------------------------------
            case STATE_SEND_DATA:
                ui_show_message("NUVEM", "Enviando MQTT...");
                
                bool sent = mqtt_send_health_data(
                    current_data.sys, current_data.dia, 
                    current_data.bpm, current_data.spo2, 
                    current_data.temp
                );

                if(sent) {
                    ui_show_message("NUVEM", "Enviado!");
                    io_beep_triple();
                    io_set_led(LED_COLOR_GREEN);
                } else {
                    ui_show_message("NUVEM", "Falha Envio");
                    io_set_led(LED_COLOR_RED);
                }

                vTaskDelay(pdMS_TO_TICKS(3000));
                state = STATE_INIT; // Reinicia o ciclo
                break;
        }
    }
}

// --- Helpers de Interface ---
void ui_show_message(const char *line1, const char *line2) {
    xSemaphoreTake(xI2cMutex, portMAX_DELAY);
    oled_clear_buffer();
    oled_write_string(0, 16, (char*)line1);
    oled_write_string(0, 32, (char*)line2);
    oled_show();
    xSemaphoreGive(xI2cMutex);
}

void ui_show_header(const char *title) {
    xSemaphoreTake(xI2cMutex, portMAX_DELAY);
    oled_clear_buffer();
    oled_write_string(0, 0, (char*)title);
    oled_show();
    xSemaphoreGive(xI2cMutex);
}