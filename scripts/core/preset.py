"""contests/<大会名>.ini（年ごとの設定ファイル）を読む。"""

from __future__ import annotations

import configparser
from dataclasses import dataclass
from pathlib import Path, PurePosixPath
from typing import Dict, List, Optional, Tuple

from .common import KitError


JUDGE_TYPES = ("exact", "float", "checker", "interactive")
JUDGE_LABELS = {
    "exact": "通常",
    "float": "小数",
    "checker": "チェッカー",
    "interactive": "インタラクティブ",
}
ERROR_MODES = ("either", "absolute", "relative")
ERROR_LABELS = {"either": "絶対/相対誤差", "absolute": "絶対誤差", "relative": "相対誤差"}
PROGRAM_KEYS = {"checker": "checker", "interactive": "interactor"}
DEFAULT_AC_EXIT_CODES = {"checker": 0, "interactive": 42}
CHECKER_ARG_TOKENS = ("{in}", "{out}", "{ans}", "{feedback}")
DEFAULT_CHECKER_ARGS = "{in} {out} {ans}"
DEFAULT_TIME_LIMIT = 2.0
DEFAULT_EPS = 1e-6
DEFAULT_MINUTES = 300
DEFAULT_CASES = "{problem}"
DEFAULT_INPUTS = "*.in"


@dataclass(frozen=True)
class ProblemSpec:
    name: str
    title: str
    judge: str
    time_limit: float
    eps: float
    error: str  # either / absolute / relative（judge = float のとき）
    program: Optional[str]  # チェッカーまたはインタラクターのソースファイル名
    ac_exit_code: int
    checker_args: Tuple[str, ...]
    checker_stdin: bool  # True なら解答の出力をチェッカーの標準入力に流す
    cases: str  # テストケースが入っているフォルダ（展開先からの相対パス）
    inputs: str  # 入力ファイルの glob パターン


@dataclass(frozen=True)
class Preset:
    name: str
    title: str
    directory: str
    minutes: int
    archive: str  # data/ に置くときのおすすめの名前（実際は sha256 で見分ける）
    url: str
    sha256: str
    statement: str
    note: str
    problems: Dict[str, ProblemSpec]


def presets_dir(root: Path) -> Path:
    return root / "contests"


def available_presets(root: Path) -> List[str]:
    directory = presets_dir(root)
    if not directory.is_dir():
        return []
    return sorted(path.stem for path in directory.glob("*.ini"))


def _get(section, key: str, fallback):
    if section is None:
        return fallback
    return section.get(key, fallback)


def _number(value: str, key: str, where: str, kind=float):
    try:
        return kind(value)
    except ValueError as exc:
        raise KitError(f"{where}: {key} = {value} は数値ではありません") from exc


def _relative_path(value: str, key: str, where: str) -> str:
    pure = PurePosixPath(value)
    if pure.is_absolute() or ".." in pure.parts:
        raise KitError(f"{where}: {key} には相対パスを書いてください（.. は使えません）")
    return value


