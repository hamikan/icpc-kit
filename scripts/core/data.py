"""data/ に置いたジャッジデータ（zip）の確認・展開・判定プログラムのビルド。"""

from __future__ import annotations

import hashlib
import shutil
import zipfile
from pathlib import Path
from typing import Callable, List, Optional

from .build import HELPER_FLAGS, compile_cpp
from .common import KitError
from .preset import JUDGE_LABELS, Preset


# 「通常」の問題にこれらが入っていたら、設定の書き間違いを疑う。
INTERACTOR_NAMES = ("interactor.cc", "interactor.cpp")
CHECKER_NAMES = ("output_checker.cc", "output_checker.cpp", "checker.cc", "checker.cpp", "output_validator.cc")
EXTRACTED_MARKER = ".sha256"


def data_root(root: Path) -> Path:
    return root / "data"


def zip_path(root: Path, preset: Preset) -> Path:
    return data_root(root) / preset.zip_name


def extract_dir(root: Path, preset: Preset) -> Path:
    return data_root(root) / preset.name


def cases_dir(root: Path, preset: Preset, problem: str) -> Path:
    base = extract_dir(root, preset)
    if preset.zip_root:
        base = base / preset.zip_root
    return base / problem


def helper_path(root: Path, preset: Preset, problem: str) -> Path:
    return extract_dir(root, preset) / ".build" / problem / "judge"


def sha256_of(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as handle:
        for block in iter(lambda: handle.read(1 << 20), b""):
            digest.update(block)
    return digest.hexdigest()


def _safe_extract(archive: zipfile.ZipFile, target: Path) -> None:
    target_resolved = target.resolve()
    for member in archive.infolist():
        destination = (target / member.filename).resolve()
        if destination != target_resolved and target_resolved not in destination.parents:
            raise KitError(f"zip に展開先の外を指すファイルがあります: {member.filename}")
    archive.extractall(target)


def prepare_data(root: Path, preset: Preset, log: Callable[[str], None] = print) -> Path:
    """zip を確認して data/<大会名>/ に展開する（展開済みならそのまま使う）。"""
    archive = zip_path(root, preset)
    if not archive.is_file():
        lines = [f"data/{preset.zip_name} がありません。ジャッジデータの zip をこの名前で置いてください。"]
        if preset.url:
            lines.append(f"  ダウンロード: {preset.url}")
        raise KitError("\n".join(lines))

    digest = sha256_of(archive)
    if preset.sha256 and digest != preset.sha256:
        raise KitError(
            f"data/{preset.zip_name} が contests/{preset.name}.ini のファイルと一致しません（sha256 が違います）。\n"
            f"  設定: {preset.sha256}\n"
            f"  実際: {digest}"
        )

    destination = extract_dir(root, preset)
    marker = destination / EXTRACTED_MARKER
    if marker.is_file() and marker.read_text().strip() == digest:
        return destination

    log("ジャッジデータを展開しています...")
    staging = destination.with_name(destination.name + ".tmp")
    if staging.exists():
        shutil.rmtree(staging)
    staging.mkdir(parents=True)
    try:
        with zipfile.ZipFile(archive) as handle:
            _safe_extract(handle, staging)
    except zipfile.BadZipFile as exc:
        shutil.rmtree(staging)
        raise KitError(f"data/{preset.zip_name} を zip として開けません") from exc
    if destination.exists():
        shutil.rmtree(destination)
    staging.rename(destination)
    marker.write_text(digest + "\n")
    return destination


def validate_data(root: Path, preset: Preset) -> List[str]:
    """設定と zip の中身が食い違っていないか確かめる。判定方法は設定で決め、ここでは間違い探しだけをする。"""
    errors: List[str] = []
    base = extract_dir(root, preset) / preset.zip_root if preset.zip_root else extract_dir(root, preset)
    if not base.is_dir():
        return [f"zip の中に {preset.zip_root}/ がありません（zip_root を確認してください）"]

    for problem, spec in preset.problems.items():
        directory = cases_dir(root, preset, problem)
        shown = f"{preset.zip_root}/{problem}" if preset.zip_root else problem
        if not directory.is_dir():
            errors.append(f"{problem}: zip の中に {shown}/ がありません")
            continue

        inputs = sorted(directory.glob("*.in"))
        if not inputs:
            errors.append(f"{problem}: テストケース（.in）がありません")
        for input_path in inputs:
            if answer_for(input_path) is None:
                errors.append(f"{problem}: {input_path.name} に対応する .ans がありません")
                break

        label = JUDGE_LABELS[spec.judge]
        if spec.program is not None:
            if not (directory / spec.program).is_file():
                errors.append(f"{problem}: 設定では「{label}」ですが、{shown}/{spec.program} がありません")
        else:
            found = [name for name in (*INTERACTOR_NAMES, *CHECKER_NAMES) if (directory / name).is_file()]
            if found:
                errors.append(f"{problem}: 設定では「{label}」ですが、zip に判定プログラム {found[0]} が入っています")

    extra = sorted(
        path.name
        for path in base.iterdir()
        if path.is_dir() and not path.name.startswith(".") and path.name not in preset.problems
    )
    if extra:
        errors.append(f"設定の problems にない問題が zip にあります: {' '.join(extra)}")
    return errors


def answer_for(input_path: Path) -> Optional[Path]:
    for suffix in (".ans", ".out"):
        candidate = input_path.with_suffix(suffix)
        if candidate.is_file():
            return candidate
    return None


def build_helpers(root: Path, preset: Preset, log: Callable[[str], None] = print) -> None:
    for problem, spec in preset.problems.items():
        if spec.program is None:
            continue
        directory = cases_dir(root, preset, problem)
        source = directory / spec.program
        output = helper_path(root, preset, problem)
        if output.is_file() and output.stat().st_mtime >= source.stat().st_mtime:
            continue
        log(f"{problem} の判定プログラム（{spec.program}）をビルドしています...")
        output.parent.mkdir(parents=True, exist_ok=True)
        result = compile_cpp(source, output, [*HELPER_FLAGS, "-I", str(directory)])
        if not result.ok:
            raise KitError(f"{problem} の判定プログラムをビルドできませんでした:\n{result.message}")
