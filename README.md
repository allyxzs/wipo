<div align="center">
  <img src="assets/logo.svg" width="560" alt="WiPo — pixels no ar">
  <p><strong>Escreva. Desenhe. Acenda.</strong><br>Um estúdio no navegador para controlar um display conectado ao ESP32.</p>
  <img src="https://img.shields.io/badge/ESP32-Wi--Fi-81d9bd?style=for-the-badge" alt="ESP32 Wi-Fi">
  <img src="https://img.shields.io/badge/displays-MAX7219%20%2F%20LCD%2016x2-8eb3df?style=for-the-badge" alt="Matriz ou LCD">
  <img src="https://img.shields.io/badge/protocolo-HTTP%20%2B%20MQTT-caa9e6?style=for-the-badge" alt="HTTP e MQTT">
</div>

![Prévia ilustrativa do painel WiPo](assets/overview.svg)

**WiPo** é um servidor web embarcado no ESP32. Abra o endereço do dispositivo no celular, digite uma mensagem ou desenhe na grade 8×8 e envie o conteúdo para uma matriz de LEDs MAX7219. A mesma base também pode ser compilada para um LCD I²C 16×2, que exibe texto. Há rotas HTTP para integração e um cliente MQTT opcional para receber comandos de outros sistemas.

> **Estado do projeto:** primeira versão funcional de firmware e painel web, com simulador de API para experimentar sem hardware. As imagens e animações abaixo são **demonstrações ilustrativas**, não fotografias de um dispositivo físico.

## O que já funciona

| Recurso | Matriz 8×8 | LCD 16×2 |
| --- | --- | --- |
| Mensagem enviada pelo painel ou HTTP | Texto ASCII em rolagem | Primeiros 32 caracteres em duas linhas |
| Desenho de 64 pixels | Exibição direta | Indisponível; a API retorna `409` |
| MQTT | Texto e pixels | Texto |
| Rede | Wi-Fi configurado; ponto de acesso após 12 segundos sem conexão | Igual |

![Prévia ilustrativa do editor de pixels](assets/editor.svg)

### Em movimento

![GIF ilustrativo do envio de mensagem](assets/message-flow.gif)

![GIF ilustrativo do desenho na matriz](assets/pixel-flow.gif)

## Arquitetura

```mermaid
flowchart LR
    A[Celular ou computador] -->|HTTP| B[ESP32 e painel web]
    C[Cliente MQTT] -->|Broker| B
    B --> D[Matriz MAX7219 ou LCD I²C]
```

O ESP32 serve `index.html`, CSS, JavaScript e a API na porta 80. O script `tools/embed_web.py` gera `include/web_assets.h`, armazenando os arquivos do painel no firmware. O painel consulta `/api/state` a cada cinco segundos e envia alterações imediatamente. O MQTT é opcional e só funciona quando o ESP32 entra na rede Wi-Fi configurada.

## Peças e ligações

- ESP32 DevKit com cabo USB de dados.
- **Uma** matriz MAX7219 8×8 **ou** um LCD 16×2 com interface I²C.
- Fonte adequada para o display, fios, terra comum e conversão de nível lógico quando exigida pelo módulo. Os GPIOs do ESP32 trabalham em **3,3 V** e não toleram sinais de 5 V.

| Matriz MAX7219 | ESP32 padrão | LCD I²C 16×2 | ESP32 padrão |
| --- | --- | --- | --- |
| DIN | GPIO 23 | SDA | GPIO 21 |
| CLK | GPIO 18 | SCL | GPIO 22 |
| CS | GPIO 5 | Endereço | `0x27` em `config.h` |
| GND | GND comum | GND | GND comum |

Alimente o display conforme a especificação do **seu módulo**. Muitas placas MAX7219 usam 5 V e podem exigir conversão de nível nos sinais DIN/CLK/CS. Módulos LCD I²C alimentados em 5 V também podem colocar 5 V nas linhas SDA/SCL: use uma solução compatível com 3,3 V. Ajuste pinos e endereço I²C em `include/config.h` se o seu hardware for diferente. Dependendo da orientação física, a matriz poderá aparecer espelhada ou girada; a renderização está em `src/main.cpp`.

## Instalação no ESP32

