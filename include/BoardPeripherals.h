#pragma once

#include <Arduino.h>

// Perifericos embarcados da placa ESP32-2432S028: o sensor de luz ambiente que
// comanda o backlight e o LED RGB de status. Chame Initialise() uma vez no setup()
// e as funcoes Update* a cada loop - nada aqui bloqueia.
//
// O backlight e acionado direto pelo periferico LEDC, e nao pelo Light_PWM do
// LovyanGFX. Nos testes desta placa o tft.setBrightness() nao surtiu efeito algum
// no painel, em nenhuma frequencia ou canal de PWM, enquanto o ledcWrite() no
// GPIO21 controlou o brilho corretamente em todos os canais testados - por isso o
// pino pertence a este modulo.
namespace BoardPeripherals
{
    constexpr int PIN_LDR = 34; // pino so de entrada, do ADC1: segue funcionando com o WiFi ligado
    constexpr int PIN_LED_RED = 4;
    constexpr int PIN_LED_GREEN = 16;
    constexpr int PIN_LED_BLUE = 17;
    constexpr int PIN_BACKLIGHT = 21;

    // desde o Arduino-ESP32 3.x o LEDC se configura por pino, e nao por canal
    constexpr int BACKLIGHT_PWM_FREQ = 5000;
    constexpr int BACKLIGHT_PWM_BITS = 8; // casa com a escala de brilho 0-255 abaixo

    // o LED RGB da placa e anodo comum: o canal acende quando o pino vai a LOW
    constexpr int LED_ON = LOW;
    constexpr int LED_OFF = HIGH;

    // O LDR fica entre o GPIO34 e o GND, com pull-up para 3V3, entao mais luz faz a
    // leitura CAIR - o extremo baixo desta faixa e claro, o alto e escuro.
    // Medido nesta unidade: iluminacao plena le 0 e o ambiente quase escuro chega a
    // ~986. O divisor da placa usa so a base da escala do ADC, dai os limites serem
    // bem menores do que os 0-4095 que o ADC poderia reportar.
    constexpr int LDR_READING_BRIGHT = 0;
    constexpr int LDR_READING_DARK = 1000;

    // Expoente aplicado a razao de escuridao (0 a 1). Quanto menor, mais cedo o
    // backlight reage a pequenas quedas de luz. Com 1.0 a resposta seria linear, o
    // que nesta placa espreme toda a faixa util no topo da escala de brilho.
    constexpr float LDR_RESPONSE_CURVE = 0.35f;

    // Escala absoluta do brilho percebido. Os limites efetivos ficam abaixo, em
    // variaveis, porque sao configuraveis pela pagina web.
    constexpr uint8_t BRIGHTNESS_SCALE = 255;
    constexpr int BRIGHTNESS_MAX_PERCENT_DEFAULT = 100;
    constexpr int BRIGHTNESS_MIN_PERCENT_DEFAULT = 4; // nunca apaga de vez, o radar continua legivel

    // Gama aplicada na conversao de brilho percebido para duty do PWM. O olho responde
    // ao brilho de forma logaritmica: escrever o valor percebido direto como duty faz
    // quase toda a variacao visivel se concentrar abaixo de duty 30, e o trecho de 255
    // a 100 parecer igual. Com a gama a variacao se espalha por toda a faixa.
    constexpr float BACKLIGHT_GAMMA = 2.2f;
    constexpr uint32_t DUTY_MIN = 5; // piso do duty, para a tela nunca apagar por completo

    // Intervalo curto e suavizacao forte: a constante de tempo fica em torno de meio
    // segundo, de modo que cobrir o sensor com a mao ja produz uma mudanca visivel,
    // em vez de o brilho percorrer so parte do caminho antes de a luz voltar.
    constexpr unsigned long LDR_SAMPLE_INTERVAL = 200;
    constexpr float LDR_SMOOTHING = 0.35f;
    constexpr int LDR_SAMPLE_COUNT = 8; // media por atualizacao; o ADC bruto e ruidoso

    constexpr int BLINK_COUNT = 3;
    constexpr unsigned long BLINK_STEP_MS = 150;

    inline unsigned long lastLdrSample = 0;
    inline float smoothedBrightness = BRIGHTNESS_SCALE;

    // limites efetivos da faixa, definidos por SetBrightnessRange a partir da config
    inline uint8_t brightnessMax = BRIGHTNESS_SCALE;
    inline uint8_t brightnessMin = BRIGHTNESS_SCALE * BRIGHTNESS_MIN_PERCENT_DEFAULT / 100;

    inline int blinkStepsRemaining = 0;
    inline unsigned long lastBlinkStep = 0;

