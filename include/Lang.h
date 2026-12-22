#pragma once

#include <Arduino.h>

// Textos da interface nos idiomas disponiveis. Tudo que aparece na tela passa por
// aqui, em vez de ficar escrito direto no codigo de desenho.
//
// O idioma e escolhido na pagina de configuracao e gravado na NVS. Trocar exige
// reiniciar, como as demais opcoes do projeto - as telas sao desenhadas uma vez e
// nao reagem a mudanca em tempo real.
namespace Lang
{
    enum Locale
    {
        PT_BR = 0,
        EN_US = 1,
        LOCALE_COUNT
    };

    // A ordem aqui tem de bater com a ordem das colunas em STRINGS abaixo.
    enum Key
    {
        BRIGHT_MAX = 0,
        BRIGHT_MIN,
        SCANLINE,
        INFO_TEXT,
        TRIANGLES,
        THEME,
        CHANGE_WIFI,
        BACK,
        SAVE,
        SAVING,
        FORGETTING_1,
        FORGETTING_2,
        YES,
        NO,
        DISTANCE,
        ALTITUDE,
        SPEED,
        VERTICAL,
        HEADING,
        SQUAWK,
        ORIGIN,
        CLOSE,
        DEGREES,
        CONNECTING_WIFI,
        SETUP,
        HOTSPOT_PROMPT,
        KEY_COUNT
    };

    inline constexpr const char* STRINGS[KEY_COUNT][LOCALE_COUNT] = {
        //  PT-BR               EN-US
        { "Brilho max",     "Max bright"   },  // BRIGHT_MAX
        { "Brilho min",     "Min bright"   },  // BRIGHT_MIN
        { "Varredura",      "Sweep"        },  // SCANLINE
        { "Info aeronave",  "Aircraft info"},  // INFO_TEXT
        { "Avioes dir.",    "Directional"  },  // TRIANGLES
        { "TEMA: ",         "THEME: "      },  // THEME
        { "TROCAR WIFI",    "CHANGE WIFI"  },  // CHANGE_WIFI
        { "VOLTAR",         "BACK"         },  // BACK
        { "SALVAR",         "SAVE"         },  // SAVE
        { "Salvando...",    "Saving..."    },  // SAVING
        { "Esquecendo",     "Forgetting"   },  // FORGETTING_1
        { "a rede...",      "network..."   },  // FORGETTING_2
        { "SIM",            "ON"           },  // YES
        { "NAO",            "OFF"          },  // NO
        { "Distancia",      "Distance"     },  // DISTANCE
        { "Altitude",       "Altitude"     },  // ALTITUDE
        { "Velocidade",     "Speed"        },  // SPEED
        { "Vertical",       "Vertical"     },  // VERTICAL
        { "Rumo",           "Heading"      },  // HEADING
        { "Squawk",         "Squawk"       },  // SQUAWK
        { "Origem",         "Origin"       },  // ORIGIN
        { "FECHAR",         "CLOSE"        },  // CLOSE
        { "graus",          "deg"          },  // DEGREES
        { "Conectando WiFi...", "Connecting to WiFi..." }, // CONNECTING_WIFI
        { "- CONFIGURACAO -",   "- SETUP -"             }, // SETUP
        { "Conecte-se a esta rede WiFi:", "Connect to this WiFi hotspot:" }, // HOTSPOT_PROMPT
    };

    inline int current = PT_BR;

    inline void Set(int locale)
    {
        if (locale < 0 || locale >= LOCALE_COUNT) locale = PT_BR;
        current = locale;
    }

    [[nodiscard]] inline int Current() { return current; }

    // Texto na lingua ativa
    [[nodiscard]] inline const char* T(Key key) { return STRINGS[key][current]; }
}
