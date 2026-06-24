# Cardputer ADV Firmware

Firmware PlatformIO/Arduino para o M5Stack Cardputer ADV consumir a API do Raspberry.

## Configuração

```bash
cp include/config.example.h include/config.h
```

Edite `include/config.h` com Wi-Fi e URL da API:

```cpp
#define WIFI_SSID "sua-rede"
#define WIFI_PASSWORD "sua-senha"
#define RPI_API_BASE_URL "http://raspberry.local:5050"
```

## Build e upload

```bash
pio run
pio run -t upload
pio device monitor -b 115200
```

No boot o firmware imprime no Serial:

- Flash size.
- Heap livre.
- PSRAM size.
- Free PSRAM.

## MVP implementado

- Boot visual.
- Conexão Wi-Fi.
- Chamada a `/api/status`.
- Home visual com Música, Airflow, Docker, Codex, Sistema e Config.
- Listagem de playlists e músicas via API.
- URL de stream MP3 64 kbps com fallback 48 kbps.
- Listagem de DAGs e containers.
- Tela de sistema com heap/PSRAM.

O backend de áudio já está isolado em `AudioBackend`, mas a saída real pelo ES8311/I2S do Cardputer ADV ainda precisa ser finalizada com os pinos corretos e teste no hardware.

