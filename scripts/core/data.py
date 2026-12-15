"""data/ に置いたジャッジデータ（zip / tar.gz）を見つけて確認・展開し、キットの判定プログラムをビルドする。

data/ に置くファイルの名前は何でもよい。どの大会のデータかは、中身の sha256 で見分ける。
ジャッジデータに入っている配布の判定プログラムは使わない。判定はキットの judges/<大会名>/<問題>.cpp で行う。
"""

from __future__ import annotations

import hashlib
import json
import shutil
import tarfile
import zipfile
from pathlib import Path, PurePosixPath
from typing import Callable, Dict, List, Optional

from .build import HELPER_FLAGS, compile_cpp
from .common import KitError
from .preset import Preset, Source


ARCHIVE_SUFFIXES = (".zip", ".tar.gz", ".tgz", ".tar")
NOT_INPUT_SUFFIXES = (".ans", ".out", ".h", ".md", ".pdf", ".jar", ".html", ".htm", ".zip", ".c", ".cc", ".cpp", ".java")
EXTRACTED_MARKER = ".sha256"
DIGEST_CACHE = ".archives.json"
TESTLIB_DIR = Path(__file__).resolve().parents[2] / "third_party" / "testlib"


def data_root(root: Path) -> Path:
    return root / "data"


def extract_dir(root: Path, preset: Preset) -> Path:
    return data_root(root) / preset.name


def cases_dirs(root: Path, preset: Preset, problem: str) -> List[Path]:
    """テストケースのフォルダ。追加配布があると複数になる。"""
    return [extract_dir(root, preset) / part for part in preset.problems[problem].cases.split()]


def cases_dir(root: Path, preset: Preset, problem: str) -> Path:
    return cases_dirs(root, preset, problem)[0]


def judge_source(root: Path, preset: Preset, problem: str) -> Path:
    """キットの判定プログラム（testlib 形式）のソース。"""
    return root / "judges" / preset.name / f"{problem}.cpp"


def judge_binary(root: Path, preset: Preset, problem: str) -> Path:
    """ビルドした判定プログラム。ソースか testlib が変わると名前が変わり、必ず作り直される。"""
    digest = hashlib.sha256()
    for path in (judge_source(root, preset, problem), TESTLIB_DIR / "testlib.h"):
        if path.is_file():
            digest.update(path.read_bytes())
    return extract_dir(root, preset) / ".build" / problem / f"judge-{digest.hexdigest()[:16]}"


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


def find_source(root: Path, source: Source) -> Optional[Path]:
    """data/ の中から、このジャッジデータを探す。"""
    if not source.sha256:
        named = data_root(root) / source.archive if source.archive else None
        return named if named is not None and named.is_file() else None
    archives = list_archives(root)
    preferred = data_root(root) / source.archive if source.archive else None
    if preferred is not None and preferred in archives:
        archives.remove(preferred)
        archives.insert(0, preferred)
    for path in archives:
        if archive_digest(root, path) == source.sha256:
            return path
    return None


def find_archives(root: Path, preset: Preset) -> List[Optional[Path]]:
    return [find_source(root, source) for source in preset.sources]


def find_archive(root: Path, preset: Preset) -> Optional[Path]:
    """この大会のジャッジデータが全部そろっていれば、最初のものを返す。"""
    found = find_archives(root, preset)
    if not found or any(path is None for path in found):
        return None
    return found[0]


def missing_archive_message(root: Path, preset: Preset) -> str:
    found = find_archives(root, preset)
    lines = [f"data/ に {preset.title} のジャッジデータがありません。"]
    for source, path in zip(preset.sources, found):
        if path is not None:
            continue
        if len(preset.sources) > 1:
            lines.append(f"  - {source.archive or source.url}")
        if source.url:
            lines.append(f"  ダウンロード: {source.url}")
        named = data_root(root) / source.archive if source.archive else None
        if source.sha256 and named is not None and named.is_file():
            lines.append(f"  （data/{source.archive} はありますが、中身が公式のファイルと違います）")
    if any(source.sha256 for source in preset.sources):
        lines.append("  ダウンロードした zip / tar.gz を、名前を変えずにそのまま data/ に入れてください。")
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
    if not preset.sources:
        raise KitError(f"contests/{preset.name}.ini に archive / sha256 がありません")
    archives = find_archives(root, preset)
    if any(path is None for path in archives):
        raise KitError(missing_archive_message(root, preset))
    digest = "\n".join(archive_digest(root, path) for path in archives if path is not None)

    destination = extract_dir(root, preset)
    marker = destination / EXTRACTED_MARKER
    if marker.is_file() and marker.read_text().strip() == digest:
        return destination

    names = "、".join(f"data/{path.name}" for path in archives if path is not None)
    log(f"ジャッジデータ（{names}）を展開しています...")
    staging = destination.with_name(destination.name + ".tmp")
    if staging.exists():
        shutil.rmtree(staging)
    staging.mkdir(parents=True)
    try:
        for path in archives:
            assert path is not None
            _extract(path, staging)
        _extract_nested_zips(staging)
    except KitError:
        shutil.rmtree(staging, ignore_errors=True)
        raise
    if destination.exists():
        shutil.rmtree(destination)
    staging.rename(destination)
    marker.write_text(digest + "\n")
    return destination


