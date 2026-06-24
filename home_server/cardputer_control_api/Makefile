COMPOSE := docker compose

.PHONY: start stop

start:
	@test -f .env || cp config.example.env .env
	@test -f codex_projects.json || cp codex_projects.example.json codex_projects.json
	@mkdir -p data/codex_logs data/codex_responses
	$(COMPOSE) up -d --build

stop:
	$(COMPOSE) down
