#include "AircraftManager.h"
#include "Theme.h"

constexpr int SCREEN_SIZE = 240;
constexpr int SCREEN_SIZE_DIV_2 = (SCREEN_SIZE / 2);

#include <ArduinoJson.h>
#include <algorithm>

constexpr double RADIUS_MIN = 0.1;
constexpr double RADIUS_MAX = 2.4;

namespace
{
    // Os bitmaps em PlaneIcons.h sao, na pratica, uma mascara: cada pixel e o valor
    // transparente ou verde puro. Recolorir e so trocar todo pixel nao transparente
    // pela cor pedida.
    //
    // No modo COLORIDO a cor muda de aeronave para aeronave, entao nao da mais para
    // guardar um icone pronto por direcao. O cache virou de uma entrada so, valida
    // enquanto direcao e cor se repetirem: aeronaves na mesma faixa de altitude e no
    // mesmo rumo reaproveitam, e o pior caso e recolorir 225 pixels por aeronave -
    // desprezivel para o ESP32.
    constexpr int ICON_PIXELS = PLANE_ICON_SIZE * PLANE_ICON_SIZE;
    uint16_t iconBuffer[ICON_PIXELS];
    int cachedIconIndex = -1;
    uint16_t cachedIconTint = 0;

    const uint16_t* TintedIcon(int index, uint16_t tint)
    {
        if (index == cachedIconIndex && tint == cachedIconTint)
            return iconBuffer;

        cachedIconIndex = index;
        cachedIconTint = tint;

        const uint16_t* sources[4] = { planeUp, planeRight, planeDown, planeLeft };
        for (int p = 0; p < ICON_PIXELS; p++) {
            const uint16_t src = pgm_read_word(&sources[index][p]);
            iconBuffer[p] = (src == PLANE_ICON_TRANSPARENT) ? PLANE_ICON_TRANSPARENT : tint;
        }

        return iconBuffer;
    }
}

void AircraftManager::Initialise()
{
    // get centre point + radius
    lat = configServer.GetStoredString("latitude").toDouble();
    lon = configServer.GetStoredString("longitude").toDouble();
    rad = configServer.GetStoredString("radius").toDouble();

    // configuration
    const String renderText = configServer.GetStoredString("infotext");
    const String renderTris = configServer.GetStoredString("triangle");
    if (!renderText.isEmpty()) displayInfoText = renderText == "true" ? true : false;
    if (!renderTris.isEmpty()) displayTriangles = renderTris == "true" ? true : false;

    // calculate how often we can call OpenSky API before being rate limited
    constexpr int MS_PER_DAY = 24 * 60 * 60 * 1000;
    constexpr int ANONYMOUS_TOKENS_PER_DAY = 400;
    constexpr int AUTHED_TOKENS_PER_DAY = 4000;
    constexpr int TOKEN_BUFFER = 3;
    int dailyRequestBudget = ANONYMOUS_TOKENS_PER_DAY - TOKEN_BUFFER; // non-authed tokens minus buffer

    const String token = authHandler.GetValidToken(configServer.GetStoredString("opensky-id"), configServer.GetStoredString("opensky-secret"));
    if (!token.isEmpty())
        dailyRequestBudget = AUTHED_TOKENS_PER_DAY - TOKEN_BUFFER; // authed tokens minus buffer

    fetchInterval = MS_PER_DAY / dailyRequestBudget;
}

