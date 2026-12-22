// O WiFiManager precisa vir antes de qualquer coisa que puxe o ESPAsyncWebServer: os
// dois declaram os enums HTTP_*, e so quem chega depois detecta que ja existem. Na
// ordem inversa o compilador acusa conflito de declaracao. O main.cpp segue a mesma
// ordem pelo mesmo motivo.
#include <WiFiManager.h>

#include "ConfigWindow.h"
#include "Theme.h"
#include "Lang.h"

// Apelidos como funcoes, e nao como constantes: a paleta muda em tempo de execucao, e
// uma constante de escopo de arquivo ficaria congelada na cor do boot.
namespace
{
    inline uint32_t COLOR_BG() { return Theme::Background(); }
    inline uint32_t COLOR_FG() { return Theme::Foreground(); }
    inline uint32_t COLOR_DIM() { return Theme::Dim(); }
}

TouchButton ConfigWindow::MinusButton(int index)
{
    return { STEP_MINUS_X, RowY(index) + 1, STEP_BTN_W, ROW_H - 4 };
}

TouchButton ConfigWindow::PlusButton(int index)
{
    return { STEP_PLUS_X, RowY(index) + 1, STEP_BTN_W, ROW_H - 4 };
}

TouchButton ConfigWindow::ToggleButton(int index)
{
    return { TOGGLE_X, RowY(index) + 1, TOGGLE_W, ROW_H - 4 };
}

TouchButton ConfigWindow::ThemeButton()
{
    return { WIN_X + 8, RowY(ROW_THEME) + 1, WIN_W - 16, ROW_H - 4 };
}

TouchButton ConfigWindow::WifiButton()
{
    return { WIN_X + 8, RowY(ROW_WIFI) + 1, WIN_W - 16, ROW_H - 4 };
}

TouchButton ConfigWindow::CancelButton()
{
    return { WIN_X + 6, BAR_Y, (WIN_W - 18) / 2, BAR_H };
}

TouchButton ConfigWindow::SaveButton()
{
    const int w = (WIN_W - 18) / 2;
    return { WIN_X + WIN_W - 6 - w, BAR_Y, w, BAR_H };
}

void ConfigWindow::Open()
{
    // le a configuracao gravada; valor ausente ou zerado cai no padrao, o que cobre
    // o primeiro uso antes de a configuracao existir
    brightMax = configServer.GetStoredString("bright-max").toInt();
    if (brightMax <= 0) brightMax = 100;
    brightMin = configServer.GetStoredString("bright-min").toInt();
    if (brightMin <= 0) brightMin = 4;

    // nas chaves booleanas, string vazia significa "nunca configurado": o padrao do
    // projeto e ligado, entao so "false" desliga
    scanline = configServer.GetStoredString("scanline") != "false";
    infoText = configServer.GetStoredString("infotext") != "false";
    triangle = configServer.GetStoredString("triangle") != "false";
    themeOnOpen = Theme::Current();

    open = true;
    DrawFrame();
}

void ConfigWindow::DrawFrame()
{
    tft.fillRect(WIN_X, WIN_Y, WIN_W, WIN_H, COLOR_BG());
    tft.drawRect(WIN_X, WIN_Y, WIN_W, WIN_H, COLOR_FG());

    DrawStepperRow(ROW_BRIGHT_MAX, Lang::T(Lang::BRIGHT_MAX), brightMax);
    DrawStepperRow(ROW_BRIGHT_MIN, Lang::T(Lang::BRIGHT_MIN), brightMin);
    DrawToggleRow(ROW_SCANLINE, Lang::T(Lang::SCANLINE), scanline);
    DrawToggleRow(ROW_INFO_TEXT, Lang::T(Lang::INFO_TEXT), infoText);
    DrawToggleRow(ROW_TRIANGLE, Lang::T(Lang::TRIANGLES), triangle);
    DrawThemeRow();
    DrawWideButton(WifiButton(), Lang::T(Lang::CHANGE_WIFI), false);
    DrawBottomBar();
}

void ConfigWindow::DrawThemeRow()
{
    DrawWideButton(ThemeButton(), String(Lang::T(Lang::THEME)) + Theme::CurrentName(), false);
}

