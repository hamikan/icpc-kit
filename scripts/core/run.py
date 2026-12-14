"""プログラムの実行と時間計測。"""

from __future__ import annotations

import os
import re
import subprocess
import sys
import tempfile
import time
from dataclasses import dataclass
from pathlib import Path
from typing import Optional, Sequence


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
    args: Sequence[str] = ("{in}", "{out}", "{ans}"),
    output_to_stdin: bool = False,
    accept_pattern: str = "",
) -> "tuple[bool, str]":
    """判定プログラムを呼ぶ。引数の並びと、出力を標準入力で渡すかどうかは大会ごとに違うので設定で決める。

    testlib 形式      : checker {in} {out} {ans}                 （AC は 0）
    DOMjudge 形式     : checker {in} {ans} {feedback} < 出力      （AC は 42）
    accept_pattern があれば、終了コードではなく出力がこの正規表現に当てはまるかで判定する
    （古い JAG の Java の判定プログラムは、結果にかかわらず 0 で終わり、結果を画面に出すため）。
    """
    with tempfile.TemporaryDirectory() as feedback:
        output_path = Path(feedback) / "program.out"
        output_path.write_bytes(output)
        values = {"{in}": str(input_path), "{out}": str(output_path), "{ans}": str(answer_path), "{feedback}": feedback}
        command = [str(checker), *(values.get(token, token) for token in args)]
        with output_path.open("rb") as stdin:
            result = subprocess.run(
                command,
                stdin=stdin if output_to_stdin else subprocess.DEVNULL,
                stdout=subprocess.PIPE,
                stderr=subprocess.PIPE,
            )
        message = (result.stdout + result.stderr).decode("utf-8", errors="replace").strip()
        judge_message = Path(feedback) / "judgemessage.txt"
        if judge_message.is_file():
            message = (message + "\n" + judge_message.read_text(errors="replace")).strip()
    if accept_pattern:
        return re.search(accept_pattern, message) is not None, message
    return result.returncode == ac_exit_code, message


def first_line(text: Optional[str], limit: int = 300) -> str:
    if not text:
        return ""
    return text.strip().splitlines()[0][:limit] if text.strip() else ""


# testlib の終了コード: 0 = 正解、1 = 不正解、2 = 出力形式の誤り、3 以上 = 判定プログラム自身の失敗
TESTLIB_WRONG = (1, 2)


def testlib_verdict(code: int) -> str:
    if code == 0:
        return "AC"
    if code in TESTLIB_WRONG:
        return "WA"
    return "JE"


def run_testlib_checker(checker: Path, input_path: Path, output: bytes, answer_path: Path) -> "tuple[str, str]":
    """キットの判定プログラム: checker <入力> <出力> <想定解>。"""
    with tempfile.TemporaryDirectory() as work:
        output_path = Path(work) / "program.out"
        output_path.write_bytes(output)
        result = subprocess.run(
            [str(checker), str(input_path), str(output_path), str(answer_path)],
            stdin=subprocess.DEVNULL,
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
        )
    message = (result.stdout + result.stderr).decode("utf-8", errors="replace").strip()
    return testlib_verdict(result.returncode), message


def run_testlib_interactor(
    executable: Path,
    interactor: Path,
    input_path: Path,
    answer_path: Path,
    timeout: float,
    verbose: bool = False,
) -> InteractiveResult:
    """キットのインタラクター: interactor <入力> <ログ> <想定解>。標準入出力を解答とつなぐ。"""
    with tempfile.TemporaryDirectory() as work:
        log_path = Path(work) / "interaction.log"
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
            [str(interactor), str(input_path), str(log_path), str(answer_path)],
            stdin=solution.stdout,
            stdout=solution.stdin,
            stderr=subprocess.PIPE,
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
            _, judge_err = judge.communicate(timeout=5)
        except subprocess.TimeoutExpired:
            judge.kill()
            _, judge_err = judge.communicate()
        message = (judge_err or b"").decode("utf-8", errors="replace").strip()

    if timed_out:
        return InteractiveResult("TLE", elapsed, message)
    verdict = testlib_verdict(judge.returncode)
    if verdict == "WA":
        return InteractiveResult("WA", elapsed, message)
    if solution_code != 0:
        return InteractiveResult("RE", elapsed, f"終了コード {solution_code}")
    return InteractiveResult(verdict, elapsed, message)
