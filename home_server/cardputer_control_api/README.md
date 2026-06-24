# Cardputer Control API

API local para o M5Stack Cardputer ADV. Ela esconde credenciais do Navidrome, Airflow, Docker e Codex, entrega JSON pequeno e exige confirmação para ações mutáveis.

## Instalação

```bash
python3 -m venv .venv
. .venv/bin/activate
pip install -r requirements.txt
cp config.example.env .env
cp codex_projects.example.json codex_projects.json
```

Instale também `ffmpeg` no Raspberry para transcoding de áudio.

## Rodar

```bash
uvicorn main:app --host 0.0.0.0 --port 5050
```

## Rodar com Docker no Raspberry

```bash
make init
make up
make status
```

Documentacao completa: [RASPBERRY_DEPLOY.md](RASPBERRY_DEPLOY.md).

Teste:

```bash
curl http://raspberry.local:5050/api/status
curl http://raspberry.local:5050/api/system/info
curl http://raspberry.local:5050/api/navidrome/playlists
curl -L "http://raspberry.local:5050/api/navidrome/stream/SONG_ID?bitrate=64&mono=true&sample_rate=22050" --output test.mp3
curl http://raspberry.local:5050/api/airflow/status
curl http://raspberry.local:5050/api/airflow/dags
curl http://raspberry.local:5050/api/docker/status
curl http://raspberry.local:5050/api/docker/containers
curl http://raspberry.local:5050/api/codex/status
curl http://raspberry.local:5050/api/codex/projects
```

Pergunta curta ao Codex:

```bash
curl -X POST http://raspberry.local:5050/api/codex/ask \
  -H "Content-Type: application/json" \
  -d '{"project_id":"cardputer-api","question":"Como rodo esse projeto?","mode":"read_only"}'
```

## Segurança

- Não exponha essa API na internet.
- Não coloque senhas no firmware do Cardputer.
- Use `AIRFLOW_ALLOWED_DAGS` e `DOCKER_ALLOWED_CONTAINERS` em produção.
- Ações de Airflow e Docker exigem `{"confirm": true}`.
- `clear-failed`, `retry-failed`, `remove`, `prune` e download de log bruto ficam bloqueados no MVP.
- O endpoint Codex recusa perguntas sobre senhas, tokens, `.env` e credenciais.

## Airflow 3

A API detecta Airflow 3 automaticamente e troca para `/api/v2`. Configure:

```env
AIRFLOW_BASE_URL=http://raspberry-more:8080
AIRFLOW_VERSION_MODE=auto
AIRFLOW_AUTH_MODE=auto
AIRFLOW_USERNAME=seu_usuario
AIRFLOW_PASSWORD=sua_senha
```

O endpoint público de health funciona sem autenticação, mas DAGs/runs/tasks exigem JWT gerado via `/auth/token`.

## Docker

O usuário do serviço precisa acessar o socket Docker. No Raspberry, normalmente:

```bash
sudo usermod -aG docker pi
```

Depois faça logout/login ou reinicie o serviço.

## systemd

Ajuste caminhos e usuário em `systemd/cardputer-control-api.service`, depois:

```bash
sudo cp systemd/cardputer-control-api.service /etc/systemd/system/
sudo systemctl daemon-reload
sudo systemctl enable --now cardputer-control-api
```
