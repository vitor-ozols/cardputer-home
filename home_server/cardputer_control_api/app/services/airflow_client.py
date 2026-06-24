import json
import time

import httpx
from fastapi import HTTPException

from app.config import Settings
from app.models import ActionRequest
from app.utils.process import run_command
from app.utils.security import is_allowed, validate_safe_id
from app.utils.text import tail_lines


class AirflowClient:
    _api_version: str | None = None
    _jwt_token: str | None = None
    _jwt_expires_at: float = 0

    def __init__(self, settings: Settings):
        self.settings = settings

    def _check_dag(self, dag_id: str) -> str:
        validate_safe_id(dag_id, "dag_id")
        if not is_allowed(dag_id, self.settings.airflow_allowed_dags):
            raise HTTPException(403, "DAG nao permitida")
        return dag_id

    def _auth(self):
        if self.settings.airflow_username or self.settings.airflow_password:
            return (self.settings.airflow_username, self.settings.airflow_password)
        return None

    def _headers(self) -> dict[str, str]:
        if self._use_jwt():
            return {"Authorization": f"Bearer {self._token()}"}
        return {}

    def _use_jwt(self) -> bool:
        return (
            self.settings.airflow_auth_mode in {"auto", "jwt", "bearer"}
            and bool(self.settings.airflow_username and self.settings.airflow_password)
            and self._version() == "v2"
        )

    def _token(self) -> str:
        now = time.time()
        if self.__class__._jwt_token and self.__class__._jwt_expires_at > now:
            return self.__class__._jwt_token
        url = f"{self.settings.airflow_base_url.rstrip('/')}/auth/token"
        try:
            response = httpx.post(
                url,
                data={
                    "grant_type": "password",
                    "username": self.settings.airflow_username,
                    "password": self.settings.airflow_password,
                    "scope": "",
                    "client_id": "",
                    "client_secret": "",
                },
                timeout=10,
            )
            response.raise_for_status()
            token = response.json().get("access_token")
            if not token:
                raise HTTPException(502, "Airflow nao retornou token")
            self.__class__._jwt_token = token
            self.__class__._jwt_expires_at = now + self.settings.airflow_jwt_token_cache_seconds
            return token
        except httpx.HTTPError as exc:
            raise HTTPException(401, f"Falha auth Airflow: {exc.__class__.__name__}") from exc

    def _version(self) -> str:
        if self.settings.airflow_version_mode in {"v1", "v2"}:
            return self.settings.airflow_version_mode
        if self.__class__._api_version:
            return self.__class__._api_version
        base = self.settings.airflow_base_url.rstrip("/")
        try:
            response = httpx.get(f"{base}/api/v2/monitor/health", timeout=1.5)
            if response.status_code == 200:
                self.__class__._api_version = "v2"
                return "v2"
        except httpx.HTTPError:
            pass
        self.__class__._api_version = "v1"
        return "v1"

    def _path(self, path: str) -> str:
        return f"api/{self._version()}/{path.lstrip('/')}"

    def _request(self, method: str, path: str, **kwargs) -> dict:
        if not self.settings.airflow_enabled:
            raise HTTPException(503, "Airflow desabilitado")
        url = f"{self.settings.airflow_base_url.rstrip('/')}/{self._path(path)}"
        try:
            auth = None if self._use_jwt() else self._auth()
            headers = kwargs.pop("headers", {})
            headers.update(self._headers())
            response = httpx.request(method, url, auth=auth, headers=headers, timeout=12, **kwargs)
            response.raise_for_status()
            return response.json() if response.content else {}
        except httpx.HTTPStatusError as exc:
            status = exc.response.status_code
            if status in {401, 403}:
                raise HTTPException(status, "Airflow exige credenciais validas") from exc
            raise HTTPException(502, f"Airflow REST falhou: HTTP {status}") from exc
        except httpx.HTTPError as exc:
            raise HTTPException(502, f"Airflow REST falhou: {exc.__class__.__name__}") from exc

    def health(self) -> dict:
        if not self.settings.airflow_enabled:
            return {"ok": False, "mode": self.settings.airflow_mode}
        try:
            version = self._version()
            health_path = "monitor/health" if version == "v2" else "health"
            url = f"{self.settings.airflow_base_url.rstrip('/')}/api/{version}/{health_path}"
            response = httpx.get(url, auth=self._auth(), timeout=1.5)
            response.raise_for_status()
            data = response.json()
            return {"ok": True, "mode": "rest", "version": version, "metadatabase": data.get("metadatabase", {}).get("status", "unknown")}
        except (httpx.HTTPError, ValueError):
            return {"ok": False, "mode": self.settings.airflow_mode, "version": "unknown"}

    def list_dags(self) -> dict:
        data = self._request("GET", "dags", params={"limit": 50, "only_active": "true"})
        items = []
        for dag in data.get("dags", []):
            dag_id = dag.get("dag_id", "")
            if is_allowed(dag_id, self.settings.airflow_allowed_dags):
                items.append({
                    "dag_id": dag_id,
                    "is_paused": dag.get("is_paused", False),
                    "last_run_state": "",
                    "last_run_date": "",
                    "next_run_date": dag.get("next_dagrun") or dag.get("next_dagrun_logical_date") or "",
                })
        return {"items": items}

    def get_dag(self, dag_id: str) -> dict:
        dag_id = self._check_dag(dag_id)
        dag = self._request("GET", f"dags/{dag_id}")
        return {
            "dag_id": dag.get("dag_id", dag_id),
            "is_paused": dag.get("is_paused", False),
            "schedule": str(dag.get("timetable_description") or dag.get("schedule_interval") or ""),
            "description": dag.get("description") or "",
            "last_run_state": "",
            "last_run_date": "",
            "next_run_date": dag.get("next_dagrun") or dag.get("next_dagrun_logical_date") or "",
        }

    def list_runs(self, dag_id: str, limit: int = 10) -> dict:
        dag_id = self._check_dag(dag_id)
        data = self._request("GET", f"dags/{dag_id}/dagRuns", params={"limit": min(limit, 25), "order_by": "-logical_date"})
        return {"dag_id": dag_id, "items": [self._run_summary(run) for run in data.get("dag_runs", [])]}

    def get_run(self, dag_id: str, run_id: str) -> dict:
        dag_id = self._check_dag(dag_id)
        validate_safe_id(run_id, "run_id")
        run = self._request("GET", f"dags/{dag_id}/dagRuns/{run_id}")
        tasks = self.list_run_tasks(dag_id, run_id).get("items", [])
        summary = {}
        for task in tasks:
            summary[task.get("state") or "none"] = summary.get(task.get("state") or "none", 0) + 1
        out = self._run_summary(run)
        out["tasks_summary"] = summary
        return out

    def list_tasks(self, dag_id: str) -> dict:
        dag_id = self._check_dag(dag_id)
        data = self._request("GET", f"dags/{dag_id}/tasks")
        return {"items": [{"task_id": item.get("task_id", "")} for item in data.get("tasks", [])]}

    def list_run_tasks(self, dag_id: str, run_id: str) -> dict:
        dag_id = self._check_dag(dag_id)
        validate_safe_id(run_id, "run_id")
        data = self._request("GET", f"dags/{dag_id}/dagRuns/{run_id}/taskInstances")
        return {"items": [{
            "task_id": item.get("task_id", ""),
            "state": item.get("state", ""),
            "try_number": item.get("try_number", 0),
            "start_date": item.get("start_date", ""),
            "end_date": item.get("end_date", ""),
        } for item in data.get("task_instances", [])]}

    def task_logs(self, dag_id: str, run_id: str, task_id: str, lines: int = 30) -> dict:
        dag_id = self._check_dag(dag_id)
        validate_safe_id(run_id, "run_id")
        validate_safe_id(task_id, "task_id")
        try:
            data = self._request("GET", f"dags/{dag_id}/dagRuns/{run_id}/taskInstances/{task_id}/logs/1")
            if isinstance(data, dict) and "content" in data:
                content = data.get("content") or []
                text = "\n".join(content) if isinstance(content, list) else str(content)
            else:
                text = data if isinstance(data, str) else json.dumps(data)
        except HTTPException as exc:
            text = exc.detail
        return {"dag_id": dag_id, "run_id": run_id, "task_id": task_id, "lines": tail_lines(text, min(lines, 50))}

    def trigger(self, dag_id: str, request: ActionRequest) -> dict:
        if not self.settings.airflow_allow_trigger or not request.confirm:
            raise HTTPException(403, "Confirmacao exigida")
        dag_id = self._check_dag(dag_id)
        body = {"conf": request.conf or {}}
        if self._version() == "v2":
            body["logical_date"] = None
        data = self._request("POST", f"dags/{dag_id}/dagRuns", json=body)
        return {"ok": True, "dag_id": dag_id, "run_id": data.get("dag_run_id") or data.get("dag_run_id", "")}

    def set_paused(self, dag_id: str, paused: bool, request: ActionRequest) -> dict:
        allowed = self.settings.airflow_allow_pause if paused else self.settings.airflow_allow_unpause
        if not allowed or not request.confirm:
            raise HTTPException(403, "Confirmacao exigida")
        dag_id = self._check_dag(dag_id)
        self._request("PATCH", f"dags/{dag_id}", json={"is_paused": paused})
        return {"ok": True, "dag_id": dag_id, "is_paused": paused}

    def disabled_action(self) -> dict:
        raise HTTPException(403, "Acao desabilitada no MVP")

    def _run_summary(self, run: dict) -> dict:
        return {
            "dag_id": run.get("dag_id", ""),
            "run_id": run.get("dag_run_id", ""),
            "state": run.get("state", ""),
            "logical_date": run.get("logical_date", ""),
            "start_date": run.get("start_date", ""),
            "end_date": run.get("end_date", ""),
            "duration_seconds": None,
        }