    inline void Initialise()
    {
        pinMode(PIN_LED_RED, OUTPUT);
        pinMode(PIN_LED_GREEN, OUTPUT);
        pinMode(PIN_LED_BLUE, OUTPUT);
        digitalWrite(PIN_LED_RED, LED_OFF);
        digitalWrite(PIN_LED_GREEN, LED_OFF);
        digitalWrite(PIN_LED_BLUE, LED_OFF);

        // No Arduino-ESP32 3.x o canal precisa existir antes de receber atenuacao: sem
        // esta leitura descartada o boot acusa "Pin is not configured as analog channel"
        // e a atenuacao nao e aplicada.
        analogRead(PIN_LDR);
        analogSetPinAttenuation(PIN_LDR, ADC_11db); // faixa de entrada completa, 0-3.3V

        // toma posse do pino do backlight; roda depois do tft.init(), entao recupera o
        // pino de qualquer coisa que o LovyanGFX tenha deixado ligada nele
        ledcAttach(PIN_BACKLIGHT, BACKLIGHT_PWM_FREQ, BACKLIGHT_PWM_BITS);
        ledcWrite(PIN_BACKLIGHT, BRIGHTNESS_SCALE);
    }

    // Define a faixa de brilho em porcentagem, vinda da pagina de configuracao. Como os
    // valores passam pela gama mais adiante, a porcentagem e perceptual: 50% aparenta
    // metade do brilho, e nao um duty de 50%. Valores zerados ou fora de faixa caem nos
    // padroes, o que cobre o primeiro boot antes de a config existir.
    inline void SetBrightnessRange(int minPercent, int maxPercent)
    {
        if (maxPercent <= 0) maxPercent = BRIGHTNESS_MAX_PERCENT_DEFAULT;
        if (minPercent <= 0) minPercent = BRIGHTNESS_MIN_PERCENT_DEFAULT;

        maxPercent = constrain(maxPercent, 5, 100);
        minPercent = constrain(minPercent, 1, maxPercent);

        brightnessMax = (uint8_t)(BRIGHTNESS_SCALE * maxPercent / 100);
        brightnessMin = (uint8_t)(BRIGHTNESS_SCALE * minPercent / 100);
        smoothedBrightness = brightnessMax;
    }

    // enfileira tres piscadas azuis; cada piscada e um passo aceso seguido de um apagado
    inline void BlinkBlue()
    {
        blinkStepsRemaining = BLINK_COUNT * 2;
        lastBlinkStep = 0; // faz o primeiro passo disparar na proxima atualizacao
    }

    inline void UpdateLed()
    {
        if (blinkStepsRemaining <= 0) return;

        const unsigned long now = millis();
        if (lastBlinkStep != 0 && now - lastBlinkStep < BLINK_STEP_MS) return;

        lastBlinkStep = now;
        digitalWrite(PIN_LED_BLUE, (blinkStepsRemaining % 2 == 0) ? LED_ON : LED_OFF);
        blinkStepsRemaining--;
    }

    inline void UpdateBacklight()
    {
        const unsigned long now = millis();
        if (now - lastLdrSample < LDR_SAMPLE_INTERVAL) return;
        lastLdrSample = now;

        int total = 0;
        for (int i = 0; i < LDR_SAMPLE_COUNT; i++)
            total += analogRead(PIN_LDR);
        const int reading = total / LDR_SAMPLE_COUNT;

        const int clamped = constrain(reading, LDR_READING_BRIGHT, LDR_READING_DARK);

        // 0.0 = ambiente bem iluminado, 1.0 = escuro. Mapear isso direto para o brilho
        // desperdicaria a escala: um comodo aceso ja le 0 e a luz de interior comum mal
        // chega as dezenas, entao no linear toda leitura real fica amontoada perto do
        // brilho maximo. A curva de potencia estica justamente essa ponta comprimida.
        const float t = (float)clamped / (float)LDR_READING_DARK;
        const float darkness = powf(t, LDR_RESPONSE_CURVE);
        const float target = brightnessMax - darkness * (brightnessMax - brightnessMin);

        // converge para o alvo, para que uma sombra passageira nao faca o brilho saltar
        smoothedBrightness += (target - smoothedBrightness) * LDR_SMOOTHING;

        // aplica a gama: smoothedBrightness e brilho percebido, o duty e o valor
        // eletrico que produz essa percepcao
        const float perceived = smoothedBrightness / (float)BRIGHTNESS_SCALE;
        uint32_t duty = (uint32_t)(BRIGHTNESS_SCALE * powf(perceived, BACKLIGHT_GAMMA));
        if (duty < DUTY_MIN) duty = DUTY_MIN;
        ledcWrite(PIN_BACKLIGHT, duty);
    }
}
