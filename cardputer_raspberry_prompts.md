# Prompts completos — Cardputer ADV + Raspberry API

Projeto: **M5Stack Cardputer ADV como mini player Navidrome, painel Airflow, gerenciador Docker e cliente Codex pergunta/resposta curta**

Data: 2026-06-24

---

## Visão geral da arquitetura

```text
Cardputer ADV
  -> tela bonita + teclado físico + áudio local
  -> consome APIs HTTP/JSON do Raspberry
  -> toca stream MP3 leve pelo speaker/P2
  -> não guarda senha do Navidrome, Airflow, Docker ou Codex
  -> não executa comandos livres

Raspberry API
  -> proxy Navidrome
  -> transcodifica áudio para MP3 leve
  -> integra Airflow
  -> integra Docker
  -> integra Codex em modo pergunta/resposta curta
  -> expõe JSON pequeno para o Cardputer
```

Regras principais:

```text
Não usar SSH para áudio.
Não usar terminal Linux cru no Cardputer.
Não usar VNC.
Não enviar pixels pela rede.
Não expor senhas/tokens no firmware.
Não executar comandos arbitrários vindos do Cardputer.
Ações perigosas exigem confirmação.
```

---

# Prompt 1 — Firmware do Cardputer ADV

Copie o prompt abaixo no Codex para criar o projeto do firmware.

