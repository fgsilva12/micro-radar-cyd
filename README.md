# micro-radar-cyd

Porte do [micro-radar](https://github.com/AnthonySturdy/micro-radar) de Anthony Sturdy para a
placa **ESP32-2432S028R**, mais conhecida como *Cheap Yellow Display* (CYD): ESP32 com LCD
ILI9341 de 320x240, touch resistivo XPT2046, LED RGB e LDR embarcados.

O projeto original foi feito para um ESP32-C3 com tela redonda de 240x240 e sem toque. Este fork
mantém a lógica de rastreamento (API OpenSky, projeção das aeronaves, varredura) e reescreve a
camada de interface para tirar proveito do que a CYD tem a mais: tela maior em retrato, toque,
brilho automático e LED de status.

## O que muda em relação ao upstream

**Hardware e drivers**

- `include/LGFX.h` reescrito para o painel ILI9341 + touch XPT2046 da CYD, com a calibração do
  toque medida nesta unidade. O painel é BGR (`rgb_order = true`) — algo que só aparece quando o
  tema deixa de ser verde.
- `include/BoardPeripherals.h` (novo): backlight, LDR e LED RGB da placa. O backlight é acionado
  direto pelo LEDC no GPIO21, porque nesta placa o `tft.setBrightness()` do LovyanGFX não surte
  efeito no painel. O brilho segue a luz ambiente com curva de resposta e correção de gama, dentro
  de uma faixa mínima/máxima configurável.

**Interface por toque**

- `src/ConfigWindow.*` (novo): janela de configuração desenhada sobre o radar, operável só por
  toque — brilho máx/mín, linha de varredura, texto informativo, ícone triangular, tema e
  "esquecer WiFi". Salvar grava na NVS e reinicia a placa. Latitude, longitude e credenciais da
  OpenSky continuam apenas na página web, por serem texto livre.
- `src/InfoWindow.*` (novo): toque na área do radar abre os detalhes da aeronave mais próxima —
  não é preciso acertar o ícone, basta cair por perto.
- `include/TouchButton.h` (novo): áreas de toque retangulares, propositalmente maiores que os
  elementos desenhados, já que o touch resistivo perde precisão perto das bordas.
- Rodapé com setas +/- para o raio de busca e engrenagem de acesso à configuração.

**Aparência**

- `include/Theme.h` (novo): paleta única do projeto, com quatro temas trocáveis em tempo de
  execução (verde, âmbar, ciano, branco) e níveis semânticos de intensidade — do primeiro plano
  aos anéis de alcance.
- `include/PlaneIcons.h` (novo): ícones de aeronave, recoloridos conforme o tema ativo.
- Layout em retrato (`setRotation(2)`): título e engrenagem no topo, radar quadrado de 240x240 no
  meio, controles de raio no rodapé.

**Comportamento**

- Três piscadas azuis no LED da placa sempre que uma aeronave nova entra no raio.

## Hardware

- ESP32-2432S028R (CYD) — versão de touch resistivo, com um único conector USB.
- Nada a soldar. Os arquivos de gabinete em `hardware/` são do projeto original e servem à tela
  redonda do ESP32-C3, **não** à CYD.

## Compilando

Projeto [PlatformIO](https://platformio.org/):

```bash
pio run --target upload
```

O `platformio.ini` define um `build_dir` fora da árvore do projeto
(`C:\pio-build\micro-radar-cyd`), para contornar o limite de comprimento de caminho do Windows.
Ajuste ou remova essa linha conforme o seu ambiente.

## Primeiro uso

1. Na primeira inicialização a placa sobe um ponto de acesso WiFi (WiFiManager) — conecte-se a ele
   e informe a rede de casa.
2. Com a placa na rede, acesse o IP dela pelo navegador para configurar latitude, longitude, raio e
   as credenciais da API OpenSky (`opensky-id` / `opensky-secret`). Sem credenciais a API funciona,
   mas com um limite de requisições bem menor.
3. Os ajustes visuais ficam na engrenagem, na própria tela.

## Créditos e licença

Projeto original: [AnthonySturdy/micro-radar](https://github.com/AnthonySturdy/micro-radar).
Dados de voo pela [API OpenSky Network](https://openskynetwork.github.io/opensky-api/).

Licença MIT, herdada do upstream — veja [LICENSE](LICENSE).
