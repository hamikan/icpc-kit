"""t: test/ のサンプルで確かめる（記録はしない）。"""

from __future__ import annotations

import argparse
import sys
from pathlib import Path
from typing import Optional

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from core.build import compile_solution  # noqa: E402
from core.common import KitError, fmt_seconds, kit_root, verdict_text  # noqa: E402
from core.context import problem_context  # noqa: E402
from core.judge import Case, judge_case  # noqa: E402
from core.preset import DEFAULT_TIME_LIMIT, ProblemSpec  # noqa: E402


EXACT_SPEC = ProblemSpec(
    name="",
    title="",
    judge="exact",
    time_limit=DEFAULT_TIME_LIMIT,
    eps=0.0,
    error="either",
    program=None,
    ac_exit_code=0,
    checker_args=(),
    checker_stdin=False,
    checker_accept="",
    cases="",
    inputs="*.in",
    answer="",
)


def collect_samples(test_dir: Path, interactive: bool):
    samples = []
    for input_path in sorted(test_dir.glob("*.in")):
        output_path = input_path.with_suffix(".out")
        has_output = output_path.is_file() and output_path.stat().st_size > 0
        if input_path.stat().st_size == 0 and not has_output:
            continue  # テンプレートの空ファイル
        if interactive:
            samples.append(Case(input_path.stem, input_path, output_path if has_output else input_path))
        elif output_path.is_file():
            samples.append(Case(input_path.stem, input_path, output_path))
    return samples


def show_block(label: str, data: bytes) -> None:
    print(f"--- {label} ---")
    text = data.decode("utf-8", errors="replace").rstrip()
    print(text[:2000] if text else "（空）")


def sample_test(timeout_override: float) -> int:
    cwd = Path.cwd()
    spec = EXACT_SPEC
    helper: Optional[Path] = None
    root = kit_root()
    try:
        context = problem_context(cwd)
        spec, helper, root = context.spec, context.helper, context.workspace.root
    except KitError:
        pass  # コンテストのフォルダの外では、空白区切りの完全一致で比べる
    timeout = timeout_override if timeout_override > 0 else spec.time_limit

    samples = collect_samples(cwd / "test", spec.judge == "interactive")
    if not samples:
        print("test/ にサンプルがありません。test/sample-1.in と test/sample-1.out に貼ってください。")
        return 1

    compiled = compile_solution(root, cwd)
    if not compiled.ok:
        print(compiled.message.rstrip())
        print(verdict_text("CE"))
        return 1

    passed = 0
    for case in samples:
        result = judge_case(spec, cwd / "a.out", case, helper, timeout)
        print(f"{case.name}: {verdict_text(result.verdict)}  ({result.elapsed:.2f} 秒)")
        if result.verdict == "AC":
            passed += 1
            continue
        if result.message:
            print(f"  {result.message[:300]}")
        if result.verdict == "WA" and spec.judge in ("exact", "float"):
            show_block("入力", case.input_path.read_bytes())
            show_block("期待する出力", case.answer_path.read_bytes())
            show_block("あなたの出力", result.output)
    summary = f"{passed} / {len(samples)} AC"
    if timeout_override > 0 or spec is not EXACT_SPEC:
        summary += f"（制限 {fmt_seconds(timeout)} 秒）"
    print(summary)
    return 0 if passed == len(samples) else 1


def main(argv) -> int:
    parser = argparse.ArgumentParser(
        prog="t",
        description="test/ のサンプル（sample-1.in / sample-1.out …）で確かめます。記録はしません。",
    )
    parser.add_argument("-t", "--timeout", type=float, default=0.0, help="時間制限（秒）")
    args = parser.parse_args(argv)
    try:
        return sample_test(args.timeout)
    except KitError as error:
        print(f"t: {error}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main(sys.argv[1:]))
