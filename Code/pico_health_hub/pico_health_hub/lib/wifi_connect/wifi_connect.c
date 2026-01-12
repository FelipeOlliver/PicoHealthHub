#include "wifi_connect.h"
#include <stdio.h>

bool wifi_init_station(void) {
    // Inicializa a arquitetura Wi-Fi (necessário para usar o LED da placa também)
    if (cyw43_arch_init()) {
        printf("[WIFI] Erro ao inicializar cyw43_arch\n");
        return false;
    }

    cyw43_arch_enable_sta_mode();

    printf("[WIFI] Conectando ao Wi-Fi: %s...\n", WIFI_SSID);
    
    // Tenta conectar (Timeout de 30 segundos)
    if (cyw43_arch_wifi_connect_timeout_ms(WIFI_SSID, WIFI_PASS, CYW43_AUTH_WPA2_AES_PSK, 30000)) {
        printf("[WIFI] Falha na conexao.\n");
        return false;
    }

    printf("[WIFI] Conectado! IP: %s\n", ip4addr_ntoa(netif_ip4_addr(netif_list)));
    return true;
}

bool wifi_is_connected(void) {
    return (cyw43_tcpip_link_status(&cyw43_state, CYW43_ITF_STA) == CYW43_LINK_UP);
}