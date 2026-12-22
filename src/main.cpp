#include <Arduino.h>
#include <ArduinoJson.h>
#include <WiFiManager.h>

#include "LGFX.h"
#include "WiFiManagerHelpers.h"
#include "ConfigurationWebServer.h"
#include "HttpRequestManager.h"
#include "OpenSkyAuthTokenHandler.h"
#include "AircraftManager.h"
#include "BoardPeripherals.h"
#include "ConfigWindow.h"
#include "InfoWindow.h"
#include "DrawHelpers.h"
#include "Theme.h"
#include "Lang.h"
#include "TouchButton.h"
#include "models/Aircraft.h"
#include "models/TrackedAircraft.h"

constexpr int SCREEN_SIZE = 240;
constexpr int SCREEN_SIZE_DIV_2 = (SCREEN_SIZE / 2);
constexpr double RADIUS_STEP_KM = 10.0;
constexpr int GEAR_TOUCH_W = 44;
constexpr int GEAR_TOUCH_H = 34;

TouchButton decreaseButton;
TouchButton increaseButton;
TouchButton gearButton;
int footerCentreY = 0;
bool wasTouched = false;

LGFX tft;
LGFX_Sprite backbuffer(&tft);

WiFiManager wm;
ConfigurationWebServer configServer;
HttpRequestManager http;
OpenSkyAuthTokenHandler authHandler(http);

AircraftManager aircraftManager(configServer, authHandler, http, tft);
ConfigWindow configWindow(tft, configServer);
InfoWindow infoWindow(tft);

// deslocamento do sprite do radar na tela; usado tanto para empurrar o sprite quanto
// para converter o toque em coordenadas de dentro dele
constexpr int RADAR_X_OFFSET = 0;
constexpr int RADAR_Y_OFFSET = 34;

// Elementos fixos do rodape: as setas de +/- do raio nunca mudam, entao sao desenhadas
// uma unica vez no setup(). O valor do raio entre elas se redesenha sozinho quando muda.
void DrawFooterButtons()
{
  // as areas de toque vao ate as bordas da tela: o touch resistivo perde precisao
  // perto das bordas, entao elas sao propositalmente maiores que as setas desenhadas
  constexpr int BUTTON_W = 70;
  constexpr int BUTTON_H = 44;
  const int buttonTop = tft.height() - BUTTON_H;
  footerCentreY = buttonTop + BUTTON_H / 2;

  decreaseButton = { 0, buttonTop, BUTTON_W, BUTTON_H };
  increaseButton = { tft.width() - BUTTON_W, buttonTop, BUTTON_W, BUTTON_H };

  auto drawArrow = [&](const TouchButton& btn, bool pointUp) {
    const int cx = btn.x + btn.w / 2;
    const int cy = btn.y + btn.h / 2;
    constexpr int ARROW_W = 16;
    constexpr int ARROW_H = 12;
    const uint32_t color = Theme::Accent();
    if (pointUp)
      tft.fillTriangle(cx - ARROW_W / 2, cy + ARROW_H / 2, cx + ARROW_W / 2, cy + ARROW_H / 2, cx, cy - ARROW_H / 2, color);
    else
      tft.fillTriangle(cx - ARROW_W / 2, cy - ARROW_H / 2, cx + ARROW_W / 2, cy - ARROW_H / 2, cx, cy + ARROW_H / 2, color);
  };

  drawArrow(decreaseButton, false); // seta para baixo = diminui o raio
  drawArrow(increaseButton, true);  // seta para cima = aumenta o raio
}

// Engrenagem no canto superior direito, ao lado do titulo. Os dentes sao circulos
// pequenos dispostos em volta do corpo: com um icone deste tamanho fica mais limpo do
// que tentar desenhar dentes retangulares girados.
void DrawGearIcon()
{
  gearButton = { tft.width() - GEAR_TOUCH_W, 0, GEAR_TOUCH_W, GEAR_TOUCH_H };

  const int cx = gearButton.x + gearButton.w / 2;
  const int cy = gearButton.y + gearButton.h / 2;
  constexpr int BODY_R = 8;
  constexpr int TOOTH_R = 2;
  const uint32_t color = Theme::Accent();

  for (int i = 0; i < 8; i++) {
    const float angle = i * (PI / 4.0f);
    tft.fillCircle(cx + std::cos(angle) * (BODY_R + 1), cy + std::sin(angle) * (BODY_R + 1), TOOTH_R, color);
  }
  tft.fillCircle(cx, cy, BODY_R, color);
  tft.fillCircle(cx, cy, BODY_R / 2, Theme::Background());
}

void DrawRadiusValue(double radiusKm)
{
  constexpr int VALUE_W = 100;
  constexpr int VALUE_H = 24;
  const int x = tft.width() / 2 - VALUE_W / 2;
  const int y = footerCentreY - VALUE_H / 2;

  tft.fillRect(x, y, VALUE_W, VALUE_H, Theme::Background());
  tft.setTextColor(Theme::Foreground());
  tft.setTextSize(2);
  tft.setTextDatum(lgfx::middle_center);
  tft.drawString(String((int)std::round(radiusKm)) + "km", tft.width() / 2, footerCentreY);
  tft.setTextDatum(lgfx::top_left);
}

