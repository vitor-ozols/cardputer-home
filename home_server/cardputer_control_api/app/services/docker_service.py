from fastapi import HTTPException

from app.config import Settings
from app.models import ActionRequest
from app.utils.security import is_allowed, validate_safe_id
from app.utils.text import ellipsize, tail_lines


class DockerService:
    def __init__(self, settings: Settings):
        self.settings = settings
        self._client = None

    def _docker(self):
        if not self.settings.docker_enabled:
            raise HTTPException(503, "Docker desabilitado")
        try:
            import docker

            if self._client is None:
                self._client = docker.from_env(timeout=1)
            return self._client
        except Exception as exc:
            raise HTTPException(503, f"Docker indisponivel: {exc.__class__.__name__}") from exc

    def _container(self, container_id: str):
        validate_safe_id(container_id, "container_id")
        container = self._docker().containers.get(container_id)
        name = container.name
        if not is_allowed(name, self.settings.docker_allowed_containers) and not is_allowed(container.short_id, self.settings.docker_allowed_containers):
            raise HTTPException(403, "Container nao permitido")
        return container

    def status(self) -> dict:
        if not self.settings.docker_enabled:
            return {"ok": False, "docker_ok": False, "mode": self.settings.docker_mode}
        try:
            self._docker().ping()
            return {"ok": True, "docker_ok": True, "mode": "sdk"}
        except HTTPException:
            return {"ok": False, "docker_ok": False, "mode": self.settings.docker_mode}

    def containers(self) -> dict:
        items = []
        for c in self._docker().containers.list(all=True):
            if is_allowed(c.name, self.settings.docker_allowed_containers) or is_allowed(c.short_id, self.settings.docker_allowed_containers):
                items.append({
                    "id": c.short_id,
                    "name": c.name,
                    "image": ellipsize(c.image.tags[0] if c.image.tags else c.image.short_id, 28),
                    "status": c.status,
                    "ports": self._ports(c.attrs.get("NetworkSettings", {}).get("Ports", {})),
                })
        return {"items": items[:80]}

    def detail(self, container_id: str) -> dict:
        c = self._container(container_id)
        attrs = c.attrs
        return {
            "id": c.short_id,
            "name": c.name,
            "image": c.image.tags[0] if c.image.tags else c.image.short_id,
            "status": c.status,
            "created": attrs.get("Created", ""),
            "ports": self._ports(attrs.get("NetworkSettings", {}).get("Ports", {})),
            "restart_policy": attrs.get("HostConfig", {}).get("RestartPolicy", {}).get("Name", ""),
            "mounts": [ellipsize(m.get("Destination", ""), 80) for m in attrs.get("Mounts", [])],
        }

    def logs(self, container_id: str, lines: int) -> dict:
        c = self._container(container_id)
        count = min(lines, self.settings.docker_log_max_lines)
        raw = c.logs(tail=count).decode(errors="replace")
        compact = tail_lines(raw, count, self.settings.log_line_max_chars)
        return {"container_id": c.short_id, "name": c.name, "lines": compact, "truncated": len(compact) >= count}

    def action(self, container_id: str, action: str, request: ActionRequest) -> dict:
        allowed = {
            "start": self.settings.docker_allow_start,
            "stop": self.settings.docker_allow_stop,
            "restart": self.settings.docker_allow_restart,
        }.get(action, False)
        if not allowed or not request.confirm:
            raise HTTPException(403, "Confirmacao exigida")
        c = self._container(container_id)
        getattr(c, action)()
        return {"ok": True, "container_id": c.short_id, "name": c.name, "action": action}

    def images(self) -> dict:
        return {"items": [{
            "id": image.short_id,
            "tags": image.tags[:3],
            "size": image.attrs.get("Size", 0),
        } for image in self._docker().images.list()[:80]]}

    def volumes(self) -> dict:
        return {"items": [{
            "name": volume.name,
            "driver": volume.attrs.get("Driver", ""),
            "mountpoint": ellipsize(volume.attrs.get("Mountpoint", ""), 80),
        } for volume in self._docker().volumes.list()[:80]]}

    def compose_projects(self) -> dict:
        projects: dict[str, dict] = {}
        for c in self._docker().containers.list(all=True):
            project = c.labels.get("com.docker.compose.project")
            if not project:
                continue
            item = projects.setdefault(project, {"name": project, "containers": 0, "running": 0})
            item["containers"] += 1
            if c.status == "running":
                item["running"] += 1
        return {"items": list(projects.values())}

    def _ports(self, ports: dict) -> str:
        chunks = []
        for internal, mappings in ports.items():
            if not mappings:
                continue
            for mapping in mappings:
                chunks.append(f"{mapping.get('HostPort')}:{internal.split('/')[0]}")
        return ",".join(chunks[:3])