```text
Quero criar um firmware para o M5Stack Cardputer ADV usando PlatformIO com Arduino/C++.

Objetivo:
Criar um mini sistema visual para o Cardputer ADV que funcione como:
1. Player leve do Navidrome.
2. Painel visual do Raspberry.
3. Controle remoto do Airflow.
4. Interface de gerenciamento Docker.
5. Cliente Codex em modo pergunta/resposta curta.
6. Interface tipo TUI bonita, mas renderizada localmente no Cardputer.

Importante:
- O áudio deve tocar pelo próprio Cardputer ADV, pelo speaker interno ou saída 3.5mm.
- A qualidade do áudio pode ser baixa.
- Não usar SSH para streaming de áudio.
- A comunicação principal será HTTP/JSON com uma API proxy rodando no Raspberry.
- O Raspberry vai esconder as credenciais do Navidrome, Airflow, Docker e Codex.
- O Cardputer não deve ter senha do Airflow, Navidrome, Docker ou Codex hardcoded.
- Não criar terminal Linux puro.
- Criar uma UI visual própria, estilo TUI moderna.
- Priorizar estabilidade em vez de qualidade de áudio.

Hardware alvo:
- M5Stack Cardputer ADV.
- ESP32-S3.
- Tela 240x135.
- Teclado físico.
- Codec de áudio ES8311.
- Speaker interno.
- Saída P2/3.5mm.
- microSD disponível.

Stack desejada:
- PlatformIO.
- Arduino framework.
- M5Cardputer.
- M5Unified.
- M5GFX.
- M5Canvas.
- WiFi.h.
- HTTPClient.h.
- ArduinoJson.
- Uma biblioteca de áudio para ESP32 capaz de tocar MP3 HTTP stream ou MP3 local.
- Avaliar primeiro ESP8266Audio.
- Avaliar ESP32-audioI2S apenas se houver PSRAM disponível.
- Criar camada AudioBackend para permitir troca futura da lib.

Primeira regra técnica:
No boot, imprimir no Serial:
- Flash size.
- Heap livre.
- PSRAM size com ESP.getPsramSize().
- Free PSRAM com ESP.getFreePsram().

Se PSRAM for 0, evitar depender de libs que exigem PSRAM.

Qualidade de áudio padrão:
- Formato: MP3.
- Bitrate padrão: 64 kbps.
- Fallback: 48 kbps.
- Mono.
- Sample rate: 22050 Hz.
- Sem capa/artwork.
- Sem FLAC direto no Cardputer.
- Sem MP3 320 kbps no MVP.

Arquitetura do projeto:

src/
  main.cpp
  AppState.h
  AppState.cpp
  ApiClient.h
  ApiClient.cpp
  UiRenderer.h
  UiRenderer.cpp
  KeyboardHandler.h
  KeyboardHandler.cpp
  AudioPlayer.h
  AudioPlayer.cpp
  AudioBackend.h
  AudioBackendEsp8266Audio.h
  AudioBackendEsp8266Audio.cpp
  Models.h
  Utils.h
  Utils.cpp

include/
  config.example.h
  config.h

Config:
Criar config.example.h com:
- WIFI_SSID.
- WIFI_PASSWORD.
- RPI_API_BASE_URL, exemplo: http://raspberry.local:5050.
- DEFAULT_VOLUME = 60.
- DEFAULT_BITRATE = 64.
- FALLBACK_BITRATE = 48.
- DEVICE_NAME = "cardputer-adv".

Não commitar config.h.

API esperada do Raspberry:

Sistema:
GET /api/status
GET /api/system/info

Navidrome:
GET /api/navidrome/status
GET /api/navidrome/playlists
GET /api/navidrome/playlists/{id}/songs
GET /api/navidrome/songs/{id}
GET /api/navidrome/stream/{id}?bitrate=64&mono=true&sample_rate=22050
GET /api/navidrome/search?q=texto

Airflow:
GET /api/airflow/status
GET /api/airflow/dags
GET /api/airflow/dags/{dag_id}
GET /api/airflow/dags/{dag_id}/runs
GET /api/airflow/dags/{dag_id}/runs/{run_id}
GET /api/airflow/dags/{dag_id}/tasks
GET /api/airflow/dags/{dag_id}/runs/{run_id}/tasks
GET /api/airflow/dags/{dag_id}/runs/{run_id}/tasks/{task_id}/logs
POST /api/airflow/dags/{dag_id}/trigger
POST /api/airflow/dags/{dag_id}/pause
POST /api/airflow/dags/{dag_id}/unpause
POST /api/airflow/dags/{dag_id}/runs/{run_id}/clear-failed
POST /api/airflow/dags/{dag_id}/runs/{run_id}/retry-failed

Docker:
GET /api/docker/status
GET /api/docker/containers
GET /api/docker/containers/{container_id}
GET /api/docker/containers/{container_id}/logs?lines=30
POST /api/docker/containers/{container_id}/start
POST /api/docker/containers/{container_id}/stop
POST /api/docker/containers/{container_id}/restart
GET /api/docker/images
GET /api/docker/volumes
GET /api/docker/compose/projects

Codex:
GET /api/codex/status
GET /api/codex/projects
POST /api/codex/ask
GET /api/codex/last
GET /api/codex/responses/{response_id}

Telas principais:

1. Boot
Mostrar:
- Cardputer Control.
- Conectando Wi-Fi.
- Conectando API Raspberry.
- Heap/PSRAM resumido.
- Status de áudio.

2. Home
Menu:
- Música.
- Airflow.
- Docker.
- Codex.
- Sistema.
- Config.

3. Música / Navidrome
Menu:
- Playlists.
- Buscar.
- Tocando agora.
- Status Navidrome.

4. Playlists
- Listar playlists vindas da API.
- UP/DOWN navega.
- ENTER abre.
- BACK volta.

5. Songs
- Listar músicas da playlist.
- ENTER toca.
- SPACE pausa/continua.
- N próxima.
- B anterior.
- +/- volume.
- BACK volta.

6. Now Playing
Mostrar:
- Título.
- Artista.
- Estado: Playing/Paused/Buffering/Error.
- Bitrate atual.
- Volume.
- Barra de progresso aproximada.
- Atalhos.

7. Airflow Home
Menu:
- Status.
- DAGs.
- Runs recentes.
- Favoritas.
- Falhas.
- Buscar DAG.

8. Airflow DAGs
Mostrar lista compacta:
- Nome da DAG.
- Estado paused/unpaused.
- Última execução.
- Último status.
- Próxima execução, se disponível.

Exemplo visual:
┌ Airflow DAGs ──────────────┐
│ > etl_meli_orders    OK    │
│   ga4_daily          FAIL  │
│   academy_api        PAUSE │
│                            │
│ ENTER detalhes  R refresh  │
└────────────────────────────┘

9. Airflow DAG Detail
Mostrar:
- dag_id.
- paused/unpaused.
- schedule.
- last_run_state.
- last_run_date.
- next_run_date.
- Botões:
  - T trigger.
  - P pause/unpause.
  - R runs.
  - L logs/falhas.
  - BACK voltar.

10. Airflow Runs
Mostrar últimas execuções:
- run_id curto.
- state.
- logical_date.
- start_date.
- duration, se disponível.

11. Airflow Run Detail
Mostrar:
- run_id.
- state.
- start/end.
- failed tasks.
- success tasks.
- running tasks.
Ações:
- Ver tasks.
- Ver logs de task.
- Retry failed, com confirmação.
- Clear failed, com confirmação.

12. Airflow Task Logs
Mostrar logs recentes em linhas curtas.
Como a tela é pequena:
- Quebrar/cortar linhas grandes.
- Mostrar últimas 6 a 8 linhas.
- Permitir scroll UP/DOWN.
- R refresh.
- BACK volta.

13. Docker Home
Menu:
- Containers.
- Compose Projects.
- Images.
- Volumes.
- Logs.
- Prune, somente com confirmação e desabilitado por padrão.

14. Docker Containers
Mostrar lista compacta:
- nome do container.
- status: running/exited/restarting.
- image curta.
- portas, se couber.

Exemplo visual:
┌ Docker Containers ─────────┐
│ > navidrome      RUN       │
│   postgres       RUN       │
│   airflow-web    RUN       │
│   airflow-sch    RUN       │
│                            │
│ ENTER detalhes  R refresh  │
└────────────────────────────┘

15. Docker Container Detail
Mostrar:
- name.
- status.
- image.
- created.
- ports.
- cpu/mem, se API fornecer.
Ações:
- S start.
- T stop.
- R restart.
- L logs.
- B back.
Toda ação start/stop/restart precisa pedir confirmação.

16. Docker Logs
Mostrar últimas linhas de log de um container.
Como a tela é pequena:
- Mostrar 6 a 8 linhas por vez.
- Cortar linhas longas.
- UP/DOWN scroll.
- R refresh.
- BACK volta.

17. Codex Home
Menu:
- Perguntar ao Codex.
- Última resposta.
- Projetos.
- Modo leitura.
- Modo tarefa, desabilitado por padrão.

18. Codex Ask
Criar tela simples de pergunta.
Como digitar texto no Cardputer é limitado:
- Permitir digitar texto curto pelo teclado.
- ENTER envia pergunta.
- BACK apaga/volta.
- Mostrar contador de caracteres.
- Limitar pergunta a 300 caracteres no MVP.

Exemplo:
┌ Perguntar Codex ───────────┐
│ Projeto: atual             │
│                            │
│ > Como rodo esse projeto?  │
│                            │
│ ENTER enviar  BACK apagar  │
└────────────────────────────┘

19. Codex Answer
Mostrar só resposta curta.
Não mostrar output bruto gigante.
Não mostrar logs completos.
Mostrar:
- resposta resumida.
- arquivos citados, se houver.
- se foi truncado.
- opção R para atualizar/repetir.
- opção L para ver resumo de log, não log completo.

Exemplo:
┌ Codex ─────────────────────┐
│ Resposta:                  │
│ Use platformio run -t...   │
│                            │
│ Arquivos: platformio.ini   │
│ Truncado: não              │
│ BACK voltar                │
└────────────────────────────┘

20. Sistema
Mostrar:
- IP.
- CPU temp.
- RAM.
- Disco.
- Uptime.
- Status da API.

21. Config
Mostrar:
- Volume.
- Bitrate: 48/64/96.
- Testar áudio.
- Refresh Wi-Fi.
- Info memória.

Renderização:
Usar M5GFX + M5Canvas.

Criar UiRenderer com:
- begin()
- clear()
- drawTopBar(title)
- drawFooter(text)
- drawMenu(items, selectedIndex)
- drawList(items, selectedIndex, startIndex)
- drawStatusBadge(text, state)
- drawCard(title, lines)
- drawProgressBar(x, y, w, h, percent)
- drawNowPlaying(song, state)
- drawAirflowDagList(dags, selectedIndex)
- drawAirflowRunList(runs, selectedIndex)
- drawDockerContainerList(containers, selectedIndex)
- drawDockerLogViewer(lines, scrollIndex)
- drawCodexAnswer(answer, files, truncated)
- drawLogViewer(lines, scrollIndex)
- drawError(message)
- drawLoading(message)
- push()

Estilo visual:
- Não usar terminal cru.
- Interface tipo TUI moderna.
- Header no topo.
- Footer embaixo.
- Cards com borda.
- Item selecionado destacado.
- Badges para OK, FAIL, RUN, PAUSE, STOP.
- Textos curtos.
- Cortar textos longos com reticências.
- Tela é 240x135, então priorizar layout compacto.

Teclado:
Mapear:
- UP/DOWN/LEFT/RIGHT.
- ENTER.
- BACKSPACE como BACK.
- ESC, se disponível.
- SPACE play/pause.
- N próxima música.
- B música anterior.
- + e - volume.
- R refresh/retry.
- T trigger DAG ou stop container, dependendo da tela.
- P pause/unpause DAG.
- L logs.
- F filtros/falhas.
- S start container.
- Letras/números para busca/pergunta simples.

ApiClient:
Criar ApiClient com:

Sistema:
- begin(baseUrl)
- getStatus()
- getSystemInfo()

Navidrome:
- getNavidromeStatus()
- getPlaylists()
- getPlaylistSongs(id)
- getSong(id)
- getStreamUrl(id, bitrate)
- searchSongs(query)

Airflow:
- getAirflowStatus()
- getAirflowDags()
- getAirflowDag(dag_id)
- getAirflowDagRuns(dag_id)
- getAirflowRun(dag_id, run_id)
- getAirflowTasks(dag_id)
- getAirflowRunTasks(dag_id, run_id)
- getAirflowTaskLogs(dag_id, run_id, task_id)
- triggerAirflowDag(dag_id)
- pauseAirflowDag(dag_id)
- unpauseAirflowDag(dag_id)
- clearFailedAirflowTasks(dag_id, run_id)
- retryFailedAirflowTasks(dag_id, run_id)

Docker:
- getDockerStatus()
- getDockerContainers()
- getDockerContainer(id)
- getDockerContainerLogs(id)
- startDockerContainer(id)
- stopDockerContainer(id)
- restartDockerContainer(id)
- getDockerImages()
- getDockerVolumes()
- getDockerComposeProjects()

Codex:
- getCodexStatus()
- getCodexProjects()
- askCodex(projectId, question, mode)
- getCodexLast()
- getCodexResponse(responseId)

Áudio:
Criar AudioPlayer com:
- begin()
- playUrl(String url)
- pause()
- resume()
- stop()
- setVolume(int volume)
- isPlaying()
- isBuffering()
- update()
- getError()

Se streaming falhar:
- Mostrar erro na tela.
- Tentar fallback para bitrate 48.
- Se ainda falhar, parar áudio e manter UI viva.

Loop principal:
- Não travar.
- Chamar M5Cardputer.update().
- Chamar KeyboardHandler.update().
- Chamar AudioPlayer.update().
- Chamar ApiClient apenas quando necessário.
- Evitar delay longo.
- Usar millis().

Confirmações:
Ações perigosas precisam confirmar:
- Trigger DAG.
- Pause DAG.
- Unpause DAG.
- Clear failed tasks.
- Retry failed tasks.
- Start container.
- Stop container.
- Restart container.
- Restart serviço.
- Shutdown/reboot, se existir no futuro.
- Qualquer prune/remove deve estar desabilitado no MVP.

Tela de confirmação:
┌ Confirmar ─────────────────┐
│ Trigger DAG?               │
│ etl_meli_orders            │
│                            │
│ Y confirma    N cancela    │
└────────────────────────────┘

Regras para Codex no Cardputer:
- Não pedir nem mostrar output completo.
- Sempre pedir resposta curta.
- Limitar a resposta exibida a aproximadamente 700 caracteres.
- Se vier maior, cortar com reticências e mostrar "truncado".
- Não permitir ações que alterem código no MVP.
- O modo padrão deve ser read_only.
- Modo tarefa/edit só deve aparecer se a API informar que está habilitado.

MVP esperado:
1. Cardputer liga.
2. Conecta no Wi-Fi.
3. Chama /api/status.
4. Mostra Home visual.
5. Lista playlists do Navidrome.
6. Toca música via stream MP3 64 kbps.
7. Lista DAGs do Airflow.
8. Mostra detalhes de uma DAG.
9. Mostra últimas execuções.
10. Permite trigger/pause/unpause com confirmação.
11. Mostra logs curtos de tasks.
12. Lista containers Docker.
13. Mostra detalhes/logs curtos de container.
14. Permite start/stop/restart container com confirmação.
15. Lista projetos Codex permitidos.
16. Envia pergunta curta para Codex.
17. Mostra resposta curta no Cardputer.
18. UI continua responsiva durante áudio.

README:
Explicar:
- Como configurar Wi-Fi/API.
- Como compilar no PlatformIO.
- Como fazer upload no Cardputer ADV.
- Como testar áudio com URL MP3 fixa.
- Como testar API do Raspberry.
- Como verificar PSRAM/heap.
- Limitações de áudio.
- Limitações de tela pequena.
- Como usar o menu Airflow.
- Como usar o menu Docker.
- Como usar o menu Codex.

Não usar LVGL no MVP.
Não usar terminal ANSI.
Não usar SSH para áudio.
Não guardar senha do Airflow no firmware.
Não guardar senha do Navidrome no firmware.
Não guardar token do Codex no firmware.
Não executar comandos arbitrários vindos do Cardputer.
Priorizar M5GFX + M5Canvas.
```

