"""C++ のコンパイル。本番（ICPC 2026 横浜）と同じ -std=gnu++20 -O2 を使う。"""

from __future__ import annotations

import os
import shlex
import subprocess
import sys
from dataclasses import dataclass
from pathlib import Path
from typing import List, Optional, Sequence


SOLUTION_FLAGS = ["-std=gnu++20", "-O2", "-Wall", "-Wextra", "-Wshadow", "-DLOCAL"]
HELPER_FLAGS = ["-std=gnu++20", "-O2"]
CHECKER_C_FLAGS = ["-O2"]
# macOS はスタックが 8MB しかなく、本番なら通る深い再帰でも落ちるため 512MB に広げる。
# Linux では bin/ のコマンドが ulimit -s unlimited で同じことをする。
MAC_STACK_FLAGS = ["-Wl,-stack_size,0x20000000"]


@dataclass(frozen=True)
class CompileResult:
    ok: bool
    message: str


def compiler_command() -> List[str]:
    cxx = os.environ.get("CXX")
    if cxx:
        return shlex.split(cxx)
    return ["g++"]


def c_compiler_command() -> List[str]:
    cc = os.environ.get("CC")
    if cc:
        return shlex.split(cc)
    return ["cc"]


def stack_flags() -> List[str]:
    return list(MAC_STACK_FLAGS) if sys.platform == "darwin" else []


def solution_flags(root: Path) -> List[str]:
    flags = [*SOLUTION_FLAGS, *stack_flags()]
    ac_library = root / "ac-library"
    if ac_library.is_dir():
        flags += ["-I", str(ac_library)]
    return flags


def compile_cpp(
    source: Path,
    output: Path,
    flags: Sequence[str],
    compiler: Optional[List[str]] = None,
) -> CompileResult:
    command = [*(compiler or compiler_command()), *flags, str(source), "-o", str(output)]
    try:
        result = subprocess.run(command, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    except FileNotFoundError:
        return CompileResult(False, f"コンパイラが見つかりません: {command[0]}（source init.sh を実行してください）")
    message = (result.stdout + result.stderr).decode("utf-8", errors="replace")
    if result.returncode != 0:
        return CompileResult(False, message)
    warm_up(output)
    return CompileResult(True, message)


def compile_solution(root: Path, problem_dir: Path) -> CompileResult:
    source = problem_dir / "main.cpp"
    if not source.is_file():
        return CompileResult(False, f"{source} がありません")
    return compile_cpp(source, problem_dir / "a.out", solution_flags(root))


def warm_up(executable: Path) -> None:
    """macOS ではビルド直後の初回起動だけ 0.3 秒ほど遅いので、計測の前に一度起動しておく。"""
    try:
        subprocess.run(
            [str(executable)],
            stdin=subprocess.DEVNULL,
            stdout=subprocess.DEVNULL,
            stderr=subprocess.DEVNULL,
            timeout=1,
        )
    except (subprocess.TimeoutExpired, OSError):
        pass
