"""残り時間・成績の表示（st のあとの1行と、ct の順位表）。"""

from __future__ import annotations

from datetime import datetime
from typing import List, Optional

from .common import display_width, fmt_clock, fmt_minutes, pad
from .contest import PENALTY_PER_REJECT, ProblemStatus, Record, problem_status


def score_text(record: Record, problems: List[str]) -> str:
    """「5完 390分（AC までの時間 350 ＋ ペナルティ 40）」。合計に不正解の20分も足していると分かるよう、内訳を付ける。"""
    solved = [
        status
        for status in (problem_status(record, problem) for problem in problems)
        if status.solved and status.ac_seconds is not None
    ]
    ac_minutes = sum(status.ac_seconds // 60 for status in solved if status.ac_seconds is not None)
    penalty = sum(PENALTY_PER_REJECT * status.rejected for status in solved)
    return f"{len(solved)}完 {ac_minutes + penalty}分（AC までの時間 {ac_minutes} ＋ ペナルティ {penalty}）"


def status_line(record: Record, problems: List[str], current: datetime) -> str:
    if record.running(current):
        clock = f"残り {fmt_clock(record.remaining(current))}"
    else:
        clock = "コンテスト終了"
    return f"{clock} ｜ {score_text(record, problems)}"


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
) -> str:
    lines: List[str] = []
    lines.append(title)
    elapsed = min(record.elapsed(current), record.minutes * 60)
    if record.running(current):
        lines.append(
            f"経過 {fmt_clock(elapsed)} / {fmt_clock(record.minutes * 60)}"
            f"（残り {fmt_clock(record.remaining(current))}、終了 {record.end:%H:%M}）"
        )
    else:
        lines.append(f"コンテスト終了（{record.start:%m/%d %H:%M} 開始）")
    lines.append("")

    # 「今回」「前回」の見出しは、前回と並べるときだけ出す（最初の回は結果の列が1つなので要らない）
    headers: List[str] = []
    if previous is not None:
        headers = ["問題", "今回", f"前回（{previous.start:%m/%d}）"]
    rows = []
    for problem in problems:
        row = [problem, cell(problem_status(record, problem))]
        if previous is not None:
            row.append(cell(problem_status(previous, problem)))
        rows.append(row)
    table = [headers, *rows] if headers else rows
    widths = [max(display_width(line[i]) for line in table) + 2 for i in range(len(rows[0]))]
    for line in table:
        lines.append("".join(pad(text, widths[i]) for i, text in enumerate(line)).rstrip())
    lines.append("")

    if previous is None:
        lines.append(score_text(record, problems))
    else:
        lines.append(f"今回  {score_text(record, problems)}")
        lines.append(f"前回  {score_text(previous, problems)}")
    return "\n".join(lines)