---

# Prompt 2 — Raspberry API: Navidrome + Airflow + Docker + Codex + sistema

Copie o prompt abaixo no Codex para criar o projeto da API do Raspberry.

```text
Quero criar uma API Python para Raspberry Pi que será consumida por um M5Stack Cardputer ADV.

Objetivo:
Criar uma API local em Python que funcione como backend seguro para o Cardputer ADV.

Ela deve integrar:
1. Navidrome, para listar playlists/músicas e entregar stream MP3 leve.
2. Airflow, para listar DAGs, execuções, tasks, logs e permitir ações controladas.
3. Docker, para listar containers, logs e permitir start/stop/restart com confirmação.
4. Codex, para perguntas curtas e respostas curtas, sem enviar output bruto gigante ao Cardputer.
5. Sistema do Raspberry, para status de CPU/RAM/disco/IP.

O Cardputer terá pouca memória e tela pequena, então a API precisa entregar:
- JSON pequeno.
- Respostas curtas.
- Logs cortados.
- Áudio leve.
- Nada de output bruto gigante.

Stack:
- Python 3.
- FastAPI.
- uvicorn.
- httpx ou requests.
- pydantic.
- python-dotenv.
- psutil.
- Docker SDK for Python.
- ffmpeg instalado no sistema para transcoding de áudio.
- subprocess com shell=False para fallbacks seguros.

Estrutura:
cardputer_control_api/
  main.py
  app/
    __init__.py
    config.py
    models.py

    routes/
      __init__.py
      status.py
      system.py
      navidrome.py
      airflow.py
      docker.py
      codex.py

    services/
      __init__.py
      navidrome_client.py
      stream_service.py
      airflow_client.py
      airflow_cli_fallback.py
      docker_service.py
      codex_service.py
      system_info.py
      security.py

    utils/
      __init__.py
      text.py
      process.py
      cache.py

  data/
    codex_logs/
    codex_responses/

  config.example.env
  codex_projects.example.json
  requirements.txt
  README.md
  systemd/
    cardputer-control-api.service

Config via .env:
API_HOST=0.0.0.0
API_PORT=5050

NAVIDROME_BASE_URL=http://localhost:4533
NAVIDROME_USERNAME=usuario
NAVIDROME_PASSWORD=senha
NAVIDROME_SALT=abc123
NAVIDROME_API_VERSION=1.16.1
NAVIDROME_CLIENT_NAME=cardputer
DEFAULT_AUDIO_BITRATE=64
FALLBACK_AUDIO_BITRATE=48
DEFAULT_AUDIO_SAMPLE_RATE=22050
DEFAULT_AUDIO_MONO=true
ALLOW_FFMPEG_TRANSCODE=true
FFMPEG_PATH=/usr/bin/ffmpeg

AIRFLOW_ENABLED=true
AIRFLOW_MODE=rest
AIRFLOW_BASE_URL=http://localhost:8080
AIRFLOW_VERSION_MODE=auto
AIRFLOW_USERNAME=usuario
AIRFLOW_PASSWORD=senha
AIRFLOW_AUTH_MODE=auto
AIRFLOW_JWT_TOKEN_CACHE_SECONDS=300
AIRFLOW_CLI_PATH=/usr/local/bin/airflow
AIRFLOW_ALLOWED_DAGS=*
AIRFLOW_DANGEROUS_ACTIONS_REQUIRE_CONFIRMATION=true
AIRFLOW_ALLOW_TRIGGER=true
AIRFLOW_ALLOW_PAUSE=true
AIRFLOW_ALLOW_UNPAUSE=true
AIRFLOW_ALLOW_CLEAR_FAILED=false
AIRFLOW_ALLOW_RETRY_FAILED=false
AIRFLOW_ALLOW_DELETE_RUN=false

DOCKER_ENABLED=true
DOCKER_MODE=sdk
DOCKER_ALLOW_START=true
DOCKER_ALLOW_STOP=true
DOCKER_ALLOW_RESTART=true
DOCKER_ALLOW_REMOVE=false
DOCKER_ALLOW_PRUNE=false
DOCKER_ALLOWED_CONTAINERS=*
DOCKER_LOG_LINES_DEFAULT=30
DOCKER_LOG_MAX_LINES=100

CODEX_ENABLED=true
CODEX_MODE=cli
CODEX_CLI_PATH=/usr/local/bin/codex
CODEX_DEFAULT_PROJECT_ID=cardputer-control-api
CODEX_PROJECTS_CONFIG=./codex_projects.json
CODEX_MAX_QUESTION_CHARS=500
CODEX_MAX_ANSWER_CHARS=900
CODEX_TIMEOUT_SECONDS=120
CODEX_ALLOW_EDIT=false
CODEX_ALLOW_RUN_COMMANDS=false
CODEX_STORE_RAW_LOGS=true
CODEX_RAW_LOG_DIR=./data/codex_logs
CODEX_ALLOW_RAW_LOG_DOWNLOAD=false

Segurança geral:
- A API é para rede local.
- Não expor na internet.
- Não retornar senha/token para o Cardputer.
- Não permitir execução de shell arbitrário.
- Usar allowlist de DAGs.
- Usar allowlist de containers.
- Usar allowlist de projetos Codex.
- Ações perigosas precisam de confirmação lógica.
- Por padrão, permitir trigger/pause/unpause de DAGs.
- Por padrão, permitir start/stop/restart de containers.
- Por padrão, bloquear clear/retry/delete/prune/remove até habilitar no .env.
- Sanitizar dag_id, run_id, task_id, container_id, project_id.
- Usar subprocess com shell=False.
- Usar timeout em todos os comandos.
- Logar erros sem expor segredo.
- Nunca retornar stacktrace cru para o Cardputer.

Endpoints gerais:

GET /api/status
Retorna:
{
  "ok": true,
  "service": "cardputer-control-api",
  "navidrome_ok": true,
  "airflow_ok": true,
  "docker_ok": true,
  "codex_ok": true,
  "default_audio_bitrate": 64
}

GET /api/system/info
Retorna:
{
  "hostname": "raspberry",
  "ip": "192.168.1.50",
  "cpu_temp": "48.2 C",
  "ram_percent": 42,
  "disk_percent": 61,
  "uptime": "2d 04h"
}

Navidrome:

Autenticação Navidrome:
Criar cliente compatível com Subsonic API:
- u=username.
- s=salt.
- t=md5(password + salt).
- v=1.16.1.
- c=cardputer.
- f=json.

GET /api/navidrome/status
Retorna:
{
  "ok": true,
  "navidrome_ok": true
}

GET /api/navidrome/playlists
Retorna:
{
  "items": [
    {"id": "1", "name": "Favoritas", "song_count": 20}
  ]
}

GET /api/navidrome/playlists/{playlist_id}/songs
Retorna lista curta:
{
  "playlist_id": "1",
  "items": [
    {
      "id": "abc",
      "title": "Song",
      "artist": "Artist",
      "album": "Album",
      "duration": 180
    }
  ]
}

GET /api/navidrome/songs/{song_id}
Retorna:
{
  "id": "abc",
  "title": "Song",
  "artist": "Artist",
  "album": "Album",
  "duration": 180,
  "stream_url": "http://raspberry.local:5050/api/navidrome/stream/abc?bitrate=64&mono=true&sample_rate=22050"
}

GET /api/navidrome/stream/{song_id}?bitrate=64&mono=true&sample_rate=22050
Deve entregar MP3 leve para o Cardputer.

Regras de áudio:
- A biblioteca pode conter FLAC, MP3, AAC etc.
- O Cardputer não deve receber FLAC direto.
- Sempre entregar MP3 leve para o Cardputer.
- Padrão: MP3, 64 kbps, mono, 22050 Hz.
- Fallback: MP3, 48 kbps, mono, 22050 Hz.
- Não carregar música inteira na RAM.
- Usar StreamingResponse em chunks.
- Se Navidrome entregar MP3 leve, repassar.
- Se não entregar, usar ffmpeg:

ffmpeg -i INPUT -vn -ac 1 -ar 22050 -b:a 64k -f mp3 -

O INPUT pode ser stream do Navidrome ou caminho local, dependendo do que for mais simples/seguro.

GET /api/navidrome/search?q=texto
Busca músicas por texto e retorna lista pequena.

Airflow:

Criar AirflowClient com dois modos:
1. REST API.
2. CLI fallback local.

O modo REST deve tentar detectar autenticação:
- Airflow 3: obter JWT em /auth/token e usar Authorization: Bearer.
- Airflow 2/FAB: suportar Basic Auth se configurado.
- Se REST falhar e AIRFLOW_MODE=auto, usar CLI fallback.

AirflowClient deve ter métodos:
- health()
- list_dags()
- get_dag(dag_id)
- list_dag_runs(dag_id, limit=10)
- get_dag_run(dag_id, run_id)
- list_tasks(dag_id)
- list_task_instances(dag_id, run_id)
- get_task_log(dag_id, run_id, task_id, try_number=None)
- trigger_dag(dag_id, conf=None)
- pause_dag(dag_id)
- unpause_dag(dag_id)
- clear_failed_tasks(dag_id, run_id)
- retry_failed_tasks(dag_id, run_id)

GET /api/airflow/status
Retorna:
{
  "ok": true,
  "mode": "rest",
  "version": "detected/version/unknown"
}

GET /api/airflow/dags
Retorna JSON compacto:
{
  "items": [
    {
      "dag_id": "etl_meli_orders",
      "is_paused": false,
      "last_run_state": "success",
      "last_run_date": "2026-06-24T10:00:00",
      "next_run_date": "2026-06-25T10:00:00"
    }
  ]
}

GET /api/airflow/dags/{dag_id}
Retorna:
{
  "dag_id": "etl_meli_orders",
  "is_paused": false,
  "schedule": "0 10 * * *",
  "description": "...",
  "last_run_state": "success",
  "last_run_date": "...",
  "next_run_date": "..."
}

GET /api/airflow/dags/{dag_id}/runs?limit=10
Retorna:
{
  "dag_id": "etl_meli_orders",
  "items": [
    {
      "run_id": "...",
      "state": "success",
      "logical_date": "...",
      "start_date": "...",
      "end_date": "...",
      "duration_seconds": 120
    }
  ]
}

GET /api/airflow/dags/{dag_id}/runs/{run_id}
Retorna detalhe da execução:
{
  "dag_id": "etl_meli_orders",
  "run_id": "...",
  "state": "failed",
  "logical_date": "...",
  "start_date": "...",
  "end_date": "...",
  "tasks_summary": {
    "success": 10,
    "failed": 1,
    "running": 0,
    "queued": 0,
    "skipped": 2
  }
}

GET /api/airflow/dags/{dag_id}/tasks
Retorna lista de tasks da DAG.

GET /api/airflow/dags/{dag_id}/runs/{run_id}/tasks
Retorna task instances:
{
  "items": [
    {
      "task_id": "extract",
      "state": "success",
      "try_number": 1,
      "start_date": "...",
      "end_date": "..."
    }
  ]
}

GET /api/airflow/dags/{dag_id}/runs/{run_id}/tasks/{task_id}/logs
Retorna:
{
  "dag_id": "...",
  "run_id": "...",
  "task_id": "...",
  "lines": [
    "linha 1",
    "linha 2"
  ]
}

Regras para logs:
- Retornar só últimas N linhas.
- Padrão: 30 linhas.
- O Cardputer vai mostrar 6-8 linhas por vez.
- Cortar linhas muito longas.
- Airflow escreve logs separados por task e a UI normalmente mostra logs por task.
- Se REST não funcionar, usar fallback de arquivo/CLI quando possível.

POST /api/airflow/dags/{dag_id}/trigger
Body:
{
  "confirm": true,
  "conf": {}
}

Regras:
- Só executar se AIRFLOW_ALLOW_TRIGGER=true.
- Exigir confirm=true.
- Retornar run_id criado.
- Se a DAG estiver pausada, avisar no retorno.

POST /api/airflow/dags/{dag_id}/pause
Body:
{
  "confirm": true
}

POST /api/airflow/dags/{dag_id}/unpause
Body:
{
  "confirm": true
}

POST /api/airflow/dags/{dag_id}/runs/{run_id}/clear-failed
Body:
{
  "confirm": true
}

POST /api/airflow/dags/{dag_id}/runs/{run_id}/retry-failed
Body:
{
  "confirm": true
}

CLI fallback:
Se REST API não estiver disponível, usar comandos locais seguros.

Comandos possíveis:
- airflow dags list --output json.
- airflow dags state DAG_ID RUN_ID.
- airflow dags trigger DAG_ID --conf JSON --output json.
- airflow dags pause DAG_ID.
- airflow dags unpause DAG_ID.
- airflow tasks list DAG_ID --output json.
- airflow tasks states-for-dag-run DAG_ID RUN_ID --output json.

Não usar CLI para comandos perigosos sem allowlist e confirmação.

Docker:

Objetivo:
Permitir que o Cardputer gerencie Docker de forma segura:
- Ver status do Docker.
- Listar containers.
- Ver detalhes.
- Ver logs curtos.
- Start/stop/restart containers com confirmação.
- Listar imagens.
- Listar volumes.
- Listar compose projects, se possível.

Stack:
- Usar Docker SDK for Python preferencialmente.
- Ter fallback para docker CLI com subprocess shell=False.
- Nunca executar comando Docker arbitrário vindo do Cardputer.

GET /api/docker/status
Retorna:
{
  "ok": true,
  "docker_ok": true,
  "mode": "sdk"
}

GET /api/docker/containers
Retorna JSON compacto:
{
  "items": [
    {
      "id": "abc123",
      "name": "navidrome",
      "image": "deluan/navidrome",
      "status": "running",
      "ports": "4533:4533"
    }
  ]
}

GET /api/docker/containers/{container_id}
Retorna:
{
  "id": "abc123",
  "name": "navidrome",
  "image": "deluan/navidrome",
  "status": "running",
  "created": "...",
  "ports": "...",
  "restart_policy": "...",
  "mounts": ["..."]
}

GET /api/docker/containers/{container_id}/logs?lines=30
Retorna:
{
  "container_id": "abc123",
  "name": "navidrome",
  "lines": [
    "linha 1",
    "linha 2"
  ],
  "truncated": true
}

POST /api/docker/containers/{container_id}/start
Body:
{
  "confirm": true
}

POST /api/docker/containers/{container_id}/stop
Body:
{
  "confirm": true
}

POST /api/docker/containers/{container_id}/restart
Body:
{
  "confirm": true
}

GET /api/docker/images
Retorna lista compacta de imagens.

GET /api/docker/volumes
Retorna lista compacta de volumes.

GET /api/docker/compose/projects
Tentar detectar compose projects por labels do Docker Compose:
- com.docker.compose.project

Retornar:
{
  "items": [
    {
      "name": "media",
      "containers": 3,
      "running": 3
    }
  ]
}

Regras de segurança Docker:
- Não permitir rm/prune no MVP.
- Não permitir docker exec arbitrário.
- Não permitir passar comandos livres.
- Aplicar allowlist de containers.
- start/stop/restart exigem confirm=true.
- Logs devem retornar poucas linhas.
- Cortar linhas muito longas para o Cardputer.
- Nunca retornar stacktrace cru.

Codex:

Objetivo:
Permitir que o Cardputer faça perguntas curtas ao Codex e receba respostas curtas, sem baixar o output completo do Codex.

Importante:
- O Codex roda no Raspberry ou máquina onde esta API está instalada.
- O Cardputer não chama Codex diretamente.
- O Cardputer chama esta API.
- A API chama Codex CLI ou OpenAI API, conforme configuração.
- Nunca retornar output bruto gigante.
- Guardar output bruto no Raspberry apenas se necessário.
- Retornar resposta curta e estruturada.

Criar codex_projects.example.json:
{
  "projects": [
    {
      "id": "cardputer-firmware",
      "name": "Cardputer Firmware",
      "path": "/home/pi/projects/cardputer-firmware",
      "read_only": true
    },
    {
      "id": "cardputer-api",
      "name": "Raspberry API",
      "path": "/home/pi/projects/cardputer-control-api",
      "read_only": true
    }
  ]
}

GET /api/codex/status
Retorna:
{
  "ok": true,
  "enabled": true,
  "mode": "cli",
  "cli_available": true
}

GET /api/codex/projects
Retorna:
{
  "items": [
    {
      "id": "cardputer-api",
      "name": "Raspberry API",
      "read_only": true
    }
  ]
}

POST /api/codex/ask
Body:
{
  "project_id": "cardputer-api",
  "question": "Como eu rodo esse projeto?",
  "mode": "read_only",
  "max_answer_chars": 700
}

Regras:
- Validar project_id contra allowlist.
- Limitar pergunta a CODEX_MAX_QUESTION_CHARS.
- O modo padrão é read_only.
- Se CODEX_ALLOW_EDIT=false, nunca permitir edição.
- Se CODEX_ALLOW_RUN_COMMANDS=false, orientar Codex a não rodar comandos.
- Rodar Codex no diretório do projeto selecionado.
- Adicionar instrução ao prompt do Codex para responder curto e objetivo.
- Pedir explicitamente: "retorne apenas a resposta final curta, sem logs extensos".
- Capturar stdout/stderr.
- Se o output for grande, salvar raw log em arquivo e retornar só resumo.
- Nunca enviar raw log completo para o Cardputer.

Resposta:
{
  "ok": true,
  "response_id": "20260624-abc123",
  "answer": "Resposta curta.",
  "files_referenced": ["README.md", "main.py"],
  "truncated": false,
  "raw_log_available": true,
  "duration_seconds": 12
}

GET /api/codex/last
Retorna a última resposta curta.

GET /api/codex/responses/{response_id}
Retorna resposta curta salva, não o raw log completo.

GET /api/codex/responses/{response_id}/raw
Desabilitado por padrão.
Só habilitar se CODEX_ALLOW_RAW_LOG_DOWNLOAD=true.
Mesmo habilitado, exigir autenticação extra futuramente.

Implementação sugerida:
Criar CodexService com:
- status()
- list_projects()
- ask(project_id, question, mode, max_answer_chars)
- get_last()
- get_response(response_id)

Criar função extract_final_answer(raw_output):
- Tentar extrair a última resposta útil do Codex.
- Remover barras de progresso, logs repetitivos e ruído.
- Se não conseguir, pegar últimas linhas úteis.
- Cortar em max_answer_chars.
- Marcar truncated=true se cortou.

Prompt interno para Codex:
"Você está respondendo para uma tela pequena de 240x135 em um M5Stack Cardputer. Responda em português, de forma curta e direta. Não inclua logs extensos. Não inclua output completo de comandos. Se citar arquivos, liste no máximo 3. Responda com no máximo {max_answer_chars} caracteres."

Segurança Codex:
- Não permitir projeto fora da allowlist.
- Não permitir editar arquivos no MVP.
- Não permitir comandos destrutivos.
- Timeout obrigatório.
- Não expor API key no Cardputer.
- Não retornar segredos encontrados em arquivos.
- Se a pergunta pedir senha, token, .env ou credenciais, recusar.
- Logs brutos ficam só no Raspberry.

Modelos Pydantic:
Criar modelos:
- ApiStatus.
- SystemInfo.
- Playlist.
- Song.
- AirflowDagSummary.
- AirflowDagDetail.
- AirflowDagRunSummary.
- AirflowTaskInstanceSummary.
- AirflowActionResponse.
- DockerContainerSummary.
- DockerContainerDetail.
- DockerActionResponse.
- CodexProject.
- CodexAskRequest.
- CodexAskResponse.

Tratamento de erros:
- Se Airflow estiver offline, retornar ok=false com mensagem curta.
- Se Navidrome estiver offline, retornar ok=false com mensagem curta.
- Se Docker estiver offline, retornar ok=false com mensagem curta.
- Se Codex não estiver configurado, retornar ok=false com mensagem curta.
- Nunca retornar stacktrace cru para o Cardputer.
- Logar stacktrace no servidor.

Cache:
Como o Cardputer é limitado, cachear por poucos segundos:
- DAG list: 10 segundos.
- DAG detail: 10 segundos.
- DAG runs: 5 segundos.
- Docker containers: 5 segundos.
- Docker images: 30 segundos.
- Playlists: 30 segundos.
- Songs: 30 segundos.
- Status: 5 segundos.
- Codex projects: 60 segundos.

README:
Explicar:
1. Como criar venv.
2. Como instalar requirements.
3. Como configurar .env.
4. Como testar Navidrome.
5. Como testar stream MP3 64 kbps.
6. Como testar Airflow REST.
7. Como testar Airflow CLI fallback.
8. Como testar Docker endpoints.
9. Como configurar permissão do usuário para Docker.
10. Como configurar Codex CLI.
11. Como configurar lista de projetos Codex permitidos.
12. Como configurar systemd.
13. Como proteger a API.
14. Como configurar allowlist de DAGs.
15. Como configurar allowlist de containers.
16. Como habilitar/desabilitar ações perigosas.

Comandos de teste no README:

curl http://raspberry.local:5050/api/status

curl http://raspberry.local:5050/api/navidrome/playlists

curl -L "http://raspberry.local:5050/api/navidrome/stream/SONG_ID?bitrate=64&mono=true&sample_rate=22050" --output test.mp3

curl http://raspberry.local:5050/api/airflow/status

curl http://raspberry.local:5050/api/airflow/dags

curl http://raspberry.local:5050/api/airflow/dags/DAG_ID/runs

curl http://raspberry.local:5050/api/docker/status

curl http://raspberry.local:5050/api/docker/containers

curl http://raspberry.local:5050/api/docker/containers/CONTAINER_ID/logs?lines=30

curl http://raspberry.local:5050/api/codex/status

curl http://raspberry.local:5050/api/codex/projects

curl -X POST http://raspberry.local:5050/api/codex/ask \
  -H "Content-Type: application/json" \
  -d '{"project_id":"cardputer-api","question":"Como rodo esse projeto?","mode":"read_only"}'

MVP esperado:
1. API sobe em http://raspberry.local:5050.
2. /api/status responde.
3. /api/navidrome/playlists lista playlists reais.
4. /api/navidrome/stream/{id} entrega MP3 64 kbps mesmo se o original for FLAC.
5. /api/airflow/status responde.
6. /api/airflow/dags lista DAGs.
7. /api/airflow/dags/{dag_id}/runs lista execuções.
8. /api/airflow/dags/{dag_id}/trigger dispara uma DAG com confirmação.
9. /pause e /unpause funcionam com confirmação.
10. Logs de task retornam linhas curtas.
11. /api/docker/containers lista containers.
12. /api/docker/containers/{id}/logs retorna poucas linhas.
13. start/stop/restart de containers funcionam com confirmação.
14. /api/codex/status detecta Codex.
15. /api/codex/projects lista projetos permitidos.
16. /api/codex/ask recebe pergunta curta e devolve resposta curta.
17. Nenhum output bruto gigante vai para o Cardputer.
18. Nenhuma senha/token é exposta.
19. Nenhum endpoint executa shell arbitrário.
20. Cardputer consegue consumir tudo com JSON pequeno.
```

