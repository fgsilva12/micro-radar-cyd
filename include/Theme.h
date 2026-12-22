#pragma once

#include <LovyanGFX.hpp>

// Paleta unica do projeto: todas as cores saem daqui, em vez de literais espalhados
// pelos arquivos de desenho. A paleta ativa e trocada em tempo de execucao pela janela
// de configuracao, entao nada aqui pode ser constante de compilacao.
namespace Theme
{
    struct Palette
    {
        const char* name;
        float r, g, b;          // fator por canal aplicado sobre a intensidade
        bool altitudeColours;   // aeronaves coloridas por altitude, em vez da matiz unica
    };

    inline constexpr Palette PALETTES[] = {
        { "VERDE",    0.00f, 1.00f, 0.00f, false },
        { "AMBAR",    1.00f, 0.72f, 0.00f, false },
        { "CIANO",    0.00f, 0.85f, 1.00f, false },
        { "BRANCO",   1.00f, 1.00f, 1.00f, false },
        // A grade segue verde; so as aeronaves ganham cor propria.
        { "COLORIDO", 0.00f, 1.00f, 0.00f, true  },
    };
    inline constexpr int PALETTE_COUNT = sizeof(PALETTES) / sizeof(PALETTES[0]);

    // Faixas de altitude do modo COLORIDO, em metros, da mais baixa para a mais alta.
    // Mesma convencao do FlightRadar24 e do tar1090: baixo quente, alto frio - assim a
    // cor passa a carregar a altura, em vez de ser enfeite.
    struct AltitudeBand
    {
        float ceilingMeters;
        uint8_t r, g, b;
    };

    inline constexpr AltitudeBand ALTITUDE_BANDS[] = {
        {  1200.0f, 255,  70,  50 },  // vermelho
        {  3000.0f, 255, 150,  40 },  // laranja
        {  6000.0f, 240, 225,  70 },  // amarelo
        {  9000.0f,  95, 225,  95 },  // verde
        { 12000.0f,  80, 205, 255 },  // ciano
        { 99000.0f, 185, 140, 255 },  // violeta
    };
    inline constexpr int ALTITUDE_BAND_COUNT = sizeof(ALTITUDE_BANDS) / sizeof(ALTITUDE_BANDS[0]);

    // Niveis semanticos, do primeiro plano ao fundo. A distancia entre eles e o que
    // garante que o dado da aeronave continue legivel por cima da grade.
    constexpr uint8_t LEVEL_FG = 255;     // aeronaves, titulos, texto ativo
    constexpr uint8_t LEVEL_ACCENT = 200; // setas do rodape, engrenagem, linha de varredura
    constexpr uint8_t LEVEL_LABEL = 130;  // rotulos de grau do radar
    constexpr uint8_t LEVEL_DIM = 110;    // contornos e estado desligado
    constexpr uint8_t LEVEL_GRID = 70;    // aneis de alcance e marcas de grau

    inline int currentIndex = 0;

    // Sobe a cada troca de paleta. Quem mantiver cor em cache - como os icones de
    // aeronave recoloridos - compara com este valor para saber que precisa refazer.
    inline uint32_t generation = 1;

    inline void Set(int index)
    {
        if (index < 0) index = PALETTE_COUNT - 1;
        if (index >= PALETTE_COUNT) index = 0;
        if (index == currentIndex) return;

        currentIndex = index;
        generation++;
    }

    inline void Next() { Set(currentIndex + 1); }
    [[nodiscard]] inline int Current() { return currentIndex; }
    [[nodiscard]] inline const char* CurrentName() { return PALETTES[currentIndex].name; }
    [[nodiscard]] inline uint32_t Generation() { return generation; }

    // Converte uma intensidade 0-255 na matiz ativa. Aceita nivel arbitrario porque o
    // rastro da varredura precisa de um gradiente continuo, e nao de um dos niveis.
    [[nodiscard]] inline uint32_t Shade(uint8_t level)
    {
        const Palette& p = PALETTES[currentIndex];
        return lgfx::color888(
            static_cast<uint8_t>(level * p.r),
            static_cast<uint8_t>(level * p.g),
            static_cast<uint8_t>(level * p.b));
    }

    // Mesma cor em RGB565, para recolorir bitmaps de icone
    [[nodiscard]] inline uint16_t Shade565(uint8_t level)
    {
        const Palette& p = PALETTES[currentIndex];
        return lgfx::color565(
            static_cast<uint8_t>(level * p.r),
            static_cast<uint8_t>(level * p.g),
            static_cast<uint8_t>(level * p.b));
    }

    [[nodiscard]] inline uint32_t Background() { return lgfx::color888(0, 0, 0); }
    [[nodiscard]] inline uint32_t Foreground() { return Shade(LEVEL_FG); }
    [[nodiscard]] inline uint32_t Accent() { return Shade(LEVEL_ACCENT); }
    [[nodiscard]] inline uint32_t Label() { return Shade(LEVEL_LABEL); }
    [[nodiscard]] inline uint32_t Dim() { return Shade(LEVEL_DIM); }
    [[nodiscard]] inline uint32_t Grid() { return Shade(LEVEL_GRID); }

    // --- cor das aeronaves -----------------------------------------------------
    // Fora do modo COLORIDO estas funcoes devolvem o primeiro plano da paleta, de modo
    // que o codigo de desenho chama sempre as mesmas e nao precisa saber do modo.

    [[nodiscard]] inline bool AircraftColoursByAltitude()
    {
        return PALETTES[currentIndex].altitudeColours;
    }

    [[nodiscard]] inline const AltitudeBand& BandFor(float altitudeMeters)
    {
        for (int i = 0; i < ALTITUDE_BAND_COUNT; i++)
            if (altitudeMeters < ALTITUDE_BANDS[i].ceilingMeters)
                return ALTITUDE_BANDS[i];

        return ALTITUDE_BANDS[ALTITUDE_BAND_COUNT - 1];
    }

    [[nodiscard]] inline uint32_t AircraftShade(float altitudeMeters)
    {
        if (!AircraftColoursByAltitude()) return Foreground();

        const AltitudeBand& band = BandFor(altitudeMeters);
        return lgfx::color888(band.r, band.g, band.b);
    }

    // Mesma cor em RGB565, para recolorir o bitmap do icone
    [[nodiscard]] inline uint16_t AircraftShade565(float altitudeMeters)
    {
        if (!AircraftColoursByAltitude()) return Shade565(LEVEL_FG);

        const AltitudeBand& band = BandFor(altitudeMeters);
        return lgfx::color565(band.r, band.g, band.b);
    }
}
