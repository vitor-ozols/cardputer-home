from fastapi import APIRouter

from app.config import get_settings
from app.models import CodexAskRequest
from app.services.codex_service import CodexService

router = APIRouter()


def service() -> CodexService:
    return CodexService(get_settings())


@router.get("/status")
def status() -> dict:
    return service().status()


@router.get("/projects")
def projects() -> dict:
    return service().projects()


@router.post("/ask")
def ask(request: CodexAskRequest) -> dict:
    return service().ask(request)


@router.get("/last")
def last() -> dict:
    return service().last()


@router.get("/responses/{response_id}")
def response(response_id: str) -> dict:
    return service().response(response_id)

