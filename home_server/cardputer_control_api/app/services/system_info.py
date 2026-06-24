import socket
import time
from pathlib import Path

import psutil


def _ip_address() -> str:
    try:
        with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as sock:
            sock.settimeout(0.5)
            sock.connect(("8.8.8.8", 80))
            return sock.getsockname()[0]
    except OSError:
        return "127.0.0.1"


def _cpu_temp() -> str:
    thermal = Path("/sys/class/thermal/thermal_zone0/temp")
    try:
        return f"{int(thermal.read_text().strip()) / 1000:.1f} C"
    except (OSError, ValueError):
        return "unknown"


def _uptime() -> str:
    seconds = int(time.time() - psutil.boot_time())
    days, rem = divmod(seconds, 86400)
    hours, rem = divmod(rem, 3600)
    minutes, _ = divmod(rem, 60)
    return f"{days}d {hours:02d}h" if days else f"{hours:02d}h {minutes:02d}m"


def get_system_info() -> dict:
    return {
        "hostname": socket.gethostname(),
        "ip": _ip_address(),
        "cpu_temp": _cpu_temp(),
        "ram_percent": int(psutil.virtual_memory().percent),
        "disk_percent": int(psutil.disk_usage("/").percent),
        "uptime": _uptime(),
    }
