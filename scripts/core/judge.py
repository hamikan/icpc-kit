"""1ケースの判定と、複数ケースをまとめた判定。"""

from __future__ import annotations

import math
from dataclasses import dataclass
from pathlib import Path
from typing import Callable, List, Optional, Tuple

from .preset import ProblemSpec
from .run import run_checker, run_interactive, run_with_retry


@dataclass(frozen=True)
class Case:
    name: str
    input_path: Path
    answer_path: Path


@dataclass(frozen=True)
class CaseResult:
    case: Case
    verdict: str  # "AC" / "WA" / "TLE" / "RE"
    elapsed: float
    message: str
    output: bytes


@dataclass(frozen=True)
class JudgeResult:
    verdict: str
    failed: Optional[CaseResult]
    passed: int
    total: int
    max_elapsed: float


def same_exact(output: bytes, expected: bytes) -> bool:
    return output.split() == expected.split()


def same_float(output: bytes, expected: bytes, eps: float) -> bool:
    got, want = output.split(), expected.split()
    if len(got) != len(want):
        return False
    for x, y in zip(got, want):
        if x == y:
            continue
        try:
            fx, fy = float(x), float(y)
        except ValueError:
            return False
        if not math.isfinite(fx):
            return False
        diff = abs(fx - fy)
        if diff <= eps or diff <= eps * abs(fy):
            continue
        return False
    return True


def judge_case(
    spec: ProblemSpec,
    executable: Path,
    case: Case,
    helper: Optional[Path],
    timeout: float,
    verbose: bool = False,
) -> CaseResult:
    if spec.judge == "interactive":
        assert helper is not None
        result = run_interactive(
            executable, helper, case.input_path, case.answer_path, timeout, spec.ac_exit_code, verbose
        )
        return CaseResult(case, result.verdict, result.elapsed, result.message, b"")

    run = run_with_retry(executable, case.input_path, timeout)
    if run.status == "TLE":
        return CaseResult(case, "TLE", run.elapsed, "", run.output)
    if run.status == "RE":
        return CaseResult(case, "RE", run.elapsed, f"終了コード {run.returncode}", run.output)

    if spec.judge == "checker":
        assert helper is not None
        ok, message = run_checker(helper, case.input_path, run.output, case.answer_path, spec.ac_exit_code)
        return CaseResult(case, "AC" if ok else "WA", run.elapsed, "" if ok else message, run.output)

    expected = case.answer_path.read_bytes()
    if spec.judge == "float":
        ok = same_float(run.output, expected, spec.eps)
    else:
        ok = same_exact(run.output, expected)
    return CaseResult(case, "AC" if ok else "WA", run.elapsed, "", run.output)


def judge_all(
    spec: ProblemSpec,
    executable: Path,
    cases: List[Case],
    helper: Optional[Path],
    timeout: float,
    progress: Optional[Callable[[int, int], None]] = None,
) -> JudgeResult:
    """本番のジャッジと同じく、最初に落ちたケースで止める。"""
    max_elapsed = 0.0
    for index, case in enumerate(cases):
        if progress is not None:
            progress(index + 1, len(cases))
        result = judge_case(spec, executable, case, helper, timeout)
        max_elapsed = max(max_elapsed, result.elapsed)
        if result.verdict != "AC":
            return JudgeResult(result.verdict, result, index, len(cases), max_elapsed)
    return JudgeResult("AC", None, len(cases), len(cases), max_elapsed)


def collect_cases(directory: Path, input_suffix: str = ".in", answer_suffixes: Tuple[str, ...] = (".ans", ".out")) -> List[Case]:
    cases: List[Case] = []
    for input_path in sorted(directory.glob(f"*{input_suffix}")):
        for suffix in answer_suffixes:
            answer = input_path.with_suffix(suffix)
            if answer.is_file():
                cases.append(Case(input_path.stem, input_path, answer))
                break
    return cases
