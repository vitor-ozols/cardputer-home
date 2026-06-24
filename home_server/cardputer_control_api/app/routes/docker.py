from fastapi import APIRouter, Query

from app.config import get_settings
from app.models import ActionRequest
from app.services.docker_service import DockerService

router = APIRouter()


def service() -> DockerService:
    return DockerService(get_settings())


@router.get("/status")
def status() -> dict:
    return service().status()


@router.get("/containers")
def containers() -> dict:
    return service().containers()


@router.get("/containers/{container_id}")
def container(container_id: str) -> dict:
    return service().detail(container_id)


@router.get("/containers/{container_id}/logs")
def logs(container_id: str, lines: int = Query(default=30, ge=1, le=100)) -> dict:
    return service().logs(container_id, lines)


@router.post("/containers/{container_id}/start")
def start(container_id: str, request: ActionRequest) -> dict:
    return service().action(container_id, "start", request)


@router.post("/containers/{container_id}/stop")
def stop(container_id: str, request: ActionRequest) -> dict:
    return service().action(container_id, "stop", request)


@router.post("/containers/{container_id}/restart")
def restart(container_id: str, request: ActionRequest) -> dict:
    return service().action(container_id, "restart", request)


@router.get("/images")
def images() -> dict:
    return service().images()


@router.get("/volumes")
def volumes() -> dict:
    return service().volumes()


@router.get("/compose/projects")
def compose_projects() -> dict:
    return service().compose_projects()