void AircraftManager::Update()
{
    unsigned long now = millis();

    // fetch cycle
    if (now - lastFetch >= fetchInterval) {
        lastFetch = now;

        // auth
        const String token = authHandler.GetValidToken(
            configServer.GetStoredString("opensky-id"),
            configServer.GetStoredString("opensky-secret")
        );

        std::vector<std::pair<String, String>> headers = {};
        if (!token.isEmpty()) headers.push_back({ "Authorization", "Bearer " + token });

        // request
        HttpResult result = http.Get(
            "https://opensky-network.org/api/states/all",
            {
              {"lamin", String(lat - rad)},
              {"lamax", String(lat + rad)},
              {"lomin", String(lon - rad)},
              {"lomax", String(lon + rad)},
              // sem o extended a OpenSky nem devolve o indice 17, e a categoria da
              // aeronave chega sempre como 0 - e dela que sai o helicoptero
              {"extended", "1"}
            },
            headers
        );

        // If request failed, skip this update
        if (!result.success) {
            Serial.print("[WARN] OpenSky API request failed: ");
            Serial.println(result.errorMessage);
            return;
        }

        // track
        JsonDocument doc;
        deserializeJson(doc, result.response);
        auto aircraft = JsonParser::ParseArray<Aircraft>(doc["states"]);
        now = millis(); // override with post-parse timestamp

        // TEMPORARIO: confere se a categoria realmente chega da API. Sem isso, um teste
        // em que nenhum helicoptero aparece nao distingue "nao voou nenhum" de "a
        // categoria vem sempre 0". Remover quando a duvida estiver resolvida.
        Serial.printf("[cat] %d aeronaves nesta busca\n", (int)aircraft.size());
        for (auto& ac : aircraft) {
            Serial.printf("[cat] %-8s categoria=%d%s\n",
                ac.callsign.c_str(),
                ac.category,
                ac.category == CATEGORY_ROTORCRAFT ? "  <-- HELICOPTERO" : "");
        }

        for (auto& ac : aircraft) {
            auto it = trackedAircraft.find(ac.icao24);
            if (it == trackedAircraft.end()) {
                trackedAircraft.emplace(ac.icao24, TrackedAircraft{ ac, now });
                if (!ac.onGround) newAircraftDetected = true;
            }
            else
                it->second.Update(ac, now);
        }

        // remove any planes that disappeared from the feed
        for (auto it = trackedAircraft.begin(); it != trackedAircraft.end(); ) {
            bool aircraftPresent = std::any_of(aircraft.begin(), aircraft.end(), [&](const Aircraft& ac) { return ac.icao24 == it->first; });
            if (!aircraftPresent)
                it = trackedAircraft.erase(it);
            else
                ++it;
        }
    }
}

bool AircraftManager::ConsumeNewAircraftFlag()
{
    const bool detected = newAircraftDetected;
    newAircraftDetected = false;
    return detected;
}

std::vector<AircraftInfo> AircraftManager::SnapshotAircraft() const
{
    std::vector<AircraftInfo> list;
    list.reserve(trackedAircraft.size());

    for (const auto& [icao, tracked] : trackedAircraft) {
        if (tracked.state.onGround) continue;

        auto [predLat, predLon] = tracked.GetDisplayPosition();
        auto [x, y] = ProjectCoordinateToScreen(predLat, predLon);

        AircraftInfo info;
        info.callsign = tracked.state.callsign;
        info.callsign.trim(); // a OpenSky preenche o callsign com espacos ate 8 caracteres
        if (info.callsign.isEmpty()) info.callsign = icao;

        info.squawk = tracked.state.squawk;
        info.originCountry = tracked.state.originCountry;
        info.altitudeM = tracked.state.baroAltitude;
        info.speedKmh = tracked.state.velocity * 3.6f; // a OpenSky entrega m/s
        info.verticalRateMs = tracked.state.verticalRate;
        info.headingDeg = tracked.state.trueTrack;
        info.category = tracked.state.category;
        info.screenX = x;
        info.screenY = y;

        // Aproximacao equirretangular: para as distancias deste radar (dezenas a poucas
        // centenas de km) o erro e desprezivel, e sai bem mais barato que haversine.
        const float dLatKm = (predLat - lat) * KM_PER_DEGREE;
        const float dLonKm = (predLon - lon) * KM_PER_DEGREE * cosf(radians(lat));
        info.distanceKm = sqrtf(dLatKm * dLatKm + dLonKm * dLonKm);

        list.push_back(info);
    }

    return list;
}

int AircraftManager::FindNearest(const std::vector<AircraftInfo>& list, int x, int y)
{
    int best = -1;
    long bestDistanceSq = 0;

    for (size_t i = 0; i < list.size(); i++) {
        const long dx = list[i].screenX - x;
        const long dy = list[i].screenY - y;
        const long distanceSq = dx * dx + dy * dy;

        if (best < 0 || distanceSq < bestDistanceSq) {
            best = static_cast<int>(i);
            bestDistanceSq = distanceSq;
        }
    }

    return best;
}

