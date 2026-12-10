"""残り時間・成績の表示（st のあとの1行と、ct の順位表）。"""

from __future__ import annotations

from datetime import datetime
from typing import List, Optional

from .common import display_width, fmt_clock, fmt_minutes, pad
from .contest import ProblemStatus, Record, problem_status, totals


def status_line(record: Record, problems: List[str], current: datetime) -> str:
    solved, penalty = totals(record, problems)
    if record.running(current):
        clock = f"残り {fmt_clock(record.remaining(current))}"
    else:
        clock = "コンテスト終了"
    return f"{clock} ｜ {solved}完 ペナルティ {penalty}"


def cell(status: ProblemStatus) -> str:
    if status.solved and status.ac_seconds is not None:
        text = f"AC {fmt_minutes(status.ac_seconds)}"
        if status.rejected:
            text += f" +{status.rejected}"
        return text
    if status.after_ac_seconds is not None:
        text = f"(AC {fmt_minutes(status.after_ac_seconds)})"
        if status.rejected:
            text += f" +{status.rejected}"
        return text
    if status.attempts:
        return f"x +{status.rejected}" if status.rejected else "x"
    return "-"


def render(
    title: str,
    record: Record,
    problems: List[str],
    current: datetime,
    previous: Optional[Record],
    attempt: int,
) -> str:
    lines: List[str] = []
    lines.append(f"{title}（{attempt}回目）")
    elapsed = min(record.elapsed(current), record.minutes * 60)
    if record.running(current):
        lines.append(
            f"経過 {fmt_clock(elapsed)} / {fmt_clock(record.minutes * 60)}"
            f"（残り {fmt_clock(record.remaining(current))}、終了 {record.end:%H:%M}）"
        )
    else:
        lines.append(f"コンテスト終了（{record.start:%m/%d %H:%M} 開始）")
    lines.append("")

    headers = ["問題", "今回"]
    if previous is not None:
        headers.append(f"前回（{previous.start:%m/%d}）")
    rows = []
    for problem in problems:
        row = [problem, cell(problem_status(record, problem))]
        if previous is not None:
            row.append(cell(problem_status(previous, problem)))
        rows.append(row)
    widths = [
        max(display_width(headers[i]), *(display_width(row[i]) for row in rows)) + 2
        for i in range(len(headers))
    ]
    lines.append("".join(pad(text, widths[i]) for i, text in enumerate(headers)).rstrip())
    for row in rows:
        lines.append("".join(pad(text, widths[i]) for i, text in enumerate(row)).rstrip())
    lines.append("")

    solved, penalty = totals(record, problems)
    lines.append(f"今回  {solved}完 ペナルティ {penalty}")
    if previous is not None:
        previous_solved, previous_penalty = totals(previous, problems)
        lines.append(f"前回  {previous_solved}完 ペナルティ {previous_penalty}")
    lines.append("")
    lines.append("AC 1:23 = 開始から1時間23分でAC、+2 = その前の不正解2回、(AC …) = コンテスト後にAC")
    return "\n".join(lines)
