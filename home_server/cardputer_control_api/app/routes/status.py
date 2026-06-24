from fastapi import APIRouter

from app.config import get_settings
from app.models import ApiStatus

router = APIRouter()


@router.get("/status", response_model=ApiStatus)
def status() -> ApiStatus:
    settings = get_settings()
    navidrome_ok = bool(settings.navidrome_username and settings.navidrome_password)
    airflow_ok = settings.airflow_enabled
    docker_ok = settings.docker_enabled
    codex_ok = settings.codex_enabled
    return ApiStatus(
        ok=True,
        navidrome_ok=navidrome_ok,
        airflow_ok=airflow_ok,
        docker_ok=docker_ok,
        codex_ok=codex_ok,
        default_audio_bitrate=settings.default_audio_bitrate,
    )
