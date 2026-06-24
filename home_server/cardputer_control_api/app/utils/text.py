from collections.abc import Iterable


def ellipsize(value: object, limit: int = 80) -> str:
    text = "" if value is None else str(value)
    if len(text) <= limit:
        return text
    return text[: max(0, limit - 3)] + "..."


def tail_lines(text: str, count: int, width: int = 120) -> list[str]:
    lines = text.splitlines()[-count:]
    return [ellipsize(line.strip(), width) for line in lines if line.strip()]


def compact_items(items: Iterable[dict], limit: int = 50) -> list[dict]:
    return list(items)[:limit]

