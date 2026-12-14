"""1ケースの判定と、複数ケースをまとめた判定。"""

from __future__ import annotations

import math
from dataclasses import dataclass
from pathlib import Path
from typing import Callable, List, Optional

from .data import answer_for, input_files
from .preset import ProblemSpec
from .run import run_checker, run_interactive, run_testlib_checker, run_testlib_interactor, run_with_retry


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


def has_digits(token: bytes, digits: int) -> bool:
    """小数点以下がちょうど digits 桁か。"""
    text = token.decode("ascii", errors="replace").lstrip("+-")
    if "." not in text:
        return False
    whole, fraction = text.split(".", 1)
    return whole.isdigit() and fraction.isdigit() and len(fraction) == digits


def same_float(output: bytes, expected: bytes, eps: float, error: str = "either", digits: int = 0) -> bool:
    got, want = output.split(), expected.split()
    if len(got) != len(want):
        return False
    for x, y in zip(got, want):
        try:
            float(y)
            expected_is_number = b"." in y
        except ValueError:
            expected_is_number = False
        if digits and expected_is_number and not has_digits(x, digits):
            return False
        if x == y:
            continue
        try:
            fx, fy = float(x), float(y)
        except ValueError:
            return False
        if not math.isfinite(fx):
            return False
        diff = abs(fx - fy)
        absolute_ok = diff <= eps
        relative_ok = diff <= eps * abs(fy)
        if error == "absolute" and absolute_ok:
            continue
        if error == "relative" and relative_ok:
            continue
        if error == "either" and (absolute_ok or relative_ok):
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
    if spec.judge == "interactive" and spec.kit_judge:
        assert helper is not None
        result = run_testlib_interactor(executable, helper, case.input_path, case.answer_path, timeout, verbose)
        return CaseResult(case, result.verdict, result.elapsed, result.message, b"")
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

    if spec.judge == "checker" and spec.kit_judge:
        assert helper is not None
        verdict, message = run_testlib_checker(helper, case.input_path, run.output, case.answer_path)
        return CaseResult(case, verdict, run.elapsed, "" if verdict == "AC" else message, run.output)

    if spec.judge == "checker":
        assert helper is not None
        ok, message = run_checker(
            helper,
            case.input_path,
            run.output,
            case.answer_path,
            spec.ac_exit_code,
            spec.checker_args,
            spec.checker_stdin,
            spec.checker_accept,
        )
        return CaseResult(case, "AC" if ok else "WA", run.elapsed, "" if ok else message, run.output)

    expected = case.answer_path.read_bytes()
    if spec.judge == "float":
        ok = same_float(run.output, expected, spec.eps, spec.error, spec.digits)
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


def collect_cases(directory: Path, pattern: str = "*.in", answer_template: str = "") -> List[Case]:
    cases: List[Case] = []
    for input_path in input_files(directory, pattern):
        answer = answer_for(input_path, answer_template)
        if answer is not None:
            name = input_path.stem if input_path.suffix == ".in" else input_path.name
            cases.append(Case(name, input_path, answer))
    return cases


def collect_cases_in(directories: List[Path], pattern: str = "*.in", answer_template: str = "") -> List[Case]:
    """複数のフォルダからケースを集める。フォルダが複数なら、名前の前にフォルダ名を付けて区別する。"""
    if len(directories) == 1:
        return collect_cases(directories[0], pattern, answer_template)
    cases: List[Case] = []
    for directory in directories:
        for case in collect_cases(directory, pattern, answer_template):
            cases.append(Case(f"{directory.name}/{case.name}", case.input_path, case.answer_path))
    return cases
