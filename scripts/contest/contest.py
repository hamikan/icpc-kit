"""ct: 残り時間と順位表。ct watch で常に表示する。"""

from __future__ import annotations

import argparse
import sys
import time
from pathlib import Path
from typing import Optional

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from core.common import KitError, now  # noqa: E402
from core.context import WorkspaceContext, workspace_context  # noqa: E402
from core.contest import archived_records, load_record  # noqa: E402
from core.scoreboard import render  # noqa: E402


def build_board(context: WorkspaceContext) -> str:
    record = load_record(context.workspace)
    # 見ている回より前に始めた回だけを数える（archive の中の古い回で ct したときも、何回目と前回がずれないように）
    previous = [past for past in archived_records(context.root, record.contest) if past.start < record.start]
    return render(
        context.preset.title,
        record,
        list(context.preset.problems),
        now(),
        previous[-1] if previous else None,
        len(previous) + 1,
    )


def watch(context: WorkspaceContext, interval: float) -> int:
    try:
        while True:
            board = build_board(context)
            sys.stdout.write("\033[2J\033[H" + board + "\n\n（Ctrl-C で終了）\n")
            sys.stdout.flush()
            time.sleep(interval)
    except KeyboardInterrupt:
        print()
        return 0


def main(argv) -> int:
    parser = argparse.ArgumentParser(
        prog="ct",
        description="残り時間と順位表を表示します。ct watch で1秒ごとに更新し続けます。",
    )
    parser.add_argument("mode", nargs="?", choices=["watch"], help="watch: 表示し続ける")
    parser.add_argument("-n", "--name", default=None, help="大会名（コンテストのフォルダの外から見るとき）")
    args = parser.parse_args(argv)
    try:
        context = workspace_context(Path.cwd(), args.name)
        if args.mode == "watch":
            return watch(context, 1.0)
        print(build_board(context))
        return 0
    except KitError as error:
        print(f"ct: {error}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main(sys.argv[1:]))