void ConfigWindow::DrawStepperRow(int index, const char* label, int value)
{
    const int y = RowY(index);
    const int centreY = y + ROW_H / 2 - 1;

    tft.fillRect(WIN_X + 1, y, WIN_W - 2, ROW_H - 2, COLOR_BG());

    tft.setTextColor(COLOR_FG());
    tft.setTextSize(1);
    tft.setTextDatum(lgfx::middle_left);
    tft.drawString(label, WIN_X + 8, centreY);

    const TouchButton minus = MinusButton(index);
    const TouchButton plus = PlusButton(index);
    tft.drawRect(minus.x, minus.y, minus.w, minus.h, COLOR_DIM());
    tft.drawRect(plus.x, plus.y, plus.w, plus.h, COLOR_DIM());

    tft.setTextSize(2);
    tft.setTextDatum(lgfx::middle_center);
    tft.drawString("-", minus.x + minus.w / 2, centreY);
    tft.drawString("+", plus.x + plus.w / 2, centreY);
    tft.drawString(String(value), STEP_VALUE_CX, centreY);

    tft.setTextDatum(lgfx::top_left);
}

void ConfigWindow::DrawToggleRow(int index, const char* label, bool value)
{
    const int y = RowY(index);
    const int centreY = y + ROW_H / 2 - 1;

    tft.fillRect(WIN_X + 1, y, WIN_W - 2, ROW_H - 2, COLOR_BG());

    tft.setTextColor(COLOR_FG());
    tft.setTextSize(1);
    tft.setTextDatum(lgfx::middle_left);
    tft.drawString(label, WIN_X + 8, centreY);

    // ligado aparece preenchido e desligado so contornado, para o estado ser legivel
    // de relance sem depender de ler a palavra
    const TouchButton toggle = ToggleButton(index);
    if (value) {
        tft.fillRect(toggle.x, toggle.y, toggle.w, toggle.h, COLOR_FG());
        tft.setTextColor(COLOR_BG());
    } else {
        tft.drawRect(toggle.x, toggle.y, toggle.w, toggle.h, COLOR_DIM());
        tft.setTextColor(COLOR_DIM());
    }

    tft.setTextSize(2);
    tft.setTextDatum(lgfx::middle_center);
    tft.drawString(value ? Lang::T(Lang::YES) : Lang::T(Lang::NO), toggle.x + toggle.w / 2, centreY);

    tft.setTextColor(COLOR_FG());
    tft.setTextDatum(lgfx::top_left);
}

void ConfigWindow::DrawWideButton(const TouchButton& btn, const String& label, bool highlighted)
{
    if (highlighted) {
        tft.fillRect(btn.x, btn.y, btn.w, btn.h, COLOR_FG());
        tft.setTextColor(COLOR_BG());
    } else {
        tft.fillRect(btn.x, btn.y, btn.w, btn.h, COLOR_BG());
        tft.drawRect(btn.x, btn.y, btn.w, btn.h, COLOR_FG());
        tft.setTextColor(COLOR_FG());
    }

    tft.setTextSize(2);
    tft.setTextDatum(lgfx::middle_center);
    tft.drawString(label, btn.x + btn.w / 2, btn.y + btn.h / 2 - 1);

    tft.setTextColor(COLOR_FG());
    tft.setTextDatum(lgfx::top_left);
}

void ConfigWindow::DrawBottomBar()
{
    DrawWideButton(CancelButton(), Lang::T(Lang::BACK), false);
    DrawWideButton(SaveButton(), Lang::T(Lang::SAVE), true);
}

void ConfigWindow::Save()
{
    // o minimo nunca passa do maximo, senao o brilho aumentaria no escuro
    if (brightMin > brightMax) brightMin = brightMax;

    configServer.SetStoredString("bright-max", String(brightMax));
    configServer.SetStoredString("bright-min", String(brightMin));
    configServer.SetStoredString("scanline", scanline ? "true" : "false");
    configServer.SetStoredString("infotext", infoText ? "true" : "false");
    configServer.SetStoredString("triangle", triangle ? "true" : "false");
    configServer.SetStoredString("theme", String(Theme::Current()));

    tft.fillScreen(COLOR_BG());
    tft.setTextColor(COLOR_FG());
    tft.setTextSize(2);
    tft.setTextDatum(lgfx::middle_center);
    tft.drawString(Lang::T(Lang::SAVING), tft.width() / 2, tft.height() / 2);
    tft.setTextDatum(lgfx::top_left);

    delay(700);
    ESP.restart();
}

