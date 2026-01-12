#include "oled_driver.h"
#include "ssd1306_font.h"
#include <string.h>
#include <ctype.h>

// Endereço padrão do OLED
#define SSD1306_I2C_ADDR _u(0x3C)

// Comandos de Controle
#define SSD1306_SET_MEM_MODE        _u(0x20)
#define SSD1306_SET_COL_ADDR        _u(0x21)
#define SSD1306_SET_PAGE_ADDR       _u(0x22)
#define SSD1306_SET_HORIZ_SCROLL    _u(0x26)
#define SSD1306_SET_DISP_START_LINE _u(0x40)
#define SSD1306_SET_CONTRAST        _u(0x81)
#define SSD1306_SET_CHARGE_PUMP     _u(0x8D)
#define SSD1306_SET_SEG_REMAP       _u(0xA0)
#define SSD1306_SET_ENTIRE_ON       _u(0xA4)
#define SSD1306_SET_ALL_ON          _u(0xA5)
#define SSD1306_SET_NORM_DISP       _u(0xA6)
#define SSD1306_SET_INV_DISP        _u(0xA7)
#define SSD1306_SET_MUX_RATIO       _u(0xA8)
#define SSD1306_SET_DISP            _u(0xAE)
#define SSD1306_SET_COM_OUT_DIR     _u(0xC0)
#define SSD1306_SET_COM_PIN_CFG     _u(0xDA)
#define SSD1306_SET_DISP_CLK_DIV    _u(0xD5)
#define SSD1306_SET_PRECHARGE       _u(0xD9)
#define SSD1306_SET_VCOM_DESEL      _u(0xDB)
#define SSD1306_SET_PAGE_ADDR       _u(0x22)

// Variáveis globais do driver
static i2c_inst_t *oled_i2c;
static uint8_t oled_buffer[SSD1306_WIDTH * SSD1306_HEIGHT / 8]; // 1024 bytes

// Função auxiliar para enviar comandos
static void oled_send_cmd(uint8_t cmd) {
    uint8_t data[2] = {0x00, cmd}; // 0x00 = Co=0, D/C#=0 (Command)
    i2c_write_blocking(oled_i2c, SSD1306_I2C_ADDR, data, 2, false);
}

void oled_init(i2c_inst_t *i2c_instance, uint sda_pin, uint scl_pin) {
    oled_i2c = i2c_instance;
    
    // Configura os pinos para I2C
    gpio_set_function(sda_pin, GPIO_FUNC_I2C);
    gpio_set_function(scl_pin, GPIO_FUNC_I2C);
    gpio_pull_up(sda_pin);
    gpio_pull_up(scl_pin);

    // Sequência de Inicialização padrão do SSD1306
    oled_send_cmd(SSD1306_SET_DISP | 0x00); // Display Off
    oled_send_cmd(SSD1306_SET_MEM_MODE);
    oled_send_cmd(0x00); // Horizontal Addressing Mode
    oled_send_cmd(SSD1306_SET_DISP_START_LINE | 0x00);
    oled_send_cmd(SSD1306_SET_SEG_REMAP | 0x01); // Column 127 mapped to SEG0
    oled_send_cmd(SSD1306_SET_MUX_RATIO);
    oled_send_cmd(SSD1306_HEIGHT - 1);
    oled_send_cmd(SSD1306_SET_COM_OUT_DIR | 0x08); // Scan from COM[N-1] to COM0
    oled_send_cmd(SSD1306_SET_DISP_CLK_DIV);
    oled_send_cmd(0x80);
    oled_send_cmd(SSD1306_SET_PRECHARGE);
    oled_send_cmd(0xF1);
    oled_send_cmd(SSD1306_SET_COM_PIN_CFG);
    oled_send_cmd(0x12);
    oled_send_cmd(SSD1306_SET_CONTRAST);
    oled_send_cmd(0xCF);
    oled_send_cmd(SSD1306_SET_VCOM_DESEL);
    oled_send_cmd(0x40);
    oled_send_cmd(SSD1306_SET_CHARGE_PUMP);
    oled_send_cmd(0x14);
    oled_send_cmd(SSD1306_SET_DISP | 0x01); // Display On

    oled_clear_buffer();
    oled_show();
}

void oled_clear_buffer(void) {
    memset(oled_buffer, 0, sizeof(oled_buffer));
}

void oled_show(void) {
    // Configura área de escrita para a tela inteira
    oled_send_cmd(SSD1306_SET_COL_ADDR);
    oled_send_cmd(0);
    oled_send_cmd(SSD1306_WIDTH - 1);
    oled_send_cmd(SSD1306_SET_PAGE_ADDR);
    oled_send_cmd(0);
    oled_send_cmd(SSD1306_HEIGHT/8 - 1);

    // Envia o buffer. 0x40 = Co=0, D/C#=1 (Data)
    // O ideal seria enviar em chunks se o buffer I2C for pequeno, 
    // mas o Pico aguenta writes maiores.
    
    uint8_t temp_buf[sizeof(oled_buffer) + 1];
    temp_buf[0] = 0x40; // Control byte para dados
    memcpy(&temp_buf[1], oled_buffer, sizeof(oled_buffer));
    
    i2c_write_blocking(oled_i2c, SSD1306_I2C_ADDR, temp_buf, sizeof(temp_buf), false);
}

// Lógica de Fonte (Simplificada)
static inline int get_font_index(uint8_t ch) {
    if (ch >= ' ' && ch <= 127) {
        return ch - ' ';
    }
    return 0; // Caractere não suportado
}

void oled_write_string(int16_t x, int16_t y, char *str) {
    // Supondo fonte 8x8 definida em ssd1306_font.h
    // O array font[] geralmente começa do caractere ' ' (espaço) ou 'A'
    // Precisa verificar seu ssd1306_font.h. 
    // Vou assumir que ele tem todos os caracteres ASCII imprimíveis.
    
    while (*str) {
        if (x > SSD1306_WIDTH - 8) break; // Sai se passar da largura
        
        int char_idx = get_font_index(*str);
        
        // Copia 8 bytes da fonte para o buffer
        // Nota: Isso depende de como sua fonte foi desenhada (vertical ou horizontal)
        // O código abaixo assume mapeamento vertical (comum em SSD1306)
        
        // Calcula a posição no buffer linear
        // y deve ser múltiplo de 8 (páginas) -> 0, 8, 16...
        int page = y / 8;
        int index = x + (page * SSD1306_WIDTH);
        
        for (int i = 0; i < 8; i++) {
             // font é array global do ssd1306_font.h
             oled_buffer[index + i] = font[char_idx * 8 + i];
        }
        
        x += 8;
        str++;
    }
}