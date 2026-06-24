from fastapi import FastAPI
from fastapi.middleware.cors import CORSMiddleware

from app.routes import airflow, codex, docker, navidrome, status, system


app = FastAPI(title="Cardputer Control API", version="0.1.0")

app.add_middleware(
    CORSMiddleware,
    allow_origins=["*"],
    allow_credentials=False,
    allow_methods=["GET", "POST"],
    allow_headers=["*"],
)

app.include_router(status.router, prefix="/api")
app.include_router(system.router, prefix="/api/system")
app.include_router(navidrome.router, prefix="/api/navidrome")
app.include_router(airflow.router, prefix="/api/airflow")
app.include_router(docker.router, prefix="/api/docker")
app.include_router(codex.router, prefix="/api/codex")

