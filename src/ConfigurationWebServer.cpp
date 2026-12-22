#include "ConfigurationWebServer.h"
#include <ESPmDNS.h>
#include <Update.h>

// HTML stored in flash
// %PLACEHOLDER% tokens are substituted at serve time by the template processor
static const char CONFIG_HTML[] PROGMEM = R"(
<html>
    <head>
        <meta name="viewport" content="width=device-width, initial-scale=1">
        <title>Configure Micro Radar</title>
        <script src="https://cdn.jsdelivr.net/npm/@tailwindcss/browser@4.3.0"></script>
    </head>
    <body class="font-mono bg-gray-900 text-green-500 min-h-screen p-4 sm:p-0 text-md sm:text-sm">
        <fieldset class="border border-green-500 p-5 w-full max-w-2xl mx-auto sm:m-10">
            <legend class="px-2">Configure Micro Radar</legend>

            <form id="cfg" action="/save" method="POST" class="flex flex-col gap-4 sm:gap-2">

                <div class="flex flex-col sm:flex-row gap-4 sm:gap-5">
                    <label class="flex flex-col sm:flex-row gap-2 flex-1">
                        <span>Latitude:</span>
                        <input
                            name="latitude"
                            type="number"
                            min="-90"
                            step="0.000001"
                            max="90"
                            value='%LATITUDE%'
                            class="border border-green-500 bg-gray-900 w-full px-3 py-2 text-lg sm:text-base sm:px-1 sm:py-0">
                    </label>

                    <label class="flex flex-col sm:flex-row gap-2 flex-1">
                        <span>Longitude:</span>
                        <input
                            name="longitude"
                            type="number"
                            min="-180"
                            step="0.000001"
                            max="180"
                            value='%LONGITUDE%'
                            class="border border-green-500 bg-gray-900 w-full px-3 py-2 text-lg sm:text-base sm:px-1 sm:py-0">
                    </label>
                </div>

                <label class="flex flex-col sm:flex-row items-start sm:items-center gap-2">
                    <span>Radius (in &deg;):</span>
                    <input
                        name="radius"
                        type="number"
                        min="0.000001"
                        step="0.000001"
                        max="2.499999"
                        value='%RADIUS%'
                        class="flex-1 border border-green-500 bg-gray-900 w-full px-3 py-2 text-lg sm:text-base sm:px-1 sm:py-0">
                </label>

                <div class="flex flex-col sm:flex-row gap-4 sm:gap-5">
                    <label class="flex flex-col sm:flex-row gap-2 flex-1">
                        <!-- o sinal de porcentagem vai como entidade &#37; de proposito:
                             o caractere literal abriria um placeholder no processador
                             de templates e engoliria o HTML ate o proximo delimitador -->
                        <span>Brilho m&aacute;x (&#37;):</span>
                        <input
                            name="bright-max"
                            type="number"
                            min="5"
                            step="1"
                            max="100"
                            value='%BRIGHT_MAX%'
                            class="border border-green-500 bg-gray-900 w-full px-3 py-2 text-lg sm:text-base sm:px-1 sm:py-0">
                    </label>

                    <label class="flex flex-col sm:flex-row gap-2 flex-1">
                        <span>Brilho m&iacute;n (&#37;):</span>
                        <input
                            name="bright-min"
                            type="number"
                            min="1"
                            step="1"
                            max="100"
                            value='%BRIGHT_MIN%'
                            class="border border-green-500 bg-gray-900 w-full px-3 py-2 text-lg sm:text-base sm:px-1 sm:py-0">
                    </label>
                </div>

                <div class="flex flex-col sm:flex-row gap-4 sm:gap-5">
                    <label class="flex flex-col sm:flex-row gap-2 flex-1">
                        <span>Idioma / Language:</span>
                        <select
                            name="lang"
                            class="border border-green-500 bg-gray-900 w-full px-3 py-2 text-lg sm:text-base sm:px-1 sm:py-0">
                            <option value="0" %LANG_PT%>Portugues (BR)</option>
                            <option value="1" %LANG_EN%>English (US)</option>
                        </select>
                    </label>

                    <label class="flex flex-col sm:flex-row gap-2 flex-1">
                        <span>Tema / Theme:</span>
                        <select
                            name="theme"
                            class="border border-green-500 bg-gray-900 w-full px-3 py-2 text-lg sm:text-base sm:px-1 sm:py-0">
                            <option value="0" %THEME_0%>Verde</option>
                            <option value="1" %THEME_1%>Ambar</option>
                            <option value="2" %THEME_2%>Ciano</option>
                            <option value="3" %THEME_3%>Branco</option>
                            <option value="4" %THEME_4%>Colorido (altitude)</option>
                        </select>
                    </label>
                </div>

                <label class="flex flex-col sm:flex-row items-start sm:items-center gap-2">
                    <span>OpenSkyAPI Client ID:</span>
                    <input
                        name="opensky-id"
                        value='%OPENSKY_ID%'
                        class="flex-1 border border-green-500 bg-gray-900 w-full px-3 py-2 text-lg sm:text-base sm:px-1 sm:py-0">
                </label>

                <label class="flex flex-col sm:flex-row items-start sm:items-center gap-2">
                    <span>OpenSkyAPI Client Secret:</span>
                    <input
                        name="opensky-secret"
                        value='%OPENSKY_SECRET%'
                        class="flex-1 border border-green-500 bg-gray-900 w-full px-3 py-2 text-lg sm:text-base sm:px-1 sm:py-0">
                </label>

                <div class="flex flex-col sm:flex-row gap-4 sm:justify-between">
                    <label class="flex flex-col sm:flex-row items-start sm:items-center gap-2">
                        <span>Radar sweep:</span>
                        <input
                            name="scanline"
                            type="checkbox"
                            %SCANLINE%
                            class="px-3 sm:px-1 accent-green-500">
                    </label>
                    <label class="flex flex-col sm:flex-row items-start sm:items-center gap-2">
                        <span>Aircraft Info:</span>
                        <input
                            name="infotext"
                            type="checkbox"
                            %INFOTEXT%
                            class="px-3 sm:px-1 accent-green-500">
                    </label>
                    <label class="flex flex-col sm:flex-row items-start sm:items-center gap-2">
                        <span>Directional Aircraft:</span>
                        <input
                            name="triangle"
                            type="checkbox"
                            %TRIANGLE%
                            class="px-3 sm:px-1 accent-green-500">
                    </label>
                </div>

                <div class="flex flex-col sm:flex-row gap-4 sm:gap-5">
                    <input
                        type="submit"
                        value="Save"
                        class="bg-green-500 text-black mt-4 px-4 py-3 text-lg sm:text-base sm:px-2 sm:py-0 self-start cursor-pointer">

                        <div id="result" class="mt-4 px-1 sm:px-10"></div>
                </div>
            </form>

            <a href="/update" class="mt-6 inline-block underline">Atualizar firmware</a>
        </fieldset>

        <script>
            document.getElementById('cfg').addEventListener('submit', function(e) {
                e.preventDefault();
                fetch(this.action, { method: 'POST', body: new FormData(this) })
                    .then(r => r.text())
                    .then(html => document.getElementById('result').innerHTML = html);
            });
        </script>
    </body>
</html>
)";

// Pagina de atualizacao OTA. Servida SEM o processador de templates, e por isso o
// sinal de porcentagem pode aparecer literal aqui - na pagina de configuracao acima
// ele teria de virar a entidade &#37;, senao o processador engoliria o HTML ate o
// proximo '%'.
static const char UPDATE_HTML[] PROGMEM = R"(
<html>
    <head>
        <meta name="viewport" content="width=device-width, initial-scale=1">
        <title>Atualizar Micro Radar</title>
        <script src="https://cdn.jsdelivr.net/npm/@tailwindcss/browser@4.3.0"></script>
    </head>
    <body class="font-mono bg-gray-900 text-green-500 min-h-screen p-4 sm:p-0 text-md sm:text-sm">
        <fieldset class="border border-green-500 p-5 w-full max-w-2xl mx-auto sm:m-10">
            <legend class="px-2">Atualizar firmware</legend>

            <p class="mb-4">Selecione o arquivo <span class="text-green-300">firmware.bin</span> gerado pelo PlatformIO.</p>

            <form id="f" method="POST" action="/update" enctype="multipart/form-data" class="flex flex-col gap-4 sm:gap-2">
                <input
                    type="file"
                    name="firmware"
                    accept=".bin"
                    required
                    class="border border-green-500 bg-gray-900 w-full px-3 py-2 text-lg sm:text-base sm:px-1 sm:py-0">

                <input
                    type="submit"
                    value="Enviar"
                    class="bg-green-500 text-black mt-4 px-4 py-3 text-lg sm:text-base sm:px-2 sm:py-0 self-start cursor-pointer">
            </form>

            <div class="mt-6 border border-green-500 h-6 hidden" id="bar-wrap">
                <div class="bg-green-500 h-full w-0" id="bar"></div>
            </div>
            <div id="msg" class="mt-3"></div>

            <p class="mt-6 text-green-700">
                A placa reinicia sozinha ao terminar. Nao desligue durante o envio.
            </p>
            <a href="/" class="mt-4 inline-block underline">Voltar a configuracao</a>
        </fieldset>

        <script>
            const form = document.getElementById('f');
            const bar = document.getElementById('bar');
            const barWrap = document.getElementById('bar-wrap');
            const msg = document.getElementById('msg');

            form.addEventListener('submit', function(e) {
                e.preventDefault();
                const data = new FormData(form);
                const xhr = new XMLHttpRequest();

                barWrap.classList.remove('hidden');
                msg.textContent = 'Enviando...';

                xhr.upload.addEventListener('progress', function(ev) {
                    if (!ev.lengthComputable) return;
                    const pct = Math.round((ev.loaded / ev.total) * 100);
                    bar.style.width = pct + '%';
                    msg.textContent = 'Enviando... ' + pct + '%';
                });

                xhr.addEventListener('load', function() {
                    if (xhr.status === 200 && xhr.responseText.indexOf('OK') === 0) {
                        msg.textContent = 'Gravado. A placa esta reiniciando.';
                    } else {
                        msg.textContent = 'Falhou: ' + xhr.responseText;
                    }
                });

                xhr.addEventListener('error', function() {
                    msg.textContent = 'Conexao perdida durante o envio.';
                });

                xhr.open('POST', '/update');
                xhr.send(data);
            });
        </script>
    </body>
</html>
)";

