"""data/ に置いたジャッジデータ（zip / tar.gz）を見つけ、確認・展開し、判定プログラムをビルドする。

data/ に置くファイルの名前は何でもよい。どの大会のデータかは、中身の sha256 で見分ける。
"""

from __future__ import annotations

import hashlib
import json
import shutil
import tarfile
import zipfile
from pathlib import Path, PurePosixPath
from typing import Callable, Dict, List, Optional

from .build import CHECKER_C_FLAGS, HELPER_FLAGS, c_compiler_command, compile_cpp
from .common import KitError
from .preset import JUDGE_LABELS, Preset, ProblemSpec


ARCHIVE_SUFFIXES = (".zip", ".tar.gz", ".tgz", ".tar")
SOURCE_SUFFIXES = (".c", ".cc", ".cpp")
EXTRACTED_MARKER = ".sha256"
DIGEST_CACHE = ".archives.json"
TESTLIB_DIR = Path(__file__).resolve().parents[2] / "third_party" / "testlib"


def data_root(root: Path) -> Path:
    return root / "data"


def extract_dir(root: Path, preset: Preset) -> Path:
    return data_root(root) / preset.name


def cases_dir(root: Path, preset: Preset, problem: str) -> Path:
    return extract_dir(root, preset) / preset.problems[problem].cases


def helper_path(root: Path, preset: Preset, problem: str) -> Path:
    return extract_dir(root, preset) / ".build" / problem / "judge"


