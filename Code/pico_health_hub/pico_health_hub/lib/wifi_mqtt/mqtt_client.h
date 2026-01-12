#ifndef MY_MQTT_CLIENT_H
#define MY_MQTT_CLIENT_H

#include "pico/stdlib.h"
#include "lwip/apps/mqtt.h"

// --- Configurações do Broker (Google Cloud VM) ---
// Substitua pelo IP externo da sua VM no Google Cloud
#define MQTT_BROKER_IP "34.70.123.45" 
#define MQTT_BROKER_PORT 1883
#define MQTT_USER "pico_user"
#define MQTT_PASS "pico_pass"

// Tópico de Publicação
#define MQTT_TOPIC_DATA "health_hub/data"

// Estrutura para manter o estado da conexão
typedef struct {
    mqtt_client_t *client;
    bool connected;
} mqtt_service_t;

/**
 * @brief Inicializa a estrutura do serviço MQTT.
 */
void mqtt_service_init(void);

/**
 * @brief Tenta conectar ao Broker. Deve ser chamado após o Wi-Fi estar OK.
 */
void mqtt_service_connect(void);

/**
 * @brief Verifica se está conectado ao Broker.
 */
bool mqtt_service_is_connected(void);

/**
 * @brief Envia o pacote de dados de saúde formatado em JSON.
 * * @param sys Pressão Sistólica
 * @param dia Pressão Diastólica
 * @param bpm Batimentos
 * @param spo2 Oximetria
 * @param temp Temperatura
 * @return true se enviado com sucesso (apenas coloca na fila de envio)
 */
bool mqtt_send_health_data(int sys, int dia, int bpm, int spo2, float temp);

#endif