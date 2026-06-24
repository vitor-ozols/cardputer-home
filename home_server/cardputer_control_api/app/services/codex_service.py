import json
import shutil
import time
import uuid
from pathlib import Path

from fastapi import HTTPException

from app.config import Settings
from app.models import CodexAskRequest
from app.utils.process import run_command
from app.utils.security import validate_safe_id
from app.utils.text import ellipsize, tail_lines

SECRET_WORDS = {"senha", "password", "token", ".env", "credential", "secret", "api key"}


class CodexService:
    def __init__(self, settings: Settings):
        self.settings = settings

    def status(self) -> dict:
        available = shutil.which(self.settings.codex_cli_path) is not None or Path(self.settings.codex_cli_path).exists()
        return {"ok": self.settings.codex_enabled and available, "enabled": self.settings.codex_enabled, "mode": self.settings.codex_mode, "cli_available": available}

    def projects(self) -> dict:
        return {"items": [{"id": p["id"], "name": p.get("name", p["id"]), "read_only": p.get("read_only", True)} for p in self._projects()]}

    def ask(self, request: CodexAskRequest) -> dict:
        if not self.settings.codex_enabled:
            raise HTTPException(503, "Codex desabilitado")
        project_id = validate_safe_id(request.project_id or self.settings.codex_default_project_id, "project_id")
        question = request.question.strip()
        if len(question) > self.settings.codex_max_question_chars:
            raise HTTPException(400, "Pergunta muito longa")
        if any(word in question.lower() for word in SECRET_WORDS):
            raise HTTPException(400, "Nao posso retornar credenciais ou segredos")
        if request.mode != "read_only" or self.settings.codex_allow_edit:
            mode = "read_only"
        else:
            mode = request.mode
        project = self._project(project_id)
        max_chars = min(request.max_answer_chars or self.settings.codex_max_answer_chars, self.settings.codex_max_answer_chars)
        prompt = (
            "Voce esta respondendo para uma tela pequena de 240x135 em um M5Stack Cardputer. "
            "Responda em portugues, curto e direto. Nao inclua logs extensos nem output completo. "
            f"Liste no maximo 3 arquivos. Responda com no maximo {max_chars} caracteres.\n\n"
            f"Modo: {mode}. Nao edite arquivos. Nao rode comandos destrutivos.\nPergunta: {question}"
        )
        started = time.time()
        result = run_command([self.settings.codex_cli_path, "exec", prompt], cwd=project["path"], timeout=self.settings.codex_timeout_seconds)
        raw = f"{result.stdout}\n{result.stderr}".strip()
        answer, truncated = self._answer(raw, max_chars)
        response_id = time.strftime("%Y%m%d-%H%M%S-") + uuid.uuid4().hex[:6]
        payload = {
            "ok": result.returncode == 0,
            "response_id": response_id,
            "answer": answer or "Sem resposta curta.",
            "files_referenced": self._files(raw),
            "truncated": truncated,
            "raw_log_available": self.settings.codex_store_raw_logs,
            "duration_seconds": int(time.time() - started),
        }
        self._store(response_id, payload, raw)
        return payload

    def last(self) -> dict:
        files = sorted(self.settings.response_path.glob("*.json"))
        if not files:
            return {"ok": False, "message": "Sem respostas"}
        return json.loads(files[-1].read_text())

    def response(self, response_id: str) -> dict:
        validate_safe_id(response_id, "response_id")
        path = self.settings.response_path / f"{response_id}.json"
        if not path.exists():
            raise HTTPException(404, "Resposta nao encontrada")
        return json.loads(path.read_text())

    def _projects(self) -> list[dict]:
        path = Path(self.settings.codex_projects_config)
        if not path.exists():
            return [{
                "id": self.settings.codex_default_project_id,
                "name": "Cardputer Control API",
                "path": str(Path.cwd()),
                "read_only": True,
            }]
        return json.loads(path.read_text()).get("projects", [])

    def _project(self, project_id: str) -> dict:
        for project in self._projects():
            if project.get("id") == project_id:
                path = Path(project["path"]).resolve()
                if not path.exists():
                    raise HTTPException(400, "Projeto Codex sem path valido")
                project["path"] = str(path)
                return project
        raise HTTPException(404, "Projeto Codex nao permitido")

    def _answer(self, raw: str, max_chars: int) -> tuple[str, bool]:
        lines = tail_lines(raw, 12, 160)
        text = "\n".join(lines).strip()
        truncated = len(text) > max_chars
        return ellipsize(text, max_chars), truncated

    def _files(self, raw: str) -> list[str]:
        found = []
        for token in raw.replace("\n", " ").split():
            clean = token.strip("`'\",:;()[]")
            if "/" in clean or "." in clean:
                if len(clean) < 80 and clean not in found:
                    found.append(clean)
            if len(found) == 3:
                break
        return found

    def _store(self, response_id: str, payload: dict, raw: str) -> None:
        self.settings.response_path.mkdir(parents=True, exist_ok=True)
        (self.settings.response_path / f"{response_id}.json").write_text(json.dumps(payload, ensure_ascii=False, indent=2))
        if self.settings.codex_store_raw_logs:
            self.settings.raw_log_path.mkdir(parents=True, exist_ok=True)
            (self.settings.raw_log_path / f"{response_id}.log").write_text(raw)