---

## Ordem recomendada de implementação

```text
1. Raspberry API: /api/status e /api/system/info
2. Firmware Cardputer: Home + Wi-Fi + chamada /api/status
3. UI com M5GFX + M5Canvas
4. Navidrome playlists/songs sem áudio
5. Stream MP3 64 kbps no Raspberry
6. Cardputer tocando uma URL MP3 fixa
7. Cardputer tocando stream do Navidrome
8. Airflow status/lista DAGs
9. Airflow runs/logs
10. Airflow trigger/pause/unpause com confirmação
11. Docker status/lista containers
12. Docker logs/start/stop/restart com confirmação
13. Codex projects/status
14. Codex ask com resposta curta
15. Melhorias visuais e cache
```

## Riscos técnicos

```text
Baixo risco:
- UI visual no Cardputer.
- API Raspberry.
- Airflow via API/CLI.
- Docker via SDK.
- Codex pergunta/resposta curta.

Médio risco:
- Logs grandes em tela pequena.
- Codex CLI com timeout e extração limpa da resposta.

Maior risco:
- Streaming de áudio no Cardputer sem PSRAM.
- Manter áudio + Wi-Fi + UI responsivos ao mesmo tempo.

Mitigação:
- MP3 64 kbps mono 22050 Hz.
- Fallback 48 kbps.
- Não tocar FLAC direto.
- Não mostrar output bruto.
- Usar JSON pequeno.
- Usar cache.
```
