#pragma once

#include <map>
#include <vector>

#include "models/TrackedAircraft.h"
#include "ConfigurationWebServer.h"
#include "OpenSkyAuthTokenHandler.h"
#include "LGFX.h"
#include "PlaneIcons.h"

// Dados de uma aeronave prontos para exibicao, ja convertidos para as unidades que vao
// para a tela. Existe para a janela de detalhes nao precisar conhecer o modelo cru da
// OpenSky nem repetir as conversoes.
struct AircraftInfo
{
    String callsign;
    String squawk;
    String originCountry;
    float altitudeM = 0.0f;
    float speedKmh = 0.0f;
    float verticalRateMs = 0.0f;
    float headingDeg = 0.0f;
    float distanceKm = 0.0f;
    int category = 0;

    // posicao dentro do sprite do radar, usada para achar a aeronave mais proxima do toque
    int screenX = 0;
    int screenY = 0;
};

class AircraftManager
{
private:
    double lat = 0.0;
    double lon = 0.0;
    double rad = 0.2;
    std::map<String, TrackedAircraft> trackedAircraft;

    bool displayInfoText = true;
    bool displayTriangles = true;
    bool newAircraftDetected = false;

    unsigned long fetchInterval = 0;
    unsigned long lastFetch = 999999;

    ConfigurationWebServer& configServer;
    OpenSkyAuthTokenHandler& authHandler;
    HttpRequestManager& http;
    LGFX& tft;

    void DrawRadarCircles(LGFX_Sprite& backbuffer) const;
    void DrawBearingMarks(LGFX_Sprite& backbuffer) const;
    std::pair<int, int> ProjectCoordinateToScreen(float predLat, float predLon) const;
    void DrawAircraftInfo(LGFX_Sprite& backbuffer, int x, int y, const TrackedAircraft& tracked) const;
    void DrawAircraftIcon(LGFX_Sprite& backbuffer, int x, int y, const TrackedAircraft& tracked) const;
    void DrawHelicopterIcon(LGFX_Sprite& backbuffer, int x, int y, const TrackedAircraft& tracked) const;

    // Categoria 8 da tabela da OpenSky. Depende do transponder informar: boa parte das
    // aeronaves transmite 0 ("sem informacao"), e essas caem no icone de aviao.
    static constexpr int CATEGORY_ROTORCRAFT = 8;

public:
    AircraftManager(ConfigurationWebServer& config, OpenSkyAuthTokenHandler& auth, HttpRequestManager& httpManager, LGFX& tftGfx)
        : configServer(config), authHandler(auth), http(httpManager), tft(tftGfx)
    {
    }
    ~AircraftManager() = default;

    void Initialise();
    void Update();
    void Draw(LGFX_Sprite& backbuffer);

    // graus de latitude <-> km; mesmo fator usado na navegacao estimada em TrackedAircraft
    static constexpr double KM_PER_DEGREE = 111.32;

    [[nodiscard]] double GetRadius() const { return rad; }
    void AdjustRadius(double delta);

    [[nodiscard]] double GetRadiusKm() const { return rad * KM_PER_DEGREE; }
    void AdjustRadiusByKm(double deltaKm) { AdjustRadius(deltaKm / KM_PER_DEGREE); }

    // verdadeiro uma vez por busca que trouxe uma aeronave em voo ainda nao rastreada
    bool ConsumeNewAircraftFlag();

    // Copia das aeronaves em voo, ja em unidades de exibicao. A janela de detalhes
    // trabalha sobre esta copia em vez do mapa vivo: assim uma busca que chegue com a
    // janela aberta nao remove aeronaves sob os pes de quem esta navegando por elas.
    [[nodiscard]] std::vector<AircraftInfo> SnapshotAircraft() const;

    // indice da aeronave mais proxima do ponto (coordenadas do sprite), ou -1 se a
    // lista estiver vazia. Nao exige acertar o icone - basta o toque cair por perto.
    [[nodiscard]] static int FindNearest(const std::vector<AircraftInfo>& list, int x, int y);
};