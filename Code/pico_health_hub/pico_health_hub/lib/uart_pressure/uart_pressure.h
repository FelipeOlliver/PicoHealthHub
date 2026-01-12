#ifndef UART_PRESSURE_H
#define UART_PRESSURE_H

#include "pico/stdlib.h"
#include "hardware/uart.h"
#include "FreeRTOS.h"
#include "queue.h"

// --- Configurações de Hardware ---
// Baseado no seu esquema anterior (GPIO 8 e 9)
#define BP_UART_ID uart1
#define BP_TX_PIN 8
#define BP_RX_PIN 9
#define BP_BAUD_RATE 9600

// Tamanho máximo do buffer de linha (ex: "120, 80, 75\n" tem ~12 chars)
#define BP_BUFFER_SIZE 32

// --- Estrutura de Dados ---
typedef struct {
    int systolic;   // Pressão Sistólica
    int diastolic;  // Pressão Diastólica
    int pulse;      // Batimentos por Minuto
    uint32_t timestamp;
} bp_reading_t;

// --- Categorias de Pressão (Para facilitar sua lógica) ---
typedef enum {
    BP_STATUS_NORMAL,
    BP_STATUS_HYPOTENSION,      // Baixa
    BP_STATUS_ELEVATED,         // Pré-Hipertensão
    BP_STATUS_STAGE1,           // Hipertensão Estágio 1
    BP_STATUS_STAGE2,           // Hipertensão Estágio 2
    BP_STATUS_CRISIS            // Crise Hipertensiva
} bp_category_t;

// --- Funções Públicas ---

/**
 * @brief Inicializa a UART e a Fila do FreeRTOS.
 * @return true se sucesso.
 */
bool bp_init(void);

/**
 * @brief Tenta ler uma nova medição da fila.
 * Esta função bloqueia a task até chegar um dado ou estourar o timeout.
 * @param reading Ponteiro para salvar os dados lidos.
 * @param timeout_ms Tempo de espera.
 * @return true se recebeu dados, false se timeout.
 */
bool bp_read(bp_reading_t *reading, uint32_t timeout_ms);

/**
 * @brief Função auxiliar para categorizar a pressão (Baseada no seu Python).
 * @param sys Sistólica
 * @param dia Diastólica
 * @return Categoria (Normal, Crise, etc.)
 */
bp_category_t bp_classify(int sys, int dia);

#endif