"""プログラムの実行と時間計測。"""

from __future__ import annotations

import os
import subprocess
import sys
import tempfile
import time
from dataclasses import dataclass
from pathlib import Path
from typing import Optional


# TLE だったときは負荷のゆらぎを疑って、この回数まで実行し直す。
TLE_CONFIRMATION_RUNS = 2


@dataclass(frozen=True)
class RunResult:
    status: str  # "OK" / "TLE" / "RE"
    output: bytes
    stderr: bytes
    elapsed: float
    returncode: int


def _raise_stack_limit() -> None:
    if sys.platform == "darwin":
        return
    try:
        import resource

        _, hard = resource.getrlimit(resource.RLIMIT_STACK)
        resource.setrlimit(resource.RLIMIT_STACK, (hard, hard))
    except (ImportError, ValueError, OSError):
        pass


def run_program(executable: Path, input_path: Path, timeout: float) -> RunResult:
    with input_path.open("rb") as stdin, tempfile.TemporaryFile() as stdout, tempfile.TemporaryFile() as stderr:
        start = time.perf_counter()
        process = subprocess.Popen(
            [str(executable)],
            cwd=str(executable.parent),
            stdin=stdin,
            stdout=stdout,
            stderr=stderr,
            preexec_fn=_raise_stack_limit,
        )
        try:
            returncode = process.wait(timeout=timeout)
        except subprocess.TimeoutExpired:
            process.kill()
            process.wait()
            return RunResult("TLE", b"", b"", time.perf_counter() - start, 124)
        elapsed = time.perf_counter() - start
        stdout.seek(0)
        stderr.seek(0)
        output = stdout.read()
        errors = stderr.read()
    status = "OK" if returncode == 0 else "RE"
    return RunResult(status, output, errors, elapsed, returncode)


def run_with_retry(executable: Path, input_path: Path, timeout: float) -> RunResult:
    result = run_program(executable, input_path, timeout)
    for _ in range(TLE_CONFIRMATION_RUNS - 1):
        if result.status != "TLE":
            break
        result = run_program(executable, input_path, timeout)
    return result


@dataclass(frozen=True)
class InteractiveResult:
    verdict: str  # "AC" / "WA" / "TLE" / "RE"
    elapsed: float
    message: str


def run_interactive(
    executable: Path,
    interactor: Path,
    input_path: Path,
    answer_path: Path,
    timeout: float,
    ac_exit_code: int,
    verbose: bool = False,
) -> InteractiveResult:
    """DOMjudge 形式: interactor <入力> <想定解> <作業用フォルダ>。標準入出力を解答とつなぐ。"""
    env = dict(os.environ)
    if verbose:
        env["INTERACTOR_VERBOSE"] = "1"
    with tempfile.TemporaryDirectory() as feedback:
        start = time.perf_counter()
        solution = subprocess.Popen(
            [str(executable)],
            cwd=str(executable.parent),
            stdin=subprocess.PIPE,
            stdout=subprocess.PIPE,
            stderr=None if verbose else subprocess.DEVNULL,
            preexec_fn=_raise_stack_limit,
        )
        judge = subprocess.Popen(
            [str(interactor), str(input_path), str(answer_path), feedback],
            stdin=solution.stdout,
            stdout=solution.stdin,
            stderr=None if verbose else subprocess.DEVNULL,
            env=env,
        )
        assert solution.stdout is not None and solution.stdin is not None
        solution.stdout.close()
        solution.stdin.close()

        timed_out = False
        try:
            solution_code = solution.wait(timeout=timeout)
        except subprocess.TimeoutExpired:
            timed_out = True
            solution.kill()
            solution_code = solution.wait()
        elapsed = time.perf_counter() - start
        try:
            judge_code = judge.wait(timeout=5)
        except subprocess.TimeoutExpired:
            judge.kill()
            judge_code = judge.wait()

        message = ""
        judge_message = Path(feedback) / "judgemessage.txt"
        if judge_message.is_file():
            message = judge_message.read_text(errors="replace").strip()

    if timed_out:
        return InteractiveResult("TLE", elapsed, message)
    if judge_code != ac_exit_code and judge_code == 43:
        return InteractiveResult("WA", elapsed, message)
    if solution_code != 0:
        return InteractiveResult("RE", elapsed, f"終了コード {solution_code}")
    if judge_code == ac_exit_code:
        return InteractiveResult("AC", elapsed, message)
    return InteractiveResult("WA", elapsed, message or f"インタラクターの終了コード {judge_code}")


def run_checker(
    checker: Path,
    input_path: Path,
    output: bytes,
    answer_path: Path,
    ac_exit_code: int,
) -> "tuple[bool, str]":
    """testlib 形式: checker <入力> <解答の出力> <想定解>。"""
    with tempfile.NamedTemporaryFile(suffix=".out", delete=False) as handle:
        handle.write(output)
        output_path = Path(handle.name)
    try:
        result = subprocess.run(
            [str(checker), str(input_path), str(output_path), str(answer_path)],
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
        )
    finally:
        output_path.unlink()
    message = (result.stdout + result.stderr).decode("utf-8", errors="replace").strip()
    return result.returncode == ac_exit_code, message


def first_line(text: Optional[str], limit: int = 300) -> str:
    if not text:
        return ""
    return text.strip().splitlines()[0][:limit] if text.strip() else ""
