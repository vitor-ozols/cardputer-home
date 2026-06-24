from fastapi import APIRouter

from app.models import SystemInfo
from app.services.system_info import get_system_info

router = APIRouter()


@router.get("/info", response_model=SystemInfo)
def info() -> dict:
    return get_system_info()

