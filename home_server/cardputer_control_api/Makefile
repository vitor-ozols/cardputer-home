APP_NAME := cardputer-control-api
PORT ?= 5050
COMPOSE := docker compose
PYTHON := $(if $(wildcard .venv/bin/python),.venv/bin/python,python3)

.PHONY: help init build up down restart logs ps status shell test clean

help:
	@printf "Targets:\n"
	@printf "  make init     cria .env/codex_projects.json se nao existirem\n"
	@printf "  make build    builda a imagem Docker\n"
	@printf "  make up       inicia a API em background\n"
	@printf "  make down     para e remove o container\n"
	@printf "  make restart  reinicia o container\n"
	@printf "  make logs     acompanha logs\n"
	@printf "  make ps       mostra containers do compose\n"
	@printf "  make status   testa /api/status local\n"
	@printf "  make shell    abre shell no container\n"
	@printf "  make test     valida import e sintaxe Python local\n"

init:
	@test -f .env || cp config.example.env .env
	@test -f codex_projects.json || cp codex_projects.example.json codex_projects.json
	@mkdir -p data/codex_logs data/codex_responses
	@printf "Arquivos de config prontos. Edite .env e codex_projects.json antes do make up.\n"

build:
	$(COMPOSE) build

up: init
	$(COMPOSE) up -d --build

down:
	$(COMPOSE) down

restart:
	$(COMPOSE) restart

logs:
	$(COMPOSE) logs -f --tail=120

ps:
	$(COMPOSE) ps

status:
	curl -fsS http://127.0.0.1:$(PORT)/api/status
	@printf "\n"

shell:
	$(COMPOSE) exec $(APP_NAME) /bin/sh

test:
	$(PYTHON) -m compileall app main.py
	$(PYTHON) -c "from main import app; print(app.title)"

clean:
	$(COMPOSE) down --remove-orphans
