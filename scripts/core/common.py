from __future__ import annotations

import os
import sys
import unicodedata
from datetime import datetime
from pathlib import Path


class KitError(Exception):
    """利用者にそのまま見せるエラー。"""


def kit_root() -> Path:
    if os.environ.get("ICPC_KIT"):
        return Path(os.environ["ICPC_KIT"])
    return Path(__file__).resolve().parents[2]


def now() -> datetime:
    """現在時刻。テストでは ICPC_KIT_NOW で上書きできる。"""
    override = os.environ.get("ICPC_KIT_NOW")
    if override:
        return datetime.fromisoformat(override)
    return datetime.now().replace(microsecond=0)


def fmt_clock(seconds: float) -> str:
    total = max(0, int(seconds))
    return f"{total // 3600}:{total // 60 % 60:02d}:{total % 60:02d}"


def fmt_minutes(seconds: float) -> str:
    total = max(0, int(seconds)) // 60
    return f"{total // 60}:{total % 60:02d}"


def fmt_seconds(seconds: float) -> str:
    return f"{seconds:g}"


def display_width(text: str) -> int:
    return sum(2 if unicodedata.east_asian_width(ch) in ("W", "F") else 1 for ch in text)


def pad(text: str, width: int) -> str:
    return text + " " * max(0, width - display_width(text))


VERDICT_COLORS = {"AC": "32", "WA": "31", "TLE": "33", "RE": "35", "CE": "36", "JE": "41"}


def color(text: str, code: str) -> str:
    if not sys.stdout.isatty() or os.environ.get("NO_COLOR"):
        return text
    return f"\033[{code}m{text}\033[0m"


def verdict_text(verdict: str) -> str:
    return color(verdict, VERDICT_COLORS.get(verdict, "0"))


def relative_to_cwd(path: Path) -> str:
    try:
        return str(path.resolve().relative_to(Path.cwd().resolve()))
    except ValueError:
        return str(path)