void ConfigWindow::ForgetWifi()
{
    // Apaga as credenciais e reinicia. No boot seguinte o autoConnect nao encontra
    // rede salva e sobe sozinho o portal de configuracao, que ja desenha as instrucoes
    // na tela pelo setAPCallback - por isso nao ha portal a abrir daqui.
    tft.fillScreen(COLOR_BG());
    tft.setTextColor(COLOR_FG());
    tft.setTextSize(2);
    tft.setTextDatum(lgfx::middle_center);
    tft.drawString(Lang::T(Lang::FORGETTING_1), tft.width() / 2, tft.height() / 2 - 14);
    tft.drawString(Lang::T(Lang::FORGETTING_2), tft.width() / 2, tft.height() / 2 + 14);
    tft.setTextDatum(lgfx::top_left);

    WiFiManager wm;
    wm.resetSettings();

    delay(1200);
    ESP.restart();
}

bool ConfigWindow::HandleTouch(int px, int py)
{
    if (!open) return false;

    // steppers de brilho
    if (MinusButton(ROW_BRIGHT_MAX).Contains(px, py)) {
        brightMax = max(5, brightMax - BRIGHT_STEP);
        if (brightMin > brightMax) {
            brightMin = brightMax;
            DrawStepperRow(ROW_BRIGHT_MIN, Lang::T(Lang::BRIGHT_MIN), brightMin);
        }
        DrawStepperRow(ROW_BRIGHT_MAX, Lang::T(Lang::BRIGHT_MAX), brightMax);
        return false;
    }
    if (PlusButton(ROW_BRIGHT_MAX).Contains(px, py)) {
        brightMax = min(100, brightMax + BRIGHT_STEP);
        DrawStepperRow(ROW_BRIGHT_MAX, Lang::T(Lang::BRIGHT_MAX), brightMax);
        return false;
    }
    if (MinusButton(ROW_BRIGHT_MIN).Contains(px, py)) {
        brightMin = max(1, brightMin - BRIGHT_STEP);
        DrawStepperRow(ROW_BRIGHT_MIN, Lang::T(Lang::BRIGHT_MIN), brightMin);
        return false;
    }
    if (PlusButton(ROW_BRIGHT_MIN).Contains(px, py)) {
        brightMin = min(brightMax, brightMin + BRIGHT_STEP);
        DrawStepperRow(ROW_BRIGHT_MIN, Lang::T(Lang::BRIGHT_MIN), brightMin);
        return false;
    }

    // liga/desliga
    if (ToggleButton(ROW_SCANLINE).Contains(px, py)) {
        scanline = !scanline;
        DrawToggleRow(ROW_SCANLINE, Lang::T(Lang::SCANLINE), scanline);
        return false;
    }
    if (ToggleButton(ROW_INFO_TEXT).Contains(px, py)) {
        infoText = !infoText;
        DrawToggleRow(ROW_INFO_TEXT, Lang::T(Lang::INFO_TEXT), infoText);
        return false;
    }
    if (ToggleButton(ROW_TRIANGLE).Contains(px, py)) {
        triangle = !triangle;
        DrawToggleRow(ROW_TRIANGLE, Lang::T(Lang::TRIANGLES), triangle);
        return false;
    }

    if (ThemeButton().Contains(px, py)) {
        // aplica na hora e repinta a janela inteira: o proprio painel de configuracao
        // vira a previa do tema, sem depender de salvar e reiniciar para ver a cor
        Theme::Next();
        DrawFrame();
        return false;
    }

    if (WifiButton().Contains(px, py)) {
        ForgetWifi(); // nao retorna
        return false;
    }

    if (SaveButton().Contains(px, py)) {
        Save(); // nao retorna
        return false;
    }

    if (CancelButton().Contains(px, py)) {
        Theme::Set(themeOnOpen); // desfaz a previa de tema, se houve troca
        open = false;
        return true; // avisa o chamador para restaurar os elementos fixos do radar
    }

    return false;
}
