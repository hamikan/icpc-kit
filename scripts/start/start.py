"""start <大会名>: 設定どおりに作業フォルダを作り、コンテストを開始する。"""

from __future__ import annotations

import argparse
import shutil
import sys
from pathlib import Path
from typing import Optional

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from core.common import KitError, fmt_clock, kit_root, now, pad  # noqa: E402
from core.contest import (  # noqa: E402
    Record,
    archive_workspace,
    load_record,
    record_path,
    save_record,
    template_sources,
    totals,
    untouched_problems,
)
from core.data import build_judges, find_archive, prepare_data, validate_data  # noqa: E402
from core.preset import Preset, available_presets, describe_judge, load_preset  # noqa: E402


def resolve_template(root: Path, template_id: str) -> Path:
    candidate = root / "template" / template_id
    if template_id and "/" not in template_id and (candidate / "main.cpp").is_file():
        return candidate
    default = root / "template" / "default"
    if not (default / "main.cpp").is_file():
        raise KitError("template/default/main.cpp がありません")
    return default


def confirm(message: str) -> bool:
    if not sys.stdin.isatty():
        return False
    try:
        return input(f"{message} [y/N] ").strip().lower() in ("y", "yes")
    except EOFError:
        return False


def previous_record(preset: Preset, workspace: Path, assume_yes: bool) -> Optional[Record]:
    """前回の作業フォルダを確かめる。やり直さないと決めたときは None を返す。"""
    shown = preset.directory
    if not record_path(workspace).is_file():
        raise KitError(
            f"{shown} は start で作ったフォルダではないので、そのままにしています。\n"
            f"  別の場所に移すか削除してから、もう一度 start {preset.name} を実行してください。"
        )
    record = load_record(workspace)
    current = now()
    if record.running(current):
        print(f"{shown} はコンテスト中です（残り {fmt_clock(record.remaining(current))}）。")
        if not assume_yes and not confirm("アーカイブして最初からやり直しますか？"):
            print(f"何もしていません。やり直すときは start {preset.name} -y を実行してください。")
            return None
    return record


def archive_previous(root: Path, preset: Preset, workspace: Path, record: Record) -> None:
    problems = list(preset.problems)
    solved, _ = totals(record, problems)
    untouched = untouched_problems(workspace, problems, template_sources(root))
    destination = archive_workspace(root, workspace, record)
    # main.cpp を書いていない問題はテンプレートの写しなので、archive には残さない
    for problem in untouched:
        shutil.rmtree(destination / problem)
    written = [problem for problem in problems if problem not in untouched]
    print(f"前回（{record.start:%Y-%m-%d %H:%M} 開始、{solved}完）を {destination.relative_to(root)} に移しました")
    print(f"  残したのは main.cpp を書いた問題だけです: {' '.join(written) if written else 'なし'}")


def create_workspace(root: Path, preset: Preset, workspace: Path, template: Path) -> None:
    default_test = root / "template" / "default" / "test"
    test_template = template / "test" if (template / "test").is_dir() else default_test
    workspace.mkdir(parents=True)
    for problem in preset.problems:
        problem_dir = workspace / problem
        problem_dir.mkdir()
        shutil.copy2(template / "main.cpp", problem_dir / "main.cpp")
        if test_template.is_dir():
            shutil.copytree(test_template, problem_dir / "test")
        else:
            (problem_dir / "test").mkdir()


def describe(preset: Preset) -> None:
    for problem, spec in preset.problems.items():
        label = describe_judge(spec)
        print(f"  {problem}  {pad(f'{spec.time_limit:g}秒', 6)}{pad(label, 26)}{spec.title}".rstrip())
    if preset.note:
        print(f"  ※ {preset.note}")


def list_contests(root: Path) -> None:
    names = available_presets(root)
    if not names:
        print("contests/ に設定がありません。")
        return
    print("使える大会（○ = data/ にジャッジデータあり）:")
    for name in names:
        try:
            preset = load_preset(root, name)
        except KitError as error:
            print(f"  ×  {name}  （設定に誤りがあります: {error}）")
            continue
        mark = "○" if find_archive(root, preset) is not None else "-"
        print(f"  {mark}  {pad(name, 16)}{preset.title}")
    print()
    print("始めるには: start <大会名>")
    print("ジャッジデータは、公式サイトからダウンロードした zip / tar.gz を名前を変えずに data/ に入れるだけです。")


def start(name: str, template_id: str, assume_yes: bool) -> int:
    root = kit_root()
    preset = load_preset(root, name)
    workspace = root / preset.directory

    previous: Optional[Record] = None
    if workspace.exists():
        previous = previous_record(preset, workspace, assume_yes)
        if previous is None:
            return 1

    # データの確認を先に済ませ、問題があれば前回のフォルダには触らずに止める。
    prepare_data(root, preset)
    errors = validate_data(root, preset)
    if errors:
        lines = [f"contests/{name}.ini とジャッジデータの中身が合いません。作業フォルダは作っていません。"]
        lines += [f"  - {error}" for error in errors]
        raise KitError("\n".join(lines))
    build_judges(root, preset)

    if previous is not None:
        archive_previous(root, preset, workspace, previous)
    create_workspace(root, preset, workspace, resolve_template(root, template_id))
    record = Record(contest=preset.name, start=now(), minutes=preset.minutes)
    save_record(workspace, record)

    print(f"{preset.directory} を作成しました（{len(preset.problems)}問）")
    describe(preset)
    print()
    print(f"{preset.title} 開始！ 終了は {record.end:%H:%M:%S} です（{fmt_clock(preset.minutes * 60)}）")
    print(f"  cd {preset.directory}")
    return 0


def main(argv) -> int:
    parser = argparse.ArgumentParser(
        prog="start",
        description="contests/<大会名>.ini のとおりに作業フォルダを作り、コンテストを開始します。",
    )
    parser.add_argument("contest", nargs="?", help="大会名（contests/ にある設定ファイルの名前。例: 2026-asia）")
    parser.add_argument("-y", "--yes", action="store_true", help="コンテスト中でも確認せずにやり直す")
    parser.add_argument("-t", "--template", default="default", help="使うテンプレート（template/ の中のフォルダ名）")
    args = parser.parse_args(argv)

    if args.contest is None:
        list_contests(kit_root())
        return 1
    try:
        return start(args.contest, args.template, args.yes)
    except KitError as error:
        print(f"start: {error}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main(sys.argv[1:]))
