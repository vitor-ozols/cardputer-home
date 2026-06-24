from functools import lru_cache
from pathlib import Path

from dotenv import load_dotenv
from pydantic import Field
from pydantic_settings import BaseSettings, SettingsConfigDict

load_dotenv()


class Settings(BaseSettings):
    model_config = SettingsConfigDict(env_file=".env", extra="ignore")

    api_host: str = "0.0.0.0"
    api_port: int = 5050

    navidrome_base_url: str = "http://localhost:4533"
    navidrome_username: str = ""
    navidrome_password: str = ""
    navidrome_salt: str = "cardputer"
    navidrome_api_version: str = "1.16.1"
    navidrome_client_name: str = "cardputer"
    default_audio_bitrate: int = 64
    fallback_audio_bitrate: int = 48
    default_audio_sample_rate: int = 22050
    default_audio_mono: bool = True
    allow_ffmpeg_transcode: bool = True
    ffmpeg_path: str = "/usr/bin/ffmpeg"

    airflow_enabled: bool = True
    airflow_mode: str = "rest"
    airflow_base_url: str = "http://localhost:8080"
    airflow_version_mode: str = "auto"
    airflow_username: str = ""
    airflow_password: str = ""
    airflow_auth_mode: str = "auto"
    airflow_jwt_token_cache_seconds: int = 300
    airflow_cli_path: str = "/usr/local/bin/airflow"
    airflow_allowed_dags: str = "*"
    airflow_allow_trigger: bool = True
    airflow_allow_pause: bool = True
    airflow_allow_unpause: bool = True
    airflow_allow_clear_failed: bool = False
    airflow_allow_retry_failed: bool = False

    docker_enabled: bool = True
    docker_mode: str = "sdk"
    docker_allow_start: bool = True
    docker_allow_stop: bool = True
    docker_allow_restart: bool = True
    docker_allowed_containers: str = "*"
    docker_log_lines_default: int = 30
    docker_log_max_lines: int = 100

    codex_enabled: bool = True
    codex_mode: str = "cli"
    codex_cli_path: str = "/usr/local/bin/codex"
    codex_default_project_id: str = "cardputer-control-api"
    codex_projects_config: str = "./codex_projects.json"
    codex_max_question_chars: int = 500
    codex_max_answer_chars: int = 900
    codex_timeout_seconds: int = 120
    codex_allow_edit: bool = False
    codex_allow_run_commands: bool = False
    codex_store_raw_logs: bool = True
    codex_raw_log_dir: str = "./data/codex_logs"
    codex_response_dir: str = "./data/codex_responses"
    codex_allow_raw_log_download: bool = False

    log_line_max_chars: int = Field(default=120, ge=40, le=500)

    @property
    def raw_log_path(self) -> Path:
        return Path(self.codex_raw_log_dir)

    @property
    def response_path(self) -> Path:
        return Path(self.codex_response_dir)


@lru_cache
def get_settings() -> Settings:
    return Settings()
