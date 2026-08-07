#pragma once

#include "LGFX.h"
#include "TouchButton.h"
#include "ConfigurationWebServer.h"

// Janela de configuracao desenhada por cima do radar. Enquanto ela esta aberta o
// main.cpp deixa de empurrar o sprite do radar, entao o que e desenhado aqui
// permanece na tela sem concorrencia; ao fechar, o radar volta a se repintar sozinho
// no quadro seguinte e so os elementos fixos precisam de redesenho.
//
// Entram aqui apenas controles operaveis por toque. Latitude, longitude e credenciais
// da OpenSky continuam so na pagina web, por serem texto livre - digitar isso num
// teclado virtual em tela resistiva seria sofrido.
//
// Salvar grava tudo na NVS e reinicia a placa. O restart evita ter de propagar cada
// ajuste em tempo real (o AircraftManager, por exemplo, le sua configuracao uma unica
// vez no Initialise()) e e o mesmo comportamento que a pagina web ja tem.
class ConfigWindow
{
public:
    ConfigWindow(LGFX& tftGfx, ConfigurationWebServer& config)
        : tft(tftGfx), configServer(config)
    {
    }

    [[nodiscard]] bool IsOpen() const { return open; }

    // le a configuracao atual para as copias de trabalho e desenha a janela
    void Open();

    // Trata um toque enquanto a janela esta aberta. Devolve true se a janela acabou de
    // fechar, sinalizando ao chamador que os elementos fixos do radar precisam voltar.
    bool HandleTouch(int px, int py);

private:
    // Indices das linhas. A ordem aqui define a ordem na tela.
    enum Row
    {
        ROW_BRIGHT_MAX = 0,
        ROW_BRIGHT_MIN,
        ROW_SCANLINE,
        ROW_INFO_TEXT,
        ROW_TRIANGLE,
        ROW_THEME,
        ROW_WIFI,
        ROW_COUNT
    };

    // Comeca em 30 para nao cortar a engrenagem, que termina em y=28, e vai ate a base
    // da tela - com sete linhas nao sobra folga para centralizar a janela.
    static constexpr int WIN_X = 8;
    static constexpr int WIN_Y = 30;
    static constexpr int WIN_W = 224;
    static constexpr int WIN_H = 290;

    // 33px por linha e o que faz sete linhas mais a barra caberem nos 320px de altura
    static constexpr int ROW_H = 33;
    static constexpr int ROW_TOP = WIN_Y + 6;

    // Controles das linhas com stepper, em coordenadas absolutas de tela. O vao entre
    // os botoes precisa comportar tres digitos em tamanho 2 (36px) sem encostar neles.
    static constexpr int STEP_MINUS_X = WIN_X + 100;
    static constexpr int STEP_PLUS_X = WIN_X + 182;
    static constexpr int STEP_BTN_W = 34;
    static constexpr int STEP_VALUE_CX = WIN_X + 157;

    // area do valor liga/desliga e do botao de largura total do WiFi
    static constexpr int TOGGLE_X = WIN_X + 142;
    static constexpr int TOGGLE_W = 80;

    static constexpr int BAR_Y = ROW_TOP + ROW_COUNT * ROW_H + 4;
    static constexpr int BAR_H = 36;

    static constexpr int BRIGHT_STEP = 5;

    LGFX& tft;
    ConfigurationWebServer& configServer;

    bool open = false;

    // copias de trabalho: so vao para a NVS quando o usuario confirma em Salvar,
    // de modo que Cancelar realmente descarte as alteracoes
    int brightMax = 100;
    int brightMin = 4;
    bool scanline = true;
    bool infoText = true;
    bool triangle = true;

    // O tema e aplicado ao vivo para servir de previa, entao nao basta guardar a copia
    // de trabalho: e preciso lembrar o valor de entrada para o VOLTAR poder desfazer.
    int themeOnOpen = 0;

    [[nodiscard]] static int RowY(int index) { return ROW_TOP + index * ROW_H; }
    [[nodiscard]] static TouchButton MinusButton(int index);
    [[nodiscard]] static TouchButton PlusButton(int index);
    [[nodiscard]] static TouchButton ToggleButton(int index);
    [[nodiscard]] static TouchButton ThemeButton();
    [[nodiscard]] static TouchButton WifiButton();
    [[nodiscard]] static TouchButton CancelButton();
    [[nodiscard]] static TouchButton SaveButton();

    void DrawFrame();
    void DrawStepperRow(int index, const char* label, int value);
    void DrawToggleRow(int index, const char* label, bool value);
    void DrawWideButton(const TouchButton& btn, const String& label, bool highlighted);
    void DrawThemeRow();
    void DrawBottomBar();

    void Save();
    void ForgetWifi();
};
