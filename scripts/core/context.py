"""今いるフォルダから、どの大会のどの問題かを調べる。"""

from __future__ import annotations

from dataclasses import dataclass
from pathlib import Path
from typing import List, Optional

from .common import KitError, kit_root
from .contest import Record, current_problem, find_workspace, load_record
from .data import build_judge, cases_dir, cases_dirs
from .preset import Preset, ProblemSpec, load_preset


@dataclass(frozen=True)
class WorkspaceContext:
    root: Path
    preset: Preset
    workspace: Path
    record: Record


@dataclass(frozen=True)
class ProblemContext:
    workspace: WorkspaceContext
    problem: str
    spec: ProblemSpec
    problem_dir: Path

    @property
    def data_dir(self) -> Path:
        return cases_dir(self.workspace.root, self.workspace.preset, self.problem)

    @property
    def data_dirs(self) -> List[Path]:
        return cases_dirs(self.workspace.root, self.workspace.preset, self.problem)

    @property
    def judge(self) -> Optional[Path]:
        """キットの判定プログラム（checker / interactive のとき）。ソースが変わっていればビルドし直す。"""
        if not self.spec.uses_program:
            return None
        return build_judge(self.workspace.root, self.workspace.preset, self.problem)


def workspace_context(cwd: Path, contest: Optional[str] = None) -> WorkspaceContext:
    root = kit_root()
    if contest is not None:
        preset = load_preset(root, contest)
        workspace = root / preset.directory
        if find_workspace(workspace) != workspace.resolve():
            raise KitError(f"{preset.directory} がありません。start {contest} で始めてください。")
    else:
        found = find_workspace(cwd)
        if found is None:
            raise KitError("コンテストのフォルダの中で実行してください（start <大会名> で作れます）")
        workspace = found
    record = load_record(workspace)
    preset = load_preset(root, record.contest)
    return WorkspaceContext(root, preset, workspace, record)


def problem_context(cwd: Path) -> ProblemContext:
    context = workspace_context(cwd)
    problem = current_problem(context.workspace, cwd)
    if problem is None or problem not in context.preset.problems:
        problems = " ".join(context.preset.problems)
        raise KitError(f"問題のフォルダ（{problems}）の中で実行してください")
    return ProblemContext(context, problem, context.preset.problems[problem], context.workspace / problem)