// Elementos fixos da tela do radar. Desenhados no setup() e novamente ao fechar a
// janela de configuracao - a area do radar em si nao precisa de restauracao, porque o
// sprite se repinta por cima dela no quadro seguinte.
void DrawRadarChrome()
{
  tft.fillScreen(Theme::Background());
  tft.setTextColor(Theme::Foreground());
  tft.setTextSize(2);
  // centralizado no espaco a esquerda da engrenagem, e nao na tela toda, senao o
  // titulo encostaria no icone
  tft.drawCentreString("Flight Tracker", (tft.width() - GEAR_TOUCH_W) / 2, 8);

  DrawGearIcon();
  DrawFooterButtons();
  DrawRadiusValue(aircraftManager.GetRadiusKm());
}

// Trata a borda de pressao de um toque, roteando conforme a janela esteja aberta ou nao.
void HandlePress(int px, int py)
{
  if (configWindow.IsOpen()) {
    if (configWindow.HandleTouch(px, py))
      DrawRadarChrome(); // a janela fechou: devolve a tela ao radar
    return;
  }

  if (infoWindow.IsOpen()) {
    if (infoWindow.HandleTouch(px, py))
      DrawRadarChrome();
    return;
  }

  if (gearButton.Contains(px, py)) {
    configWindow.Open();
    return;
  }

  if (decreaseButton.Contains(px, py)) {
    aircraftManager.AdjustRadiusByKm(-RADIUS_STEP_KM);
    DrawRadiusValue(aircraftManager.GetRadiusKm());
    return;
  }
  if (increaseButton.Contains(px, py)) {
    aircraftManager.AdjustRadiusByKm(RADIUS_STEP_KM);
    DrawRadiusValue(aircraftManager.GetRadiusKm());
    return;
  }

  // Toque na area do radar: abre os detalhes da aeronave mais proxima. Nao exige
  // acertar o icone, que tem 15px e ainda se move - basta cair por perto.
  if (py >= RADAR_Y_OFFSET && py < RADAR_Y_OFFSET + SCREEN_SIZE) {
    const auto list = aircraftManager.SnapshotAircraft();
    const int nearest = AircraftManager::FindNearest(
      list, px - RADAR_X_OFFSET, py - RADAR_Y_OFFSET);

    if (nearest >= 0)
      infoWindow.Open(list, nearest);
  }
}

void setup()
{
  Serial.begin(115200);
  // delay(1000); // avoids immediate serial output being cut off - uncomment if needed

  // inicializa o LGFX + a tela
  tft.init();
  tft.setRotation(2); // retrato, girado 180

  // tema antes de qualquer desenho, para que ate a tela de conexao ja saia na cor certa
  Theme::Set(configServer.GetStoredString("theme").toInt());
  Lang::Set(configServer.GetStoredString("lang").toInt());

  BoardPeripherals::Initialise();
  BoardPeripherals::SetBrightnessRange(
    configServer.GetStoredString("bright-min").toInt(),
    configServer.GetStoredString("bright-max").toInt()
  );

  backbuffer.setColorDepth(8);
  backbuffer.createSprite(SCREEN_SIZE, SCREEN_SIZE);

  // establish WiFi connection
  tft.fillScreen(Theme::Background());
  tft.setTextColor(Theme::Foreground());
  tft.drawCentreString(Lang::T(Lang::CONNECTING_WIFI), tft.width() / 2, tft.height() / 2);

  WiFiManagerHelpers::ConfigureWiFiManager(wm, tft);
  wm.autoConnect(WiFiManagerHelpers::WiFiManagerName);

  // begin background server for configuration
  configServer.Initialise();

  // initialise aircraft manager
  aircraftManager.Initialise();

  DrawRadarChrome();
}

void loop()
{
  aircraftManager.Update();

  // tres piscadas azuis sempre que uma aeronave nova aparece dentro do raio
  if (aircraftManager.ConsumeNewAircraftFlag())
    BoardPeripherals::BlinkBlue();

  BoardPeripherals::UpdateLed();
  BoardPeripherals::UpdateBacklight();

  // o toque age so na borda de pressao, para que manter o dedo apoiado nao dispare a
  // mesma acao repetidamente a cada iteracao do loop
  int32_t touchX, touchY;
  bool isTouched = tft.getTouch(&touchX, &touchY);
  if (isTouched && !wasTouched)
    HandlePress(touchX, touchY);
  wasTouched = isTouched;

  // com qualquer janela aberta o radar para de repintar, senao o sprite apagaria a
  // janela a cada quadro
  if (configWindow.IsOpen() || infoWindow.IsOpen())
    return;

  // draw cycle
  backbuffer.fillScreen(Theme::Background());

  String renderScanlines = configServer.GetStoredString("scanline");
  if (renderScanlines.isEmpty() || renderScanlines == "true") {
        DrawScanLines(backbuffer,
      SCREEN_SIZE_DIV_2 - 1,
      SCREEN_SIZE_DIV_2 - 1,
      SCREEN_SIZE_DIV_2 - 1 + (std::cos(millis() / 3000.0f) * SCREEN_SIZE_DIV_2),
      SCREEN_SIZE_DIV_2 - 1 + (std::sin(millis() / 3000.0f) * SCREEN_SIZE_DIV_2),
      20, 128, 5, 1, SCREEN_SIZE_DIV_2 - 1 // last arg clamps the trail to the outer ring's radius
    );
  }

  aircraftManager.Draw(backbuffer);

  // o quadrado do radar fica centralizado na horizontal, abaixo do titulo (titulo e
  // rodape sao desenhados uma vez no setup() e vivem fora deste sprite, entao nao
  // sao sobrescritos)
  backbuffer.pushSprite(RADAR_X_OFFSET, RADAR_Y_OFFSET);
}

