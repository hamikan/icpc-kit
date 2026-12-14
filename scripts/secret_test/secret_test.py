"""st: 本番のテストデータで判定し、提出として記録する。"""

from __future__ import annotations

import argparse
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from core.build import compile_solution  # noqa: E402
from core.common import KitError, fmt_clock, fmt_seconds, now, verdict_text  # noqa: E402
from core.context import ProblemContext, problem_context  # noqa: E402
from core.contest import add_submission  # noqa: E402
from core.judge import collect_cases_in, judge_all, judge_case  # noqa: E402
from core.scoreboard import status_line  # noqa: E402


def progress(index: int, total: int) -> None:
    if sys.stdout.isatty():
        print(f"\r判定中... {index}/{total}", end="", flush=True)


def clear_progress() -> None:
    if sys.stdout.isatty():
        print("\r" + " " * 30 + "\r", end="", flush=True)


def show_text(label: str, data: bytes, limit: int = 2000) -> None:
    print(f"--- {label} ---")
    text = data.decode("utf-8", errors="replace")
    print(text[:limit].rstrip() or "（空）")
    if len(text) > limit:
        print("...（以下省略）")


def run_single_case(context: ProblemContext, case_name: str, timeout: float) -> int:
    cases = collect_cases_in(context.data_dirs, context.spec.inputs, context.spec.answer)
    names = {case_name, case_name.zfill(3), f"{context.problem}{case_name}"}
    wanted = [case for case in cases if case.name in names]
    if not wanted:
        raise KitError(f"{context.problem} にケース {case_name} はありません")
    case = wanted[0]
    result = judge_case(context.spec, context.problem_dir / "a.out", case, context.helper, timeout, verbose=True)
    if context.spec.judge != "interactive":
        show_text("あなたの出力", result.output)
        if context.spec.judge != "checker":
            show_text("想定解", case.answer_path.read_bytes())
    line = f"ケース {case.name}: {verdict_text(result.verdict)}  ({result.elapsed:.2f} 秒)"
    print(line)
    if result.message:
        print(f"  {result.message[:500]}")
    print("（1ケースだけの実行は提出として記録しません）")
    return 0 if result.verdict == "AC" else 1


def secret_test(case_name: str, timeout_override: float) -> int:
    context = problem_context(Path.cwd())
    problem, spec = context.problem, context.spec
    timeout = timeout_override if timeout_override > 0 else spec.time_limit
    workspace = context.workspace

    compiled = compile_solution(workspace.root, context.problem_dir)
    if not compiled.ok:
        print(compiled.message.rstrip())
        if case_name:
            print(f"{problem}: {verdict_text('CE')}")
            return 1
        record, _ = add_submission(workspace.workspace, problem, "CE", now())
        print(f"{problem}: {verdict_text('CE')}（ペナルティなし）")
        print(status_line(record, list(workspace.preset.problems), now()))
        return 1

    if case_name:
        return run_single_case(context, case_name, timeout)

    cases = collect_cases_in(context.data_dirs, spec.inputs, spec.answer)
    if not cases:
        raise KitError(f"{problem} のテストデータが見つかりません（start をやり直してください）")
    result = judge_all(spec, context.problem_dir / "a.out", cases, context.helper, timeout, progress)
    clear_progress()

    current = now()
    record, submission = add_submission(workspace.workspace, problem, result.verdict, current)

    line = f"{problem}: {verdict_text(result.verdict)}"
    if result.failed is not None:
        line += f"  ケース {result.failed.case.name}"
    line += f"  (最大 {result.max_elapsed:.2f} 秒 / 制限 {fmt_seconds(timeout)} 秒)"
    print(line)
    if result.failed is not None and result.failed.message:
        print(f"  {result.failed.message[:300]}")
    if result.failed is not None:
        print(f"  詳しく見る: st -c {result.failed.case.name}")
    if submission.after:
        print(f"（コンテスト後の提出として記録しました：開始から {fmt_clock(submission.seconds)}）")
    print(status_line(record, list(workspace.preset.problems), current))
    return 0 if result.verdict == "AC" else 1


def main(argv) -> int:
    parser = argparse.ArgumentParser(
        prog="st",
        description="本番のテストデータで判定し、提出として記録します。問題のフォルダの中で実行してください。",
    )
    parser.add_argument("-c", "--case", default="", help="このケースだけ実行して出力を表示する（記録しない）。例: st -c 7")
    parser.add_argument("-t", "--timeout", type=float, default=0.0, help="時間制限を一時的に変える（秒）")
    args = parser.parse_args(argv)
    try:
        return secret_test(args.case, args.timeout)
    except KitError as error:
        print(f"st: {error}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main(sys.argv[1:]))
