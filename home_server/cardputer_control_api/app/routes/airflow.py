from fastapi import APIRouter, Query

from app.config import get_settings
from app.models import ActionRequest
from app.services.airflow_client import AirflowClient

router = APIRouter()


def client() -> AirflowClient:
    return AirflowClient(get_settings())


@router.get("/status")
def status() -> dict:
    return client().health()


@router.get("/dags")
def dags() -> dict:
    return client().list_dags()


@router.get("/dags/{dag_id}")
def dag(dag_id: str) -> dict:
    return client().get_dag(dag_id)


@router.get("/dags/{dag_id}/runs")
def runs(dag_id: str, limit: int = Query(default=10, ge=1, le=25)) -> dict:
    return client().list_runs(dag_id, limit)


@router.get("/dags/{dag_id}/runs/{run_id}")
def run(dag_id: str, run_id: str) -> dict:
    return client().get_run(dag_id, run_id)


@router.get("/dags/{dag_id}/tasks")
def tasks(dag_id: str) -> dict:
    return client().list_tasks(dag_id)


@router.get("/dags/{dag_id}/runs/{run_id}/tasks")
def run_tasks(dag_id: str, run_id: str) -> dict:
    return client().list_run_tasks(dag_id, run_id)


@router.get("/dags/{dag_id}/runs/{run_id}/tasks/{task_id}/logs")
def task_logs(dag_id: str, run_id: str, task_id: str, lines: int = Query(default=30, ge=1, le=50)) -> dict:
    return client().task_logs(dag_id, run_id, task_id, lines)


@router.post("/dags/{dag_id}/trigger")
def trigger(dag_id: str, request: ActionRequest) -> dict:
    return client().trigger(dag_id, request)


@router.post("/dags/{dag_id}/pause")
def pause(dag_id: str, request: ActionRequest) -> dict:
    return client().set_paused(dag_id, True, request)


@router.post("/dags/{dag_id}/unpause")
def unpause(dag_id: str, request: ActionRequest) -> dict:
    return client().set_paused(dag_id, False, request)


@router.post("/dags/{dag_id}/runs/{run_id}/clear-failed")
def clear_failed(dag_id: str, run_id: str, request: ActionRequest) -> dict:
    return client().disabled_action()


@router.post("/dags/{dag_id}/runs/{run_id}/retry-failed")
def retry_failed(dag_id: str, run_id: str, request: ActionRequest) -> dict:
    return client().disabled_action()

