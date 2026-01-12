#ifndef WIFI_CONNECT_H
#define WIFI_CONNECT_H

#include "pico/stdlib.h"
#include "pico/cyw43_arch.h"

// Defina suas credenciais aqui ou passe via argumento (mais seguro)
#define WIFI_SSID "WIFI_SSID"
#define WIFI_PASS "WIFI_PASS"

/**
 * @brief Inicializa o chip Wi-Fi e conecta na rede.
 * Esta função é BLOQUEANTE (pode demorar alguns segundos).
 * @return true se conectado com sucesso.
 */
bool wifi_init_station(void);

/**
 * @brief Verifica se está conectado.
 */
bool wifi_is_connected(void);

#endif