def answer_for(input_path: Path, template: str = "") -> Optional[Path]:
    """想定解のファイル。template が空なら X.in → X.ans / X.out、X → X.ans / X.out の順に探す。

    template では {dir}（入力のフォルダ）、{name}（入力のファイル名）、{stem}（拡張子を除いた名前）が使える。
    例: {stem}_out.txt、{dir}/../output/{name}
    """
    if template:
        candidate = Path(
            template.replace("{dir}", str(input_path.parent))
            .replace("{name}", input_path.name)
            .replace("{stem}", input_path.stem)
        )
        if not candidate.is_absolute():
            candidate = input_path.parent / candidate
        return candidate if candidate.is_file() else None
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
        if not path.is_file() or path.name.startswith(".") or path.name.lower().startswith("readme"):
            continue
        if path.suffix.lower() in NOT_INPUT_SUFFIXES:
            continue
        found.append(path)
    return found


def validate_data(root: Path, preset: Preset) -> List[str]:
    """設定とジャッジデータの中身が食い違っていないか確かめる。判定方法は設定で決め、ここでは間違い探しだけをする。"""
    errors: List[str] = []
    base = extract_dir(root, preset)

    for problem, spec in preset.problems.items():
        directories = cases_dirs(root, preset, problem)
        inputs: List[Path] = []
        for part, directory in zip(spec.cases.split(), directories):
            if not directory.is_dir():
                errors.append(f"{problem}: ジャッジデータの中に {part}/ がありません")
                continue
            inputs += input_files(directory, spec.inputs)
        if not any(directory.is_dir() for directory in directories):
            continue
        if not inputs:
            errors.append(f"{problem}: {spec.cases}/ に入力ファイル（{spec.inputs}）がありません")
        for input_path in inputs:
            if answer_for(input_path, spec.answer) is None:
                errors.append(f"{problem}: {input_path.name} に対応する想定解がありません")
                break
        if spec.uses_program and not judge_source(root, preset, problem).is_file():
            errors.append(f"{problem}: 判定プログラム judges/{preset.name}/{problem}.cpp がありません")

    # cases が「<フォルダ>/{problem}」の形なら、設定にない問題がジャッジデータにないかも確かめる。
    parents = {PurePosixPath(spec.cases).parent for spec in preset.problems.values()}
    if len(parents) == 1 and all(
        len(spec.cases.split()) == 1 and PurePosixPath(spec.cases).name == p for p, spec in preset.problems.items()
    ):
        parent = base.joinpath(*next(iter(parents)).parts)
        if parent.is_dir():
            extra = sorted(
                path.name
                for path in parent.iterdir()
                if path.is_dir() and not path.name.startswith(".") and path.name not in preset.problems
            )
            if extra:
                errors.append(f"設定の problems にない問題がジャッジデータにあります: {' '.join(extra)}")
    return errors


def build_judges(root: Path, preset: Preset, log: Callable[[str], None] = print) -> None:
    for problem, spec in preset.problems.items():
        if spec.uses_program:
            build_judge(root, preset, problem, log)


def build_judge(root: Path, preset: Preset, problem: str, log: Callable[[str], None] = print) -> Path:
    source = judge_source(root, preset, problem)
    if not source.is_file():
        raise KitError(f"判定プログラム judges/{preset.name}/{problem}.cpp がありません")
    output = judge_binary(root, preset, problem)
    if output.is_file():
        return output
    log(f"{problem} の判定プログラムをビルドしています...")
    if output.parent.exists():
        shutil.rmtree(output.parent)  # 前のソースで作ったものは消す
    output.parent.mkdir(parents=True)
    result = compile_cpp(source, output, [*HELPER_FLAGS, "-I", str(TESTLIB_DIR)])
    if not result.ok:
        raise KitError(f"{problem} の判定プログラムをビルドできませんでした:\n{result.message}")
    return output
