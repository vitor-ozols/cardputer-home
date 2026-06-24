# Deploy no Raspberry Pi

Este guia sobe a `cardputer-control-api` em Docker na porta `5050`.

## Requisitos

- Raspberry Pi com Docker e Docker Compose plugin.
- `git`.
- Acesso local aos serviços que voce quer controlar: Navidrome, Airflow e Docker.
- `ffmpeg` fica dentro da imagem Docker.

Instale Docker se necessario:

```bash
curl -fsSL https://get.docker.com | sh
sudo usermod -aG docker $USER
```

Depois faca logout/login ou reinicie o Raspberry.

## Configurar

```bash
git clone git@github.com:vitor-ozols/cardputer-home.git
cd cardputer-home/home_server/cardputer_control_api
make init
```

Edite `.env`:

```env
API_HOST=0.0.0.0
API_PORT=5050
NAVIDROME_BASE_URL=http://host.docker.internal:4533
AIRFLOW_BASE_URL=http://host.docker.internal:8080
AIRFLOW_VERSION_MODE=auto
AIRFLOW_AUTH_MODE=auto
DOCKER_ALLOWED_CONTAINERS=*
AIRFLOW_ALLOWED_DAGS=*
```

No Linux, `host.docker.internal` pode nao existir por padrao. Se os servicos rodam no proprio Raspberry, use o IP LAN do Raspberry, por exemplo `http://192.168.1.50:4533`.

Edite `codex_projects.json` para listar somente os projetos que o Cardputer pode consultar.

## Iniciar

```bash
make up
make status
```

Ver logs:

```bash
make logs
```

Parar:

```bash
make down
```

## Testes rapidos

```bash
curl http://raspberry.local:5050/api/status
curl http://raspberry.local:5050/api/system/info
curl http://raspberry.local:5050/api/docker/containers
curl http://raspberry.local:5050/api/navidrome/playlists
```

Teste de stream MP3:

```bash
curl -L "http://raspberry.local:5050/api/navidrome/stream/SONG_ID?bitrate=64&mono=true&sample_rate=22050" --output test.mp3
```

## Docker socket

O compose monta `/var/run/docker.sock` para a API listar containers e executar `start`, `stop` e `restart` com `confirm=true`.

Restrinja em producao:

```env
DOCKER_ALLOWED_CONTAINERS=navidrome,airflow-webserver,airflow-scheduler
DOCKER_ALLOW_START=true
DOCKER_ALLOW_STOP=true
DOCKER_ALLOW_RESTART=true
```

## Airflow

Use allowlist em producao:

```env
AIRFLOW_BASE_URL=http://raspberry-more:8080
AIRFLOW_VERSION_MODE=auto
AIRFLOW_AUTH_MODE=auto
AIRFLOW_USERNAME=seu_usuario
AIRFLOW_PASSWORD=sua_senha
AIRFLOW_ALLOWED_DAGS=etl_meli_orders,ga4_daily
AIRFLOW_ALLOW_TRIGGER=true
AIRFLOW_ALLOW_PAUSE=true
AIRFLOW_ALLOW_UNPAUSE=true
AIRFLOW_ALLOW_CLEAR_FAILED=false
AIRFLOW_ALLOW_RETRY_FAILED=false
```

As acoes mutaveis exigem body com confirmacao:

```bash
curl -X POST http://raspberry.local:5050/api/airflow/dags/DAG_ID/trigger \
  -H "Content-Type: application/json" \
  -d '{"confirm":true,"conf":{}}'
```

## Codex

Por padrao a imagem nao instala o Codex CLI. Para usar Codex dentro do container, instale ou monte um binario compatível e ajuste:

```env
CODEX_ENABLED=true
CODEX_CLI_PATH=/usr/local/bin/codex
CODEX_PROJECTS_CONFIG=/app/codex_projects.json
```

Se nao for usar Codex no Raspberry, deixe:

```env
CODEX_ENABLED=false
```

## Atualizar

```bash
git pull
cd home_server/cardputer_control_api
make up
```
