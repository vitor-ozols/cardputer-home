import re

SAFE_ID_RE = re.compile(r"^[A-Za-z0-9_.:@/+\\-]+$")


def validate_safe_id(value: str, field: str = "id") -> str:
    if not value or len(value) > 300 or not SAFE_ID_RE.match(value):
        raise ValueError(f"{field} invalido")
    return value


def is_allowed(value: str, allowlist: str) -> bool:
    entries = [item.strip() for item in allowlist.split(",") if item.strip()]
    return "*" in entries or value in entries