def sha256_of(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as handle:
        for block in iter(lambda: handle.read(1 << 20), b""):
            digest.update(block)
    return digest.hexdigest()


def is_archive(path: Path) -> bool:
    return path.is_file() and not path.name.startswith(".") and path.name.lower().endswith(ARCHIVE_SUFFIXES)


def list_archives(root: Path) -> List[Path]:
    directory = data_root(root)
    if not directory.is_dir():
        return []
    return sorted(path for path in directory.iterdir() if is_archive(path))


def archive_digest(root: Path, path: Path) -> str:
    """sha256 を計算する。同じファイル（名前・大きさ・更新時刻が同じ）なら前回の結果を使う。"""
    cache_path = data_root(root) / DIGEST_CACHE
    try:
        cache: Dict[str, Dict] = json.loads(cache_path.read_text(encoding="utf-8"))
    except (OSError, ValueError):
        cache = {}
    stat = path.stat()
    entry = cache.get(path.name)
    if entry and entry.get("size") == stat.st_size and entry.get("mtime_ns") == stat.st_mtime_ns:
        return entry["sha256"]
    digest = sha256_of(path)
    cache[path.name] = {"size": stat.st_size, "mtime_ns": stat.st_mtime_ns, "sha256": digest}
    try:
        cache_path.write_text(json.dumps(cache, indent=2, sort_keys=True) + "\n", encoding="utf-8")
    except OSError:
        pass
    return digest


def find_archive(root: Path, preset: Preset) -> Optional[Path]:
    """data/ の中から、この大会のジャッジデータを探す。"""
    if not preset.sha256:
        named = data_root(root) / preset.archive if preset.archive else None
        return named if named is not None and named.is_file() else None
    archives = list_archives(root)
    preferred = data_root(root) / preset.archive if preset.archive else None
    if preferred is not None and preferred in archives:
        archives.remove(preferred)
        archives.insert(0, preferred)
    for path in archives:
        if archive_digest(root, path) == preset.sha256:
            return path
    return None


def missing_archive_message(root: Path, preset: Preset) -> str:
    lines = [f"data/ に {preset.title} のジャッジデータがありません。"]
    if preset.url:
        lines.append(f"  ダウンロード: {preset.url}")
    if preset.sha256:
        lines.append("  ダウンロードした zip / tar.gz を、名前を変えずにそのまま data/ に入れてください。")
        named = data_root(root) / preset.archive if preset.archive else None
        if named is not None and named.is_file():
            lines.append(f"  （data/{preset.archive} はありますが、中身が公式のファイルと違います）")
    else:
        lines.append(f"  data/{preset.archive} という名前で置いてください。")
    return "\n".join(lines)


def _inside(target: Path, name: str) -> Path:
    pure = PurePosixPath(name)
    if pure.is_absolute() or ".." in pure.parts:
        raise KitError(f"アーカイブに展開先の外を指すファイルがあります: {name}")
    return target.joinpath(*pure.parts)


def _extract_zip(path: Path, target: Path) -> None:
    with zipfile.ZipFile(path) as archive:
        for member in archive.infolist():
            _inside(target, member.filename)
        archive.extractall(target)


def _extract_tar(path: Path, target: Path) -> None:
    with tarfile.open(path) as archive:
        for member in archive.getmembers():
            destination = _inside(target, member.name)
            if member.isdir():
                destination.mkdir(parents=True, exist_ok=True)
            elif member.isfile():
                destination.parent.mkdir(parents=True, exist_ok=True)
                source = archive.extractfile(member)
                assert source is not None
                with source, destination.open("wb") as handle:
                    shutil.copyfileobj(source, handle)
            # リンクや特殊ファイルは展開しない


def _extract(path: Path, target: Path) -> None:
    try:
        if path.name.lower().endswith(".zip"):
            _extract_zip(path, target)
        else:
            _extract_tar(path, target)
    except (zipfile.BadZipFile, tarfile.TarError, EOFError) as exc:
        raise KitError(f"data/{path.name} を展開できません（ファイルが壊れているかもしれません）") from exc


def _extract_nested_zips(target: Path) -> None:
    """2014年のように、問題ごとの zip がさらに入っている場合は、同じ名前のフォルダへ展開する。"""
    for nested in sorted(target.rglob("*.zip")):
        folder = nested.with_suffix("")
        if not folder.exists():
            folder.mkdir()
            _extract(nested, folder)


def prepare_data(root: Path, preset: Preset, log: Callable[[str], None] = print) -> Path:
    """ジャッジデータを見つけて data/<大会名>/ に展開する（展開済みならそのまま使う）。"""
    archive = find_archive(root, preset)
    if archive is None:
        raise KitError(missing_archive_message(root, preset))
    digest = archive_digest(root, archive)

    destination = extract_dir(root, preset)
    marker = destination / EXTRACTED_MARKER
    if marker.is_file() and marker.read_text().strip() == digest:
        return destination

    log(f"ジャッジデータ（data/{archive.name}）を展開しています...")
    staging = destination.with_name(destination.name + ".tmp")
    if staging.exists():
        shutil.rmtree(staging)
    staging.mkdir(parents=True)
    try:
        _extract(archive, staging)
        _extract_nested_zips(staging)
    except KitError:
        shutil.rmtree(staging, ignore_errors=True)
        raise
    if destination.exists():
        shutil.rmtree(destination)
    staging.rename(destination)
    marker.write_text(digest + "\n")
    return destination


def answer_for(input_path: Path) -> Optional[Path]:
    stem = input_path.with_suffix("") if input_path.suffix == ".in" else input_path
    for suffix in (".ans", ".out"):
        candidate = stem.with_name(stem.name + suffix)
        if candidate.is_file():
            return candidate
    return None


def input_files(directory: Path, pattern: str) -> List[Path]:
    """入力ファイルの一覧。想定解（.ans / .out）や判定プログラムなどは除く。"""
    found = []
    for path in sorted(directory.glob(pattern)):
        if not path.is_file() or path.name.startswith("."):
            continue
        if path.suffix in (".ans", ".out") or path.suffix in SOURCE_SUFFIXES or path.suffix in (".h", ".txt", ".md"):
            continue
        found.append(path)
    return found


def validate_data(root: Path, preset: Preset) -> List[str]:
    """設定と zip の中身が食い違っていないか確かめる。判定方法は設定で決め、ここでは間違い探しだけをする。"""
    errors: List[str] = []
    base = extract_dir(root, preset)
    referenced: Dict[Path, set] = {}

    for problem, spec in preset.problems.items():
        directory = base / spec.cases
        if not directory.is_dir():
            errors.append(f"{problem}: zip の中に {spec.cases}/ がありません")
            continue
        inputs = input_files(directory, spec.inputs)
        if not inputs:
            errors.append(f"{problem}: {spec.cases}/ に入力ファイル（{spec.inputs}）がありません")
        for input_path in inputs:
            if answer_for(input_path) is None:
                errors.append(f"{problem}: {input_path.name} に対応する想定解（.ans / .out）がありません")
                break

        programs = referenced.setdefault(directory, set())
        if spec.program is not None:
            programs.add(spec.program)
            if not (directory / spec.program).is_file():
                errors.append(f"{problem}: 設定では「{JUDGE_LABELS[spec.judge]}」ですが、{spec.cases}/{spec.program} がありません")

    # 設定のどの問題も使っていない判定プログラムがあれば、判定方法の書き漏らしを疑う。
    for directory, programs in referenced.items():
        unused = sorted(
            path.name
            for path in directory.iterdir()
            if path.is_file() and path.suffix in SOURCE_SUFFIXES and path.name not in programs
        )
        if unused:
            owners = [p for p, s in preset.problems.items() if base / s.cases == directory]
            errors.append(
                f"{'/'.join(owners)}: zip に判定プログラム {unused[0]} が入っていますが、設定ではどの問題にも使われていません"
            )

    # cases が「<フォルダ>/{problem}」の形なら、設定にない問題が zip にないかも確かめる。
    parents = {PurePosixPath(spec.cases).parent for spec in preset.problems.values()}
    if len(parents) == 1 and all(PurePosixPath(spec.cases).name == p for p, spec in preset.problems.items()):
        parent = base.joinpath(*next(iter(parents)).parts)
        if parent.is_dir():
            extra = sorted(
                path.name
                for path in parent.iterdir()
                if path.is_dir() and not path.name.startswith(".") and path.name not in preset.problems
            )
            if extra:
                errors.append(f"設定の problems にない問題が zip にあります: {' '.join(extra)}")
    return errors


def build_helpers(root: Path, preset: Preset, log: Callable[[str], None] = print) -> None:
    for problem, spec in preset.problems.items():
        if spec.program is None:
            continue
        build_helper(root, preset, problem, spec, log)


def build_helper(root: Path, preset: Preset, problem: str, spec: ProblemSpec, log: Callable[[str], None]) -> None:
    directory = cases_dir(root, preset, problem)
    source = directory / (spec.program or "")
    output = helper_path(root, preset, problem)
    if output.is_file() and output.stat().st_mtime >= source.stat().st_mtime:
        return
    log(f"{problem} の判定プログラム（{spec.program}）をビルドしています...")
    output.parent.mkdir(parents=True, exist_ok=True)
    includes = ["-I", str(directory), "-I", str(TESTLIB_DIR)]
    if source.suffix == ".c":
        result = compile_cpp(source, output, [*CHECKER_C_FLAGS, *includes], compiler=c_compiler_command())
    else:
        result = compile_cpp(source, output, [*HELPER_FLAGS, *includes])
    if not result.ok:
        raise KitError(f"{problem} の判定プログラムをビルドできませんでした:\n{result.message}")
