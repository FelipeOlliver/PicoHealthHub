# Define nossas bibliotecas customizadas que não têm seu próprio CMake
add_library(max30102_lib STATIC ../lib/max30102/max30102.c)
target_include_directories(max30102_lib PUBLIC ${CMAKE_CURRENT_LIST_DIR}/../lib/max30102)
target_link_libraries(max30102_lib pico_stdlib hardware_gpio hardware_i2c)

add_library(onewire_lib STATIC ../lib/onewire/ds18b20.c)
target_include_directories(onewire_lib PUBLIC ${CMAKE_CURRENT_LIST_DIR}/../lib/onewire)
target_link_libraries(onewire_lib pico_stdlib hardware_pio)

add_library(ssd1306_lib STATIC ../lib/ssd1306/oled_driver.c)
target_include_directories(ssd1306_lib PUBLIC ${CMAKE_CURRENT_LIST_DIR}/../lib/ssd1306)
target_link_libraries(ssd1306_lib pico_stdlib hardware_i2c)

add_library(io_lib STATIC ../lib/io/io.c)
target_include_directories(io_lib PUBLIC ${CMAKE_CURRENT_LIST_DIR}/../lib/io)
target_link_libraries(io_lib pico_stdlib hardware_pwm hardware_gpio)

add_library(joystick_lib STATIC ../lib/joystick/joystick.c)
target_include_directories(joystick_lib PUBLIC ${CMAKE_CURRENT_LIST_DIR}/../lib/joystick)
target_link_libraries(joystick_lib pico_stdlib hardware_adc)

add_library(uart_pressure_lib STATIC ../lib/uart_pressure/uart_pressure.c)
target_include_directories(uart_pressure_lib PUBLIC ${CMAKE_CURRENT_LIST_DIR}/../lib/uart_pressure)
target_link_libraries(uart_pressure_lib pico_stdlib hardware_uart)

add_library(mic_lib STATIC ../lib/mic/mic.c)
target_include_directories(mic_lib PUBLIC ${CMAKE_CURRENT_LIST_DIR}/../lib/mic)
target_link_libraries(mic_lib pico_stdlib hardware_adc hardware_dma)

add_library(adc_filters_lib STATIC ../lib/adc_filters/adc_filters.c)
target_include_directories(adc_filters_lib PUBLIC ${CMAKE_CURRENT_LIST_DIR}/../lib/adc_filters)
target_link_libraries(adc_filters_lib pico_stdlib)

add_library(wifi_connect_lib STATIC ../lib/wifi_connect/wifi_connect.c)
target_include_directories(wifi_connect_lib PUBLIC ${CMAKE_CURRENT_LIST_DIR}/../lib/wifi_connect)
target_link_libraries(wifi_connect_lib pico_stdlib pico_cyw43_arch_lwip_threadsafe_background)

add_library(wifi_mqtt_lib STATIC ../lib/wifi_mqtt/mqtt_client.c)
target_include_directories(wifi_mqtt_lib PUBLIC ${CMAKE_CURRENT_LIST_DIR}/../lib/wifi_mqtt)
target_link_libraries(wifi_mqtt_lib pico_stdlib pico_cyw43_arch_lwip_threadsafe_background)


# Cria o executável final com nossos arquivos .c
add_executable(${PROJECT_NAME}
    pico_health_hub.c
)

target_compile_definitions(${PROJECT_NAME} PRIVATE
    WIFI_SSID="WIFI_SSID"
    WIFI_PASSWORD="WIFI_PASSWORD"
    MQTT_SERVER="MQTT_SERVER"
    MQTT_USERNAME="MQTT_USERNAME"
    MQTT_PASSWORD="MQTT_PASSWORD"
)

# Linka todas as bibliotecas que nosso programa precisa
target_link_libraries(${PROJECT_NAME}
    # SDK
    pico_stdlib
    hardware_spi
    hardware_pwm
    pico_sync
    hardware_i2c 
    hardware_timer
    hardware_adc
    pico_cyw43_arch_none
    
    # FreeRTOS
    FreeRTOS-Kernel
    FreeRTOS-Kernel-Heap4
    
    # Nossas Bibliotecas
    max30102_lib
    onewire_lib              
)

# Adiciona o diretório de include do FreeRTOSConfig.h (que está na pasta pai "..")
target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_CURRENT_LIST_DIR}/.. 
)

# Gera os arquivos de saída (.uf2, etc.)
pico_add_extra_outputs(${PROJECT_NAME})