Requer [PlatformIO](https://platformio.org/install), uma placa compatível com `esp32dev` e acesso à rede para instalar as bibliotecas declaradas em `platformio.ini`.

```bash
cp include/config.example.h include/config.h
```

Edite `include/config.h`: defina `WIPO_WIFI_SSID`, `WIPO_WIFI_PASSWORD` e uma senha de ponto de acesso com **pelo menos oito caracteres**. Mantenha `WIPO_MQTT_HOST` vazio para usar somente HTTP. O arquivo real de configuração é ignorado pelo Git.

O ambiente padrão do `platformio.ini` é `matrix`. Para LCD, use o ambiente `lcd`. Depois:

```bash
python3 tools/embed_web.py
pio run
pio run --target upload
pio device monitor
```

Para compilar e gravar o perfil LCD, use `pio run -e lcd` e `pio run -e lcd --target upload`.

O monitor serial, em **115200 baud**, mostra o endereço. No Wi-Fi, abra `http://IP_DO_ESP32/`. Se a rede não conectar em 12 segundos, o ESP32 cria **WiPo-Display**; conecte o celular com a senha configurada e abra `http://192.168.4.1/`. O ponto de acesso permite controle local sem roteador, mas não alcança um broker MQTT externo.

## Experimente sem hardware

O simulador usa a **mesma interface web** e emula as rotas HTTP; ele não controla um display nem um broker MQTT.

```bash
python3 tools/demo_server.py
```

Abra `http://127.0.0.1:8765/`. Para validar o editor de pixels, use `npm test` com Node.js. Execute também `python3 -m unittest discover -s tests` para verificar as rotas do simulador. Os testes cobrem endereçamento, alternância e validação dos 64 pixels, além das rotas de estado e envio.

## API HTTP

O conteúdo é JSON. Os exemplos partem de `http://192.168.4.1` no modo ponto de acesso; troque o endereço quando usar o Wi-Fi doméstico.

```bash
curl http://192.168.4.1/api/state
curl -X POST http://192.168.4.1/api/message -H 'Content-Type: application/json' -d '{"text":"OLA WIPO"}'
curl -X POST http://192.168.4.1/api/pixels -H 'Content-Type: application/json' -d '{"pixels":"0000000001100110111111111111111101111110001111000001100000000000"}'
```

`GET /api/state` informa `display`, `kind`, `text`, `pixels`, `online` e `ip`. `POST /api/message` aceita `text` com **1 a 120 bytes**; na matriz, apenas letras ASCII A–Z, números e espaços têm glifos, com outros caracteres renderizados como espaço. O LCD mostra até 32 bytes. `POST /api/pixels` exige exatamente **64 caracteres** `0`/`1`, em ordem de linhas, e só funciona no perfil matriz. JSON acima de 512 bytes ou entradas inválidas recebem erro. O estado fica na memória e se perde ao reiniciar o ESP32.

## MQTT opcional

Configure host, porta, usuário/senha e prefixo em `config.h`. Com `WIPO_MQTT_PREFIX` igual a `wipo/esp32`:

| Tópico | Direção | Conteúdo |
| --- | --- | --- |
| `wipo/esp32/set/text` | Broker → ESP32 | Texto simples, até 120 bytes |
| `wipo/esp32/set/pixels` | Broker → ESP32 | String de 64 bits `0`/`1`, somente matriz |
| `wipo/esp32/state` | ESP32 → broker | JSON do estado, retido |
| `wipo/esp32/status` | ESP32 → broker | `online`/`offline`, retido, com last will |

```bash
mosquitto_pub -h SEU_BROKER -t wipo/esp32/set/text -m 'OLA WIPO'
mosquitto_pub -h SEU_BROKER -t wipo/esp32/set/pixels -m '0000000001100110111111111111111101111110001111000001100000000000'
```

O cliente tenta reconectar a cada cinco segundos. A biblioteca PubSubClient publica com QoS 0 e usa um buffer de 512 bytes. Para uso fora de uma rede confiável, esta versão ainda precisa de autenticação HTTP e transporte criptografado; **não exponha a porta 80 do ESP32 à internet**.

## Organização

```text
src/main.cpp             servidor, display, Wi-Fi e MQTT
include/config.example.h configuração de exemplo (sem credenciais reais)
include/web_assets.h     interface web embutida, gerada pelo script
web/                     painel responsivo e editor de pixels
tools/demo_server.py     simulador HTTP local
tools/embed_web.py       empacotador da interface
tools/make_gifs.py       geração dos GIFs ilustrativos
tests/                   testes da lógica do editor
assets/                  logo, prévias e animações do README
```

## Próximos passos

Persistência da última mensagem, painel para configurar Wi-Fi sem recompilar, autenticação do controle local, glifos Unicode, mais formatos de display e testes em hardware físico. Contribuições e relatos de módulos compatíveis são bem-vindos.

<div align="center"><sub>WiPo · seu próximo pixel está a um toque de distância ✳</sub></div>
