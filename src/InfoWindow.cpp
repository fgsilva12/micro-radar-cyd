#include "InfoWindow.h"
#include "Theme.h"
#include "Lang.h"

TouchButton InfoWindow::PrevButton()
{
    return { WIN_X + 6, BAR_Y, 52, BAR_H };
}

TouchButton InfoWindow::NextButton()
{
    return { WIN_X + WIN_W - 6 - 52, BAR_Y, 52, BAR_H };
}

TouchButton InfoWindow::CloseButton()
{
    const int x = WIN_X + 6 + 52 + 4;
    const int w = (WIN_X + WIN_W - 6 - 52 - 4) - x;
    return { x, BAR_Y, w, BAR_H };
}

void InfoWindow::Open(const std::vector<AircraftInfo>& list, int startIndex)
{
    if (list.empty()) return;

    aircraft = list;
    index = constrain(startIndex, 0, static_cast<int>(aircraft.size()) - 1);
    open = true;
    DrawFrame();
}

void InfoWindow::DrawFrame()
{
    const AircraftInfo& a = aircraft[index];

    tft.fillRect(WIN_X, WIN_Y, WIN_W, WIN_H, Theme::Background());
    tft.drawRect(WIN_X, WIN_Y, WIN_W, WIN_H, Theme::Foreground());

    // cabecalho: callsign em destaque, com a posicao na lista ao lado
    tft.setTextColor(Theme::Foreground());
    tft.setTextSize(3);
    tft.setTextDatum(lgfx::middle_center);
    tft.drawString(a.callsign, WIN_X + WIN_W / 2, WIN_Y + 22);

    tft.setTextSize(1);
    tft.setTextColor(Theme::Dim());
    tft.drawString(String(index + 1) + "/" + String(aircraft.size()),
                   WIN_X + WIN_W / 2, WIN_Y + HEADER_H - 6);

    tft.drawFastHLine(WIN_X + 8, WIN_Y + HEADER_H, WIN_W - 16, Theme::Grid());

    // A OpenSky entrega altitude em metros e velocidade em m/s; a conversao para km/h
    // acontece no snapshot, entao aqui e so formatacao.
    DrawRow(0, Lang::T(Lang::DISTANCE), String(a.distanceKm, 1) + " km");
    DrawRow(1, Lang::T(Lang::ALTITUDE), String((int)a.altitudeM) + " m");
    DrawRow(2, Lang::T(Lang::SPEED), String((int)a.speedKmh) + " km/h");

    const String climb = (a.verticalRateMs >= 0 ? "+" : "") + String(a.verticalRateMs, 1) + " m/s";
    DrawRow(3, Lang::T(Lang::VERTICAL), climb);

    DrawRow(4, Lang::T(Lang::HEADING), String((int)a.headingDeg) + String(" ") + Lang::T(Lang::DEGREES));
    DrawRow(5, Lang::T(Lang::SQUAWK), a.squawk.isEmpty() ? "-" : a.squawk);
    DrawRow(6, Lang::T(Lang::ORIGIN), a.originCountry.isEmpty() ? "-" : a.originCountry);

    DrawButton(PrevButton(), "<");
    DrawButton(CloseButton(), Lang::T(Lang::CLOSE));
    DrawButton(NextButton(), ">");

    tft.setTextDatum(lgfx::top_left);
}

void InfoWindow::DrawRow(int slot, const char* label, const String& value)
{
    const int y = ROW_TOP + slot * ROW_H + ROW_H / 2;

    // rotulo apagado a esquerda e valor forte a direita: o olho corre pela coluna dos
    // valores sem precisar reler os rotulos a cada aeronave
    tft.setTextSize(1);
    tft.setTextColor(Theme::Dim());
    tft.setTextDatum(lgfx::middle_left);
    tft.drawString(label, WIN_X + 10, y);

    tft.setTextSize(2);
    tft.setTextColor(Theme::Foreground());
    tft.setTextDatum(lgfx::middle_right);
    tft.drawString(value, WIN_X + WIN_W - 10, y);
}

void InfoWindow::DrawButton(const TouchButton& btn, const String& label)
{
    tft.fillRect(btn.x, btn.y, btn.w, btn.h, Theme::Background());
    tft.drawRect(btn.x, btn.y, btn.w, btn.h, Theme::Foreground());

    tft.setTextSize(2);
    tft.setTextColor(Theme::Foreground());
    tft.setTextDatum(lgfx::middle_center);
    tft.drawString(label, btn.x + btn.w / 2, btn.y + btn.h / 2 - 1);
}

bool InfoWindow::HandleTouch(int px, int py)
{
    if (!open) return false;

    const int count = static_cast<int>(aircraft.size());

    if (PrevButton().Contains(px, py)) {
        index = (index - 1 + count) % count; // circula, para nao haver ponta morta
        DrawFrame();
        return false;
    }

    if (NextButton().Contains(px, py)) {
        index = (index + 1) % count;
        DrawFrame();
        return false;
    }

    if (CloseButton().Contains(px, py)) {
        open = false;
        aircraft.clear();
        return true;
    }

    return false;
}