void AircraftManager::AdjustRadius(double delta)
{
    rad = std::clamp(rad + delta, RADIUS_MIN, RADIUS_MAX);
    configServer.SetStoredString("radius", String(rad, 1));
}

void AircraftManager::Draw(LGFX_Sprite& backbuffer)
{
    DrawRadarCircles(backbuffer);
    DrawBearingMarks(backbuffer);

    for (auto& [icao, tracked] : trackedAircraft) {
        if (tracked.state.onGround) continue;

        tracked.Tick();
        auto [predLat, predLon] = tracked.GetDisplayPosition();
        auto [x, y] = ProjectCoordinateToScreen(predLat, predLon);

        if (displayInfoText)
            DrawAircraftInfo(backbuffer, x, y, tracked);

        if (!displayTriangles)
            backbuffer.fillCircle(x, y, 3, Theme::AircraftShade(tracked.state.baroAltitude));
        else if (tracked.state.category == CATEGORY_ROTORCRAFT)
            DrawHelicopterIcon(backbuffer, x, y, tracked);
        else
            DrawAircraftIcon(backbuffer, x, y, tracked);
    }
}

void AircraftManager::DrawRadarCircles(LGFX_Sprite& backbuffer) const
{
    constexpr int CENTRE = SCREEN_SIZE_DIV_2 - 1;
    constexpr int OUTER = SCREEN_SIZE_DIV_2 - 1;
    constexpr int RING_THICKNESS = 1; // px, increase for thicker range rings

    // Os tres aneis sao marcadores de alcance, com a mesma funcao, entao usam o mesmo
    // brilho - o degrade que existia aqui antes vinha de quando o anel externo era bem
    // mais claro, e so fazia o anel interno desaparecer depois que tudo foi rebaixado.
    const uint32_t ringColor = Theme::Grid();

    auto drawRing = [&](int radius) {
        const int inner = std::max(0, radius - RING_THICKNESS);
        backbuffer.fillArc(CENTRE, CENTRE, inner, radius, 0, 360, ringColor);
    };

    drawRing(OUTER);
    drawRing((OUTER / 3) * 2);
    drawRing(OUTER / 3);
}

void AircraftManager::DrawBearingMarks(LGFX_Sprite& backbuffer) const
{
    constexpr int CENTRE = SCREEN_SIZE_DIV_2 - 1;
    constexpr int OUTER = SCREEN_SIZE_DIV_2 - 1;

    // As marcas crescem para dentro porque o anel externo ja encosta na borda do
    // sprite - nao sobra area do lado de fora para desenhar nada.
    constexpr int TICK_SHORT = 5;  // de 10 em 10 graus
    constexpr int TICK_LONG = 10;  // de 30 em 30 graus

    // Os rotulos ocupam o lugar das marcas de 0/90/180/270, encostados na borda. O raio
    // e limitado pelo rotulo mais largo ("270", 18px): centralizado mais para fora, ele
    // sairia pela esquerda do sprite.
    constexpr int LABEL_RADIUS = OUTER - 11;

    // marcas na mesma intensidade dos aneis, por serem a mesma grade de fundo; os
    // rotulos sobem um pouco para ficarem legiveis em corpo pequeno
    const uint32_t tickColor = Theme::Grid();

    // Os graus correm no sentido horario a partir do topo (norte). Dai o seno ir no X
    // e o cosseno entrar subtraindo no Y, ja que a tela cresce para baixo.
    auto pointAt = [&](float degrees, int radius) {
        const float a = radians(degrees);
        return std::pair<int, int>{
            CENTRE + static_cast<int>(sinf(a) * radius),
            CENTRE - static_cast<int>(cosf(a) * radius)
        };
    };

    for (int deg = 0; deg < 360; deg += 10) {
        if (deg % 90 == 0) continue; // aqui entra o rotulo, no lugar da marca

        const int length = (deg % 30 == 0) ? TICK_LONG : TICK_SHORT;
        auto [x0, y0] = pointAt(deg, OUTER);
        auto [x1, y1] = pointAt(deg, OUTER - length);
        backbuffer.drawLine(x0, y0, x1, y1, tickColor);
    }

    backbuffer.setTextSize(1);
    backbuffer.setTextColor(Theme::Label());
    backbuffer.setTextDatum(lgfx::middle_center);
    for (int deg = 0; deg < 360; deg += 90) {
        auto [x, y] = pointAt(deg, LABEL_RADIUS);
        backbuffer.drawString(String(deg), x, y);
    }
    backbuffer.setTextDatum(lgfx::top_left);
}

