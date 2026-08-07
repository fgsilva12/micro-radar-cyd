#pragma once

// Area retangular sensivel ao toque. Vive num header proprio porque tanto a tela do
// radar quanto a janela de configuracao precisam dela.
struct TouchButton
{
    int x, y, w, h;

    [[nodiscard]] bool Contains(int px, int py) const
    {
        return px >= x && px < x + w && py >= y && py < y + h;
    }
};
