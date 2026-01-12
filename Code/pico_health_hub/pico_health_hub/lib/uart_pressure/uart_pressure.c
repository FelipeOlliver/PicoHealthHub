#include "uart_pressure.h"
#include "hardware/irq.h"
#include <stdio.h>
#include <stdlib.h> // Para atoi
#include <string.h> // Para strtok (ou manipulação manual)

// Variáveis Privadas
static QueueHandle_t xBpQueue = NULL;
static char rx_buffer[BP_BUFFER_SIZE];
static volatile uint8_t rx_index = 0;

// Protótipo da Interrupção
static void on_uart_rx();

bool bp_init(void) {
    // 1. Configura UART
    uart_init(BP_UART_ID, BP_BAUD_RATE);
    gpio_set_function(BP_TX_PIN, GPIO_FUNC_UART);
    gpio_set_function(BP_RX_PIN, GPIO_FUNC_UART);

    // Configuração padrão: 8N1
    uart_set_format(BP_UART_ID, 8, 1, UART_PARITY_NONE);
    uart_set_hw_flow(BP_UART_ID, false, false);
    uart_set_fifo_enabled(BP_UART_ID, false); // Byte a byte

    // 2. Configura Interrupção
    int uart_irq = (BP_UART_ID == uart0) ? UART0_IRQ : UART1_IRQ;
    irq_set_exclusive_handler(uart_irq, on_uart_rx);
    irq_set_enabled(uart_irq, true);
    uart_set_irq_enables(BP_UART_ID, true, false);

    // 3. Cria Fila (Queue)
    xBpQueue = xQueueCreate(5, sizeof(bp_reading_t));
    
    rx_index = 0;
    return (xBpQueue != NULL);
}

// --- Lógica de Interrupção ---
static void on_uart_rx() {
    while (uart_is_readable(BP_UART_ID)) {
        char ch = uart_getc(BP_UART_ID);

        // Verifica final de linha (Pode ser \n ou \r)
        if (ch == '\n' || ch == '\r') {
            if (rx_index > 0) {
                // Finaliza string
                rx_buffer[rx_index] = '\0';

                // --- PARSER (Interpretação da String) ---
                // Esperado formato: "129, 107, 095"
                // Vamos usar atoi() manual pois strtok em ISR pode ser arriscado
                
                int val1 = 0, val2 = 0, val3 = 0;
                char *ptr = rx_buffer;

                // Lê primeiro número (Sistólica)
                val1 = atoi(ptr);

                // Busca primeira vírgula
                ptr = strchr(ptr, ',');
                if (ptr) {
                    ptr++; // Pula vírgula
                    // Lê segundo número (Diastólica)
                    val2 = atoi(ptr);
                    
                    // Busca segunda vírgula
                    ptr = strchr(ptr, ',');
                    if (ptr) {
                        ptr++; // Pula vírgula
                        // Lê terceiro número (Pulso)
                        val3 = atoi(ptr);
                    }
                }

                // Se leu algo válido, envia para a fila
                if (val1 > 0 && val2 > 0) {
                    bp_reading_t newData;
                    newData.systolic = val1;
                    newData.diastolic = val2;
                    newData.pulse = val3;
                    newData.timestamp = xTaskGetTickCountFromISR();

                    BaseType_t xHigherPriorityTaskWoken = pdFALSE;
                    xQueueSendFromISR(xBpQueue, &newData, &xHigherPriorityTaskWoken);
                    portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
                }

                // Reseta buffer
                rx_index = 0;
            }
        } 
        else {
            // Acumula caractere se houver espaço
            if (rx_index < BP_BUFFER_SIZE - 1) {
                // Ignora espaços em branco no início
                if (rx_index == 0 && (ch == ' ' || ch == '\t')) return;
                
                // Aceita apenas dígitos, vírgulas e espaços
                if ((ch >= '0' && ch <= '9') || ch == ',' || ch == ' ') {
                    rx_buffer[rx_index++] = ch;
                }
            } else {
                // Buffer overflow (pacote inválido ou lixo), reseta
                rx_index = 0;
            }
        }
    }
}

bool bp_read(bp_reading_t *reading, uint32_t timeout_ms) {
    if (xBpQueue == NULL) return false;
    return (xQueueReceive(xBpQueue, reading, pdMS_TO_TICKS(timeout_ms)) == pdTRUE);
}

// Lógica de Classificação (Cópia exata do seu Python)
bp_category_t bp_classify(int sys, int dia) {
    if (sys < 90 && dia < 60) return BP_STATUS_HYPOTENSION;
    if (sys > 180 && dia > 110) return BP_STATUS_CRISIS;
    if (sys >= 160 || dia >= 100) return BP_STATUS_STAGE2; 
    if (sys >= 140 || dia >= 90) return BP_STATUS_STAGE1;
    if (sys > 120 && dia > 80) return BP_STATUS_ELEVATED; 
    
    return BP_STATUS_NORMAL;
}