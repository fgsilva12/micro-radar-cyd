#pragma once

#include <LovyanGFX.hpp>

// Configuracao do LGFX para a ESP32-2432S028R "CYD" (Cheap Yellow Display)
// LCD ILI9341 320x240 com touch resistivo (XPT2046).
//
// A ausencia do Light_PWM aqui e proposital: nesta placa o tft.setBrightness() nunca
// chegou ao painel, em nenhuma frequencia ou canal de PWM, enquanto acionar o GPIO21
// direto pelo LEDC funcionou em todos os canais testados. O backlight pertence
// portanto ao BoardPeripherals, e o tft.setBrightness() e um no-op de proposito.
class LGFX : public lgfx::LGFX_Device
{
    lgfx::Panel_ILI9341 _panel;
    lgfx::Bus_SPI _bus;
    lgfx::Touch_XPT2046 _touch;

public:
    LGFX(void)
    {
        {
            auto cfg = _bus.config();
            cfg.spi_host = VSPI_HOST;
            cfg.spi_mode = 0;
            cfg.freq_write = 40000000;
            cfg.freq_read = 16000000;
            cfg.spi_3wire = false;
            cfg.use_lock = true;
            cfg.dma_channel = SPI_DMA_CH_AUTO;
            cfg.pin_sclk = 14;
            cfg.pin_mosi = 13;
            cfg.pin_miso = 12;
            cfg.pin_dc = 2;
            _bus.config(cfg);
            _panel.setBus(&_bus);
        }
        {
            auto cfg = _panel.config();
            cfg.pin_cs = 15;
            cfg.pin_rst = -1;
            cfg.pin_busy = -1;
            cfg.panel_width = 320;
            cfg.panel_height = 240;
            cfg.offset_rotation = 7;
            cfg.invert = false;
            // Este painel e BGR: com rgb_order falso, vermelho e azul saem trocados.
            // Passou despercebido enquanto todo o projeto era verde, que e o canal do
            // meio e nao muda com a troca - so apareceu ao surgirem os temas ambar e
            // ciano, que apareciam como azul e amarelo.
            cfg.rgb_order = true;
            _panel.config(cfg);
        }
        {
            // Controlador de touch XPT2046, num barramento SPI proprio (separado do
            // barramento do display acima) - a ligacao padrao desta placa.
            auto cfg = _touch.config();
            // medido diretamente nesta unidade: a leitura bruta no canto superior
            // esquerdo da tela e (x=424, y=3715); no inferior direito, (x=3664, y=329).
            // O X bruto acompanha o eixo horizontal da tela e o Y bruto o vertical,
            // com o Y correndo no sentido inverso ao da tela.
            cfg.x_min = 3664;
            cfg.x_max = 424;
            cfg.y_min = 3715;
            cfg.y_max = 329;
            cfg.pin_int = 36;
            cfg.bus_shared = false;
            // o offset_rotation 1 desfaz a troca de eixos que a rotacao em retrato do
            // painel aplica a entrada do touch; sem ele o eixo X bruto comanda o eixo
            // vertical da tela e o toque fica 90 graus fora de lugar.
            cfg.offset_rotation = 1;
            cfg.spi_host = HSPI_HOST;
            cfg.freq = 1000000;
            cfg.pin_sclk = 25;
            cfg.pin_mosi = 32;
            cfg.pin_miso = 39;
            cfg.pin_cs = 33;
            _touch.config(cfg);
            _panel.setTouch(&_touch);
        }
        setPanel(&_panel);
    }
};