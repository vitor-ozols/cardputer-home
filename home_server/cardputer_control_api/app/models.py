from typing import Any

from pydantic import BaseModel, Field


class ApiStatus(BaseModel):
    ok: bool
    service: str = "cardputer-control-api"
    navidrome_ok: bool = False
    airflow_ok: bool = False
    docker_ok: bool = False
    codex_ok: bool = False
    default_audio_bitrate: int = 64


class SystemInfo(BaseModel):
    hostname: str
    ip: str
    cpu_temp: str
    ram_percent: int
    disk_percent: int
    uptime: str


class ActionRequest(BaseModel):
    confirm: bool = False
    conf: dict[str, Any] | None = None


class CodexAskRequest(BaseModel):
    project_id: str | None = None
    question: str = Field(min_length=1)
    mode: str = "read_only"
    max_answer_chars: int | None = None

