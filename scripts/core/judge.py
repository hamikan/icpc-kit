"""1ケースの判定と、複数ケースをまとめた判定。"""

from __future__ import annotations

import re
from decimal import Decimal
from dataclasses import dataclass
from pathlib import Path
from typing import Callable, List, Optional

from .data import answer_for, input_files
from .preset import ProblemSpec
from .run import run_testlib_checker, run_testlib_interactor, run_with_retry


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


# 数として読むトークン（1_0 のような書き方や nan・inf は数として扱わない）
NUMBER = re.compile(rb"^[+-]?(?:\d+(?:\.\d*)?|\.\d+)(?:[eE][+-]?\d+)?$")


def as_decimal(token: bytes) -> Optional[Decimal]:
    if not NUMBER.match(token):
        return None
    return Decimal(token.decode("ascii"))


def has_digits(token: bytes, digits: int) -> bool:
    """小数点以下がちょうど digits 桁か。"""
    text = token.decode("ascii", errors="replace").lstrip("+-")
    if "." not in text:
        return False
    whole, fraction = text.split(".", 1)
    return whole.isdigit() and fraction.isdigit() and len(fraction) == digits


def same_float(output: bytes, expected: bytes, eps: float, error: str = "either", digits: int = 0) -> bool:
    """誤差つきで比べる。誤差がちょうど eps のときも正解になるよう、10進数で正確に計算する。"""
    got, want = output.split(), expected.split()
    if len(got) != len(want):
        return False
    limit = Decimal(repr(eps))
    for x, y in zip(got, want):
        if digits and b"." in y and NUMBER.match(y) and not has_digits(x, digits):
            return False
        if x == y:
            continue
        wanted = as_decimal(y)
        actual = as_decimal(x)
        if actual is None or wanted is None:
            return False
        diff = abs(actual - wanted)
        absolute_ok = diff <= limit
        relative_ok = diff <= limit * abs(wanted)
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
    judge: Optional[Path],
    timeout: float,
    verbose: bool = False,
) -> CaseResult:
    """1ケースを判定する。judge は checker / interactive のときのキットの判定プログラム。"""
    if spec.judge == "interactive":
        assert judge is not None
        result = run_testlib_interactor(executable, judge, case.input_path, case.answer_path, timeout, verbose)
        return CaseResult(case, result.verdict, result.elapsed, result.message, b"")

    run = run_with_retry(executable, case.input_path, timeout)
    if run.status == "TLE":
        return CaseResult(case, "TLE", run.elapsed, "", run.output)
    if run.status == "RE":
        return CaseResult(case, "RE", run.elapsed, f"終了コード {run.returncode}", run.output)

    if spec.judge == "checker":
        assert judge is not None
        verdict, message = run_testlib_checker(judge, case.input_path, run.output, case.answer_path)
        return CaseResult(case, verdict, run.elapsed, "" if verdict == "AC" else message, run.output)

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
    judge: Optional[Path],
    timeout: float,
    progress: Optional[Callable[[int, int], None]] = None,
) -> JudgeResult:
    """本番のジャッジと同じく、最初に落ちたケースで止める。"""
    max_elapsed = 0.0
    for index, case in enumerate(cases):
        if progress is not None:
            progress(index + 1, len(cases))
        result = judge_case(spec, executable, case, judge, timeout)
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
