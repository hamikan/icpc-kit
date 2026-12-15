"""コンテストの記録（開始時刻・提出）と、ペナルティの計算・アーカイブ。"""

from __future__ import annotations

import json
import shutil
from dataclasses import dataclass, field
from datetime import datetime, timedelta
from pathlib import Path
from typing import List, Optional, Set, Tuple

from .common import KitError


RECORD_DIR = ".contest"
RECORD_FILE = "record.json"
PENALTY_PER_REJECT = 20


@dataclass
class Submission:
    problem: str
    seconds: int  # 開始からの経過秒数
    verdict: str
    after: bool  # コンテスト終了後の提出


@dataclass
class Record:
    contest: str
    start: datetime
    minutes: int
    submissions: List[Submission] = field(default_factory=list)

    @property
    def end(self) -> datetime:
        return self.start + timedelta(minutes=self.minutes)

    def elapsed(self, current: datetime) -> float:
        return (current - self.start).total_seconds()

    def remaining(self, current: datetime) -> float:
        return (self.end - current).total_seconds()

    def running(self, current: datetime) -> bool:
        return current < self.end


@dataclass(frozen=True)
class ProblemStatus:
    problem: str
    solved: bool
    ac_seconds: Optional[int]
    rejected: int
    attempts: int
    after_ac_seconds: Optional[int]

    @property
    def penalty(self) -> int:
        if not self.solved or self.ac_seconds is None:
            return 0
        return self.ac_seconds // 60 + PENALTY_PER_REJECT * self.rejected


def record_path(workspace: Path) -> Path:
    return workspace / RECORD_DIR / RECORD_FILE


def find_workspace(start: Path) -> Optional[Path]:
    path = start.resolve()
    for candidate in [path, *path.parents]:
        if record_path(candidate).is_file():
            return candidate
    return None


def current_problem(workspace: Path, cwd: Path) -> Optional[str]:
    try:
        relative = cwd.resolve().relative_to(workspace.resolve())
    except ValueError:
        return None
    return relative.parts[0] if relative.parts else None


def load_record(workspace: Path) -> Record:
    path = record_path(workspace)
    try:
        data = json.loads(path.read_text(encoding="utf-8"))
        return Record(
            contest=data["contest"],
            start=datetime.fromisoformat(data["start"]),
            minutes=int(data["minutes"]),
            submissions=[Submission(**item) for item in data.get("submissions", [])],
        )
    except (OSError, ValueError, KeyError, TypeError) as exc:
        raise KitError(f"{path} を読めません") from exc


def save_record(workspace: Path, record: Record) -> None:
    path = record_path(workspace)
    path.parent.mkdir(parents=True, exist_ok=True)
    data = {
        "contest": record.contest,
        "start": record.start.isoformat(timespec="seconds"),
        "minutes": record.minutes,
        "submissions": [submission.__dict__ for submission in record.submissions],
    }
    temporary = path.with_suffix(".tmp")
    temporary.write_text(json.dumps(data, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    temporary.replace(path)


def add_submission(workspace: Path, problem: str, verdict: str, current: datetime) -> Tuple[Record, Submission]:
    record = load_record(workspace)
    submission = Submission(
        problem=problem,
        seconds=max(0, int(record.elapsed(current))),
        verdict=verdict,
        after=not record.running(current),
    )
    record.submissions.append(submission)
    save_record(workspace, record)
    return record, submission


def problem_status(record: Record, problem: str) -> ProblemStatus:
    solved = False
    ac_seconds: Optional[int] = None
    rejected = 0
    attempts = 0
    after_ac: Optional[int] = None
    for submission in record.submissions:
        if submission.problem != problem:
            continue
        attempts += 1
        if submission.after:
            if not solved and after_ac is None and submission.verdict == "AC":
                after_ac = submission.seconds
            continue
        if solved:
            continue
        if submission.verdict == "AC":
            solved = True
            ac_seconds = submission.seconds
        elif submission.verdict not in ("CE", "JE"):  # JE は判定プログラムの不具合なのでペナルティにしない
            rejected += 1
    return ProblemStatus(problem, solved, ac_seconds, rejected, attempts, after_ac)


def totals(record: Record, problems: List[str]) -> Tuple[int, int]:
    statuses = [problem_status(record, problem) for problem in problems]
    return sum(status.solved for status in statuses), sum(status.penalty for status in statuses)


def archive_dir(root: Path, contest: str) -> Path:
    return root / "archive" / contest


def archive_workspace(root: Path, workspace: Path, record: Record) -> Path:
    base = archive_dir(root, record.contest)
    base.mkdir(parents=True, exist_ok=True)
    name = record.start.strftime("%Y-%m-%d_%H%M")
    destination = base / name
    suffix = 2
    while destination.exists():
        destination = base / f"{name}-{suffix}"
        suffix += 1
    shutil.move(str(workspace), str(destination))
    return destination


def template_sources(root: Path) -> Set[bytes]:
    """template/ にある main.cpp の中身（どのテンプレートで start したかは記録していないので、全部と比べる）。"""
    return {path.read_bytes() for path in (root / "template").glob("*/main.cpp")}


def untouched_problems(workspace: Path, problems: List[str], templates: Set[bytes]) -> List[str]:
    """main.cpp がテンプレートのまま（一度も書いていない）問題。"""
    untouched: List[str] = []
    for problem in problems:
        source = workspace / problem / "main.cpp"
        if source.is_file() and source.read_bytes() in templates:
            untouched.append(problem)
    return untouched


def archived_records(root: Path, contest: str) -> List[Record]:
    base = archive_dir(root, contest)
    if not base.is_dir():
        return []
    records: List[Record] = []
    for directory in base.iterdir():
        if record_path(directory).is_file():
            try:
                records.append(load_record(directory))
            except KitError:
                continue
    return sorted(records, key=lambda record: record.start)