std::pair<int, int> AircraftManager::ProjectCoordinateToScreen(float predLat, float predLon) const
{
    const float dLon = predLon - lon;
    const float dLat = predLat - lat;

    const float normLon = (dLon + rad) / (2.0f * rad);
    const float normLat = (dLat + rad) / (2.0f * rad);

    const int x = static_cast<int>(normLon * SCREEN_SIZE);
    const int y = static_cast<int>(SCREEN_SIZE - (normLat * SCREEN_SIZE));

    return { x, y };
}

void AircraftManager::DrawAircraftInfo(LGFX_Sprite& backbuffer, int x, int y, const TrackedAircraft& tracked) const
{
    const int lineHeight = tft.fontHeight() + 1;

    // Mesma cor do icone da aeronave: dado e simbolo formam uma unica camada em
    // primeiro plano, bem destacada da grade de alcance ao fundo. No modo COLORIDO
    // isso faz o texto acompanhar a faixa de altitude, como na etiqueta de um radar.
    backbuffer.setTextSize(1);
    backbuffer.setTextColor(Theme::AircraftShade(tracked.state.baroAltitude));
    backbuffer.drawString(tracked.state.callsign, x + 5, y + 5);
    // a OpenSky entrega a velocidade em m/s; x3,6 converte para km/h
    backbuffer.drawString(String((int)(tracked.state.velocity * 3.6f)) + "km/h", x + 5, y + 5 + lineHeight);
    backbuffer.drawString(String(tracked.state.baroAltitude) + "m", x + 5, y + 5 + lineHeight * 2);
}

void AircraftManager::DrawHelicopterIcon(LGFX_Sprite& backbuffer, int x, int y, const TrackedAircraft& tracked) const
{
    // Desenhado com primitivas, e nao com bitmap como o aviao: num icone deste tamanho
    // o helicoptero se distingue pelo disco do rotor, que nao precisa de uma arte por
    // direcao - e de quebra ja acompanha o tema sem passar por recoloracao.
    constexpr int ROTOR = 6;
    constexpr int TAIL = 9;

    const uint32_t color = Theme::AircraftShade(tracked.state.baroAltitude);

    // pas em X
    backbuffer.drawLine(x - ROTOR, y - ROTOR, x + ROTOR, y + ROTOR, color);
    backbuffer.drawLine(x - ROTOR, y + ROTOR, x + ROTOR, y - ROTOR, color);

    // cauda apontando para tras, para nao perder a leitura de rumo que o aviao tem
    const float heading = radians(tracked.state.trueTrack);
    backbuffer.drawLine(x, y,
        x - static_cast<int>(sinf(heading) * TAIL),
        y + static_cast<int>(cosf(heading) * TAIL),
        color);

    backbuffer.fillCircle(x, y, 3, color);
}

void AircraftManager::DrawAircraftIcon(LGFX_Sprite& backbuffer, int x, int y, const TrackedAircraft& tracked) const
{
    // normalise heading into [0, 360)
    float heading = fmodf(tracked.state.trueTrack, 360.0f);
    if (heading < 0) heading += 360.0f;

    // bucket into one of 4 cardinal directions (90 degree quadrants, centred on N/E/S/W)
    int iconIndex;
    if (heading >= 315.0f || heading < 45.0f)
        iconIndex = 0; // planeUp
    else if (heading < 135.0f)
        iconIndex = 1; // planeRight
    else if (heading < 225.0f)
        iconIndex = 2; // planeDown
    else
        iconIndex = 3; // planeLeft

    const uint16_t* icon = TintedIcon(iconIndex, Theme::AircraftShade565(tracked.state.baroAltitude));

    constexpr int HALF = PLANE_ICON_SIZE / 2;

    backbuffer.setSwapBytes(true);
    backbuffer.pushImage(x - HALF, y - HALF, PLANE_ICON_SIZE, PLANE_ICON_SIZE, icon, PLANE_ICON_TRANSPARENT);
    backbuffer.setSwapBytes(false);
}