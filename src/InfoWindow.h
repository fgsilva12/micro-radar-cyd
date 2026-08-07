#pragma once

#include <vector>

#include "LGFX.h"
#include "TouchButton.h"
#include "AircraftManager.h"

// Janela de detalhes de uma aeronave, desenhada por cima do radar - mesmo mecanismo da
// ConfigWindow: enquanto esta aberta o main.cpp deixa de empurrar o sprite, entao o que
// se desenha aqui permanece.
//
// Abre com a aeronave mais proxima do ponto tocado, e as setas percorrem as demais.
// Tocar direto no icone seria pouco confiavel sozinho - ele tem 15px, o touch resistivo
// erra alguns pixels e a aeronave ainda se move - por isso o toque so precisa cair por
// perto, e as setas cobrem o caso de duas aeronaves proximas.
class InfoWindow
{
public:
    explicit InfoWindow(LGFX& tftGfx) : tft(tftGfx) {}

    [[nodiscard]] bool IsOpen() const { return open; }

    // recebe a copia ja pronta das aeronaves e o indice inicial; nao faz nada se a
    // lista estiver vazia
    void Open(const std::vector<AircraftInfo>& list, int index);

    // trata um toque; devolve true se a janela acabou de fechar, para que o chamador
    // redesenhe os elementos fixos do radar
    bool HandleTouch(int px, int py);

private:
    static constexpr int WIN_X = 8;
    static constexpr int WIN_Y = 30;
    static constexpr int WIN_W = 224;
    static constexpr int WIN_H = 286;

    static constexpr int HEADER_H = 44;
    static constexpr int ROW_H = 26;
    static constexpr int ROW_TOP = WIN_Y + HEADER_H + 4;
    static constexpr int ROW_COUNT = 7;

    static constexpr int BAR_H = 38;
    static constexpr int BAR_Y = WIN_Y + WIN_H - BAR_H - 6;

    LGFX& tft;

    bool open = false;
    std::vector<AircraftInfo> aircraft;
    int index = 0;

    [[nodiscard]] static TouchButton PrevButton();
    [[nodiscard]] static TouchButton NextButton();
    [[nodiscard]] static TouchButton CloseButton();

    void DrawFrame();
    void DrawRow(int slot, const char* label, const String& value);
    void DrawButton(const TouchButton& btn, const String& label);
};
