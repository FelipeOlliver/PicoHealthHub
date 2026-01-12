#include "mqtt_client.h"
#include "pico/cyw43_arch.h"
#include <string.h>

static mqtt_service_t mqtt_state = {0};
static ip_addr_t broker_addr;

// Callback de conexão (Chamado quando o Broker responde)
static void mqtt_connection_cb(mqtt_client_t *client, void *arg, mqtt_connection_status_t status) {
    if (status == MQTT_CONNECT_ACCEPTED) {
        printf("[MQTT] Conectado ao Broker!\n");
        mqtt_state.connected = true;
    } else {
        printf("[MQTT] Erro na conexao: %d\n", status);
        mqtt_state.connected = false;
    }
}

// Callback de publicação (Confirmação de envio)
static void mqtt_pub_request_cb(void *arg, err_t result) {
    if (result != ERR_OK) {
        printf("[MQTT] Erro ao publicar: %d\n", result);
    } else {
        // printf("[MQTT] Publicado com sucesso.\n");
    }
}

void mqtt_service_init(void) {
    mqtt_state.client = mqtt_client_new();
    mqtt_state.connected = false;
}

void mqtt_service_connect(void) {
    if (mqtt_state.client == NULL) return;
    
    if (mqtt_state.connected) return; // Já conectado

    // Converte String IP para ip_addr_t
    if (!ip4addr_aton(MQTT_BROKER_IP, &broker_addr)) {
        printf("[MQTT] IP Invalido!\n");
        return;
    }

    struct mqtt_connect_client_info_t ci;
    memset(&ci, 0, sizeof(ci));
    ci.client_id = "pico_health_hub";
    ci.client_user = MQTT_USER;
    ci.client_pass = MQTT_PASS;
    ci.keep_alive = 60;

    printf("[MQTT] Conectando em %s...\n", MQTT_BROKER_IP);
    
    // Inicia conexão assíncrona
    // cyw43_arch_lwip_begin/end são necessários para thread safety com FreeRTOS
    cyw43_arch_lwip_begin();
    mqtt_client_connect(mqtt_state.client, &broker_addr, MQTT_BROKER_PORT, mqtt_connection_cb, NULL, &ci);
    cyw43_arch_lwip_end();
}

bool mqtt_service_is_connected(void) {
    return mqtt_state.connected && mqtt_client_is_connected(mqtt_state.client);
}

bool mqtt_send_health_data(int sys, int dia, int bpm, int spo2, float temp) {
    if (!mqtt_service_is_connected()) {
        // Tenta reconectar se caiu
        mqtt_service_connect();
        return false;
    }

    char payload[256];
    // Formata JSON conforme definimos no RED
    snprintf(payload, sizeof(payload), 
        "{\"device_id\":\"health_hub_01\", \"sys\":%d, \"dia\":%d, \"bpm\":%d, \"spo2\":%d, \"temp\":%.1f}",
        sys, dia, bpm, spo2, temp
    );

    err_t err;
    u8_t qos = 1; /* 0, 1 or 2 */
    u8_t retain = 0;

    cyw43_arch_lwip_begin();
    err = mqtt_publish(mqtt_state.client, MQTT_TOPIC_DATA, payload, strlen(payload), qos, retain, mqtt_pub_request_cb, NULL);
    cyw43_arch_lwip_end();

    if(err != ERR_OK) {
        printf("[MQTT] Erro ao enfileirar publicacao: %d\n", err);
        return false;
    }
    
    printf("[MQTT] Enviando: %s\n", payload);
    return true;
}