def load_preset(root: Path, name: str) -> Preset:
    path = presets_dir(root) / f"{name}.ini"
    if not path.is_file():
        names = available_presets(root)
        listed = "、".join(names) if names else "（まだありません）"
        raise KitError(f"contests/{name}.ini がありません。使える大会: {listed}")

    parser = configparser.ConfigParser(
        inline_comment_prefixes=(";", "#"),
        interpolation=None,
        default_section="__unused__",
    )
    parser.read(path, encoding="utf-8")
    where = f"contests/{name}.ini"

    if not parser.has_section("contest"):
        raise KitError(f"{where}: [contest] がありません")
    contest = parser["contest"]

    directory = contest.get("directory", "").strip()
    if not directory:
        raise KitError(f"{where}: [contest] に directory（作業フォルダの場所）がありません")
    _relative_path(directory, "directory", where)

    problem_names = contest.get("problems", "").split()
    if not problem_names:
        raise KitError(f"{where}: [contest] に problems（問題の一覧）がありません")
    if len(set(problem_names)) != len(problem_names):
        raise KitError(f"{where}: problems に同じ問題が2回書かれています")

    known_sections = {"contest", "default", *problem_names}
    for section in parser.sections():
        if section not in known_sections:
            raise KitError(f"{where}: [{section}] は problems にない問題です")

    default = parser["default"] if parser.has_section("default") else None
    problems: Dict[str, ProblemSpec] = {}
    for problem in problem_names:
        section = parser[problem] if parser.has_section(problem) else None
        label = f"{where} [{problem}]"

        def value(key: str, fallback: str) -> str:
            return _get(section, key, _get(default, key, fallback)).strip()

        judge = value("judge", "exact")
        if judge not in JUDGE_TYPES:
            raise KitError(f"{label}: judge = {judge} は使えません（{' / '.join(JUDGE_TYPES)}）")

        time_limit = _number(value("time_limit", str(DEFAULT_TIME_LIMIT)), "time_limit", label)
        if time_limit <= 0:
            raise KitError(f"{label}: time_limit は正の数にしてください")

        eps = _number(value("eps", str(DEFAULT_EPS)), "eps", label)
        error = value("error", "either")
        if error not in ERROR_MODES:
            raise KitError(f"{label}: error = {error} は使えません（{' / '.join(ERROR_MODES)}）")

        program: Optional[str] = None
        if judge in PROGRAM_KEYS:
            key = PROGRAM_KEYS[judge]
            program = _get(section, key, "").strip()
            if not program:
                raise KitError(f"{label}: judge = {judge} には {key}（判定プログラムのファイル名）が必要です")

        ac_exit_code = _number(
            _get(section, "ac_exit_code", str(DEFAULT_AC_EXIT_CODES.get(judge, 0))),
            "ac_exit_code",
            label,
            int,
        )

        checker_args = tuple(_get(section, "checker_args", DEFAULT_CHECKER_ARGS).split())
        for token in checker_args:
            if token not in CHECKER_ARG_TOKENS:
                raise KitError(f"{label}: checker_args の {token} は使えません（{' '.join(CHECKER_ARG_TOKENS)}）")
        checker_stdin = _get(section, "checker_stdin", "").strip()
        if checker_stdin not in ("", "out"):
            raise KitError(f"{label}: checker_stdin に書けるのは out だけです")

        cases = _relative_path(value("cases", DEFAULT_CASES).replace("{problem}", problem), "cases", label)
        inputs = value("inputs", DEFAULT_INPUTS).replace("{problem}", problem)

        problems[problem] = ProblemSpec(
            name=problem,
            title=_get(section, "title", "").strip(),
            judge=judge,
            time_limit=time_limit,
            eps=eps,
            error=error,
            program=program,
            ac_exit_code=ac_exit_code,
            checker_args=checker_args,
            checker_stdin=checker_stdin == "out",
            cases=cases,
            inputs=inputs,
        )

    minutes = _number(contest.get("minutes", str(DEFAULT_MINUTES)), "minutes", where, int)
    if minutes <= 0:
        raise KitError(f"{where}: minutes は正の数にしてください")

    return Preset(
        name=name,
        title=contest.get("title", name).strip(),
        directory=directory,
        minutes=minutes,
        archive=contest.get("archive", "").strip(),
        url=contest.get("url", "").strip(),
        sha256=contest.get("sha256", "").strip().lower(),
        statement=contest.get("statement", "").strip(),
        note=contest.get("note", "").strip(),
        problems=problems,
    )


def describe_judge(spec: ProblemSpec) -> str:
    if spec.judge == "exact":
        return ""
    if spec.judge == "float":
        eps = f"{spec.eps:g}".replace("e-0", "e-")
        return f"小数（{ERROR_LABELS[spec.error]} {eps}）"
    return JUDGE_LABELS[spec.judge]