void ConfigurationWebServer::Initialise() {
    // start mDNS and check result
    if (!MDNS.begin("microradar")) {
        Serial.println("[WARN] Failed to start mDNS. Continuing without mDNS...");
    }

    // Handle visit to config web server
    server.on("/", HTTP_GET, [&](AsyncWebServerRequest* request) {
        Serial.println("[GET] Handling request to config web server...");

        // read all values up front so the processor lambda can capture by value
        prefs.begin("config", true);
        const String latitude = prefs.getString("latitude", "");
        const String longitude = prefs.getString("longitude", "");
        const String radius = prefs.getString("radius", "1.0");
        const String brightMax = prefs.getString("bright-max", "100");
        const String brightMin = prefs.getString("bright-min", "4");
        const String openskyClientId = prefs.getString("opensky-id", "");
        String openskySecret = prefs.getString("opensky-secret", "");
        const String scanlineEnabled = prefs.getString("scanline", "true");
        const String infoTextEnabled = prefs.getString("infotext", "true");
        const String triangleEnabled = prefs.getString("triangle", "true");
        const int langIndex = prefs.getString("lang", "0").toInt();
        const int themeIndex = prefs.getString("theme", "0").toInt();
        prefs.end();

        // mask secret before sending to client
        std::fill(openskySecret.begin(), openskySecret.end(), '*');

        // template processor called once per %PLACEHOLDER% token found in CONFIG_HTML.
        AsyncWebServerResponse* response = request->beginResponse(
            200, "text/html",
            (const uint8_t*)CONFIG_HTML, sizeof(CONFIG_HTML) - 1,
            [latitude, longitude, radius, brightMax, brightMin, openskyClientId, openskySecret, scanlineEnabled, infoTextEnabled, triangleEnabled, langIndex, themeIndex]
            (const String& var) -> String {
                if (var == "LATITUDE")       return latitude;
                if (var == "LONGITUDE")      return longitude;
                if (var == "RADIUS")         return radius;
                if (var == "BRIGHT_MAX")     return brightMax;
                // marca a opcao gravada como selecionada nos dois menus suspensos
                if (var == "LANG_PT")        return langIndex == 0 ? "selected" : "";
                if (var == "LANG_EN")        return langIndex == 1 ? "selected" : "";
                if (var.startsWith("THEME_")) return var.substring(6).toInt() == themeIndex ? "selected" : "";
                if (var == "BRIGHT_MIN")     return brightMin;
                if (var == "OPENSKY_ID")     return openskyClientId;
                if (var == "OPENSKY_SECRET") return openskySecret;
                if (var == "SCANLINE")       return scanlineEnabled == "true" ? "checked" : "";
                if (var == "INFOTEXT")       return infoTextEnabled == "true" ? "checked" : "";
                if (var == "TRIANGLE")       return triangleEnabled == "true" ? "checked" : "";
                return "";
            }
        );
        request->send(response);
        }
    );

    // Handle save submission to web server
    server.on("/save", HTTP_POST, [&](AsyncWebServerRequest* request) {
        Serial.println("[POST] Handling form submission to config web server...");

        // safe parameter retrieval helper lambda
        auto TrySaveParam = [request, this](const char* paramName) {
            const auto* param = request->getParam(paramName, true);
            if (param == nullptr)
                return false;

            prefs.putString(paramName, param->value());
            return true;
            };

        prefs.begin("config", false);

        TrySaveParam("latitude");
        TrySaveParam("longitude");
        TrySaveParam("radius");
        TrySaveParam("bright-max");
        TrySaveParam("bright-min");
        TrySaveParam("lang");
        TrySaveParam("theme");
        TrySaveParam("opensky-id");

        const auto* param = request->getParam("opensky-secret", true);
        if (param != nullptr) {
            const String& secret = param->value();
            if (secret.indexOf('*') == -1) { // Special handling for secret: don't overwrite with masked value
                prefs.putString("opensky-secret", secret);
            }
        }

        prefs.putString("scanline", request->hasParam("scanline", true) ? "true" : "false");
        prefs.putString("triangle", request->hasParam("triangle", true) ? "true" : "false");
        prefs.putString("infotext", request->hasParam("infotext", true) ? "true" : "false");
        prefs.end();

        request->send(200, "text/html", "Saved - restarting device...");
        ESP.restart();
        }
    );

    // Pagina de atualizacao OTA
    server.on("/update", HTTP_GET, [](AsyncWebServerRequest* request) {
        request->send_P(200, "text/html", UPDATE_HTML);
        }
    );

    // Recebimento do firmware. O primeiro lambda responde quando o upload termina; o
    // segundo e chamado em pedacos, conforme os bytes chegam.
    server.on("/update", HTTP_POST,
        [](AsyncWebServerRequest* request) {
            const bool failed = Update.hasError();

            // Connection: close faz o navegador encerrar a conexao antes do reboot,
            // em vez de ficar esperando uma resposta que nao vira
            AsyncWebServerResponse* response = request->beginResponse(
                200, "text/plain", failed ? "FALHOU - veja o serial" : "OK");
            response->addHeader("Connection", "close");
            request->send(response);

            if (!failed) {
                Serial.println("[ota] gravacao concluida, reiniciando");
                delay(200); // deixa a resposta sair antes do reboot
                ESP.restart();
            }
        },
        [](AsyncWebServerRequest* request, const String& filename, size_t index,
           uint8_t* data, size_t len, bool final) {
            if (index == 0) {
                Serial.printf("[ota] recebendo %s\n", filename.c_str());

                // UPDATE_SIZE_UNKNOWN: o tamanho total so se conhece ao fim do upload,
                // entao o Update usa a particao inativa inteira como limite
                if (!Update.begin(UPDATE_SIZE_UNKNOWN)) {
                    Update.printError(Serial);
                    return;
                }
            }

            if (Update.write(data, len) != len) {
                Update.printError(Serial);
                return;
            }

            if (final) {
                if (Update.end(true))
                    Serial.printf("[ota] %u bytes gravados\n", (unsigned)(index + len));
                else
                    Update.printError(Serial);
            }
        }
    );

    server.begin();
}

const String ConfigurationWebServer::GetStoredString(const char* key)
{
    prefs.begin("config", true);
    const String value = prefs.getString(key, "");
    prefs.end();
    return value;
}

void ConfigurationWebServer::SetStoredString(const char* key, const String& value)
{
    prefs.begin("config", false);
    prefs.putString(key, value);
    prefs.end();
}