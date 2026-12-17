from __future__ import annotations

import contextlib
import importlib.util
import io
import json
import os
import shutil
import subprocess
import sys
import tempfile
import unittest
import zipfile
from datetime import datetime, timedelta
from pathlib import Path


ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "scripts"))

from core import contest as kit_contest  # noqa: E402
from core import judge as kit_judge  # noqa: E402
from core import preset as kit_preset  # noqa: E402
from core.common import KitError  # noqa: E402


def load_random_test_module():
    spec = importlib.util.spec_from_file_location(
        "random_test",
        ROOT / "scripts" / "random_test" / "random_test.py",
    )
    assert spec is not None
    assert spec.loader is not None
    module = importlib.util.module_from_spec(spec)
    sys.modules[spec.name] = module
    spec.loader.exec_module(module)
    return module



class SampleSlotTests(unittest.TestCase):
    def setUp(self) -> None:
        self.random_test = load_random_test_module()
        self.tmp = tempfile.TemporaryDirectory()
        self.test_dir = Path(self.tmp.name)

    def tearDown(self) -> None:
        self.tmp.cleanup()

    def test_empty_existing_pair_is_reused(self) -> None:
        (self.test_dir / "sample-1.in").touch()
        (self.test_dir / "sample-1.out").touch()

        slot = self.random_test.save_sample(self.test_dir, b"input\n", b"answer\n")

        self.assertEqual(slot, 1)
        self.assertEqual((self.test_dir / "sample-1.in").read_bytes(), b"input\n")
        self.assertEqual((self.test_dir / "sample-1.out").read_bytes(), b"answer\n")

    def test_nonempty_input_marks_pair_used(self) -> None:
        (self.test_dir / "sample-1.in").write_bytes(b"used\n")
        (self.test_dir / "sample-1.out").touch()

        slot = self.random_test.save_sample(self.test_dir, b"input\n", b"answer\n")

        self.assertEqual(slot, 2)

    def test_nonempty_output_marks_pair_used(self) -> None:
        (self.test_dir / "sample-1.in").touch()
        (self.test_dir / "sample-1.out").write_bytes(b"used\n")

        slot = self.random_test.save_sample(self.test_dir, b"input\n", b"answer\n")

        self.assertEqual(slot, 2)


class CompilerSelectionTests(unittest.TestCase):
    def setUp(self) -> None:
        self.random_test = load_random_test_module()
        self.previous_sanitizer_available = getattr(self.random_test, "_SANITIZER_AVAILABLE", None)

    def tearDown(self) -> None:
        self.random_test._SANITIZER_AVAILABLE = self.previous_sanitizer_available

    def test_random_test_defaults_to_plain_gplusplus_when_cxx_is_unset(self) -> None:
        previous_cxx = os.environ.pop("CXX", None)
        try:
            self.assertEqual(self.random_test.compiler_command(), ["g++"])
        finally:
            if previous_cxx is not None:
                os.environ["CXX"] = previous_cxx

    def test_random_test_uses_cxx_when_set(self) -> None:
        previous_cxx = os.environ.get("CXX")
        os.environ["CXX"] = "ccache g++-14"
        try:
            self.assertEqual(self.random_test.compiler_command(), ["ccache", "g++-14"])
        finally:
            if previous_cxx is None:
                os.environ.pop("CXX", None)
            else:
                os.environ["CXX"] = previous_cxx

    def test_compile_retries_without_sanitizer_silently_when_asan_is_missing(self) -> None:
        calls: list[list[str]] = []
        original_run = self.random_test.subprocess.run
        self.random_test._SANITIZER_AVAILABLE = None
        stderr = io.StringIO()
        stdout = io.StringIO()

        def fake_run(command, stdout, stderr):
            calls.append(command)
            if len(calls) == 1:
                return subprocess.CompletedProcess(command, 1, b"", b"ld: library 'asan' not found\n")
            return subprocess.CompletedProcess(command, 0, b"", b"")

        self.random_test.subprocess.run = fake_run
        try:
            with contextlib.redirect_stdout(stdout), contextlib.redirect_stderr(stderr):
                self.random_test.compile_cpp(Path("main.cpp"), Path("main"))
        finally:
            self.random_test.subprocess.run = original_run

        self.assertEqual(len(calls), 2)
        self.assertIn("-fsanitize=undefined,address", calls[0])
        self.assertNotIn("-fsanitize=undefined,address", calls[1])
        self.assertEqual(stderr.getvalue(), "")

    def test_compile_skips_when_binary_is_newer_than_source(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            tmp_path = Path(tmp)
            source = tmp_path / "main.cpp"
            output = tmp_path / "main"
            source.write_text("int main(){return 0;}\n", encoding="utf-8")
            output.write_text("compiled\n", encoding="utf-8")
            os.utime(source, ns=(1_000_000_000, 1_000_000_000))
            os.utime(output, ns=(2_000_000_000, 2_000_000_000))

            original_run = self.random_test.subprocess.run
            calls: list[list[str]] = []

            def fake_run(command, stdout, stderr):
                calls.append(command)
                return subprocess.CompletedProcess(command, 0, b"", b"")

            self.random_test.subprocess.run = fake_run
            try:
                self.random_test.compile_cpp(source, output)
            finally:
                self.random_test.subprocess.run = original_run

            self.assertEqual(calls, [])

    def test_compile_runs_when_source_is_newer_than_binary(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            tmp_path = Path(tmp)
            source = tmp_path / "main.cpp"
            output = tmp_path / "main"
            source.write_text("int main(){return 0;}\n", encoding="utf-8")
            output.write_text("compiled\n", encoding="utf-8")
            os.utime(output, ns=(1_000_000_000, 1_000_000_000))
            os.utime(source, ns=(2_000_000_000, 2_000_000_000))

            original_run = self.random_test.subprocess.run
            calls: list[list[str]] = []

            def fake_run(command, stdout, stderr):
                calls.append(command)
                return subprocess.CompletedProcess(command, 0, b"", b"")

            self.random_test.subprocess.run = fake_run
            try:
                with contextlib.redirect_stdout(io.StringIO()):
                    self.random_test.compile_cpp(source, output)
            finally:
                self.random_test.subprocess.run = original_run

            self.assertEqual(len(calls), 1)

    def test_compile_prints_success_message(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            tmp_path = Path(tmp)
            source = tmp_path / "main.cpp"
            output = tmp_path / "main"
            source.write_text("int main(){return 0;}\n", encoding="utf-8")
            stdout = io.StringIO()

            original_run = self.random_test.subprocess.run

            def fake_run(command, stdout, stderr):
                return subprocess.CompletedProcess(command, 0, b"", b"")

            self.random_test.subprocess.run = fake_run
            try:
                with contextlib.redirect_stdout(stdout):
                    self.random_test.compile_cpp(source, output)
            finally:
                self.random_test.subprocess.run = original_run

            self.assertIn(f"Compiled {source} -> {output}", stdout.getvalue())

    def test_run_binary_passes_timeout_to_subprocess(self) -> None:
        original_run = self.random_test.subprocess.run
        calls: list[float | None] = []

        def fake_run(command, input, stdout, stderr, timeout):
            calls.append(timeout)
            return subprocess.CompletedProcess(command, 0, b"ok\n", b"")

        self.random_test.subprocess.run = fake_run
        try:
            result = self.random_test.run_binary(["main"], b"input\n", timeout=1.5)
        finally:
            self.random_test.subprocess.run = original_run

        self.assertEqual(calls, [1.5])
        self.assertEqual(result.stdout, b"ok\n")
        self.assertEqual(result.returncode, 0)

    def test_run_binary_reports_timeout_as_failure(self) -> None:
        original_run = self.random_test.subprocess.run

        def fake_run(command, input, stdout, stderr, timeout):
            raise subprocess.TimeoutExpired(command, timeout, output=b"partial\n", stderr=b"")

        self.random_test.subprocess.run = fake_run
        try:
            result = self.random_test.run_binary(["main"], b"input\n", timeout=2.0)
        finally:
            self.random_test.subprocess.run = original_run

        self.assertEqual(result.stdout, b"partial\n")
        self.assertIn(b"timeout after 2 seconds", result.stderr)
        self.assertEqual(result.returncode, 124)

    def test_display_path_uses_relative_path_inside_current_directory(self) -> None:
        self.assertEqual(
            self.random_test.display_path(Path.cwd() / "randomTest" / ".rt" / "main"),
            "randomTest/.rt/main",
        )

    def test_print_failure_uses_problem_output_sections(self) -> None:
        stdout = io.StringIO()

        with contextlib.redirect_stdout(stdout):
            self.random_test.print_failure(
                2,
                b"input\n",
                b"wrong\n",
                b"right\n",
            )

        output = stdout.getvalue()
        self.assertEqual(
            output,
            "3回目\n"
            "=== Test Case ===\n"
            "input\n"
            "\n"
            "=== Expected Output (naive) ===\n"
            "right\n"
            "\n"
            "=== Your Output (main) ===\n"
            "wrong\n"
            "\n",
        )

    def test_run_random_tests_saves_failing_case_when_requested(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            tmp_path = Path(tmp)
            (tmp_path / "main.cpp").write_text("int main(){return 0;}\n", encoding="utf-8")
            (tmp_path / "randomTest").mkdir()
            (tmp_path / "randomTest" / "gen.cpp").write_text("int main(){return 0;}\n", encoding="utf-8")
            (tmp_path / "randomTest" / "naive.cpp").write_text("int main(){return 0;}\n", encoding="utf-8")

            original_cwd = Path.cwd()
            original_compile_cpp = self.random_test.compile_cpp
            original_run_binary = self.random_test.run_binary

            calls = iter(
                [
                    self.random_test.RunResult(b"input\n", b"", 0),
                    self.random_test.RunResult(b"wrong\n", b"", 0),
                    self.random_test.RunResult(b"right\n", b"", 0),
                ]
            )
            stdout = io.StringIO()

            self.random_test.compile_cpp = lambda source, output: None
            self.random_test.run_binary = lambda command, input_data=None, timeout=None: next(calls)
            try:
                os.chdir(tmp_path)
                with contextlib.redirect_stdout(stdout):
                    exit_code = self.random_test.run_random_tests(1, save=True)
            finally:
                os.chdir(original_cwd)
                self.random_test.compile_cpp = original_compile_cpp
                self.random_test.run_binary = original_run_binary

            self.assertEqual(exit_code, 1)
            self.assertEqual((tmp_path / "test" / "sample-1.in").read_bytes(), b"input\n")
            self.assertEqual((tmp_path / "test" / "sample-1.out").read_bytes(), b"right\n")

    def test_run_random_tests_runs_generator_without_command_line_arguments(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            tmp_path = Path(tmp)
            (tmp_path / "main.cpp").write_text("int main(){return 0;}\n", encoding="utf-8")
            (tmp_path / "randomTest").mkdir()
            (tmp_path / "randomTest" / "gen.cpp").write_text("int main(){return 0;}\n", encoding="utf-8")
            (tmp_path / "randomTest" / "naive.cpp").write_text("int main(){return 0;}\n", encoding="utf-8")

            original_cwd = Path.cwd()
            original_compile_cpp = self.random_test.compile_cpp
            original_run_binary = self.random_test.run_binary

            commands: list[list[str]] = []
            calls = iter(
                [
                    self.random_test.RunResult(b"input\n", b"", 0),
                    self.random_test.RunResult(b"answer\n", b"", 0),
                    self.random_test.RunResult(b"answer\n", b"", 0),
                ]
            )

            def fake_run_binary(command, input_data=None, timeout=None):
                commands.append(command)
                return next(calls)

            self.random_test.compile_cpp = lambda source, output: None
            self.random_test.run_binary = fake_run_binary
            try:
                os.chdir(tmp_path)
                with contextlib.redirect_stdout(io.StringIO()):
                    exit_code = self.random_test.run_random_tests(1, save=False)
            finally:
                os.chdir(original_cwd)
                self.random_test.compile_cpp = original_compile_cpp
                self.random_test.run_binary = original_run_binary

            self.assertEqual(exit_code, 0)
            self.assertEqual(len(commands[0]), 1)
            self.assertEqual(
                Path(commands[0][0]).resolve(),
                (tmp_path / "randomTest" / ".rt" / "gen").resolve(),
            )

    def test_run_random_tests_uses_default_two_second_timeout(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            tmp_path = Path(tmp)
            (tmp_path / "main.cpp").write_text("int main(){return 0;}\n", encoding="utf-8")
            (tmp_path / "randomTest").mkdir()
            (tmp_path / "randomTest" / "gen.cpp").write_text("int main(){return 0;}\n", encoding="utf-8")
            (tmp_path / "randomTest" / "naive.cpp").write_text("int main(){return 0;}\n", encoding="utf-8")

            original_cwd = Path.cwd()
            original_compile_cpp = self.random_test.compile_cpp
            original_run_binary = self.random_test.run_binary

            timeouts: list[float | None] = []
            calls = iter(
                [
                    self.random_test.RunResult(b"input\n", b"", 0),
                    self.random_test.RunResult(b"answer\n", b"", 0),
                    self.random_test.RunResult(b"answer\n", b"", 0),
                ]
            )

            def fake_run_binary(command, input_data=None, timeout=None):
                timeouts.append(timeout)
                return next(calls)

            self.random_test.compile_cpp = lambda source, output: None
            self.random_test.run_binary = fake_run_binary
            try:
                os.chdir(tmp_path)
                with contextlib.redirect_stdout(io.StringIO()):
                    exit_code = self.random_test.run_random_tests(1, save=False)
            finally:
                os.chdir(original_cwd)
                self.random_test.compile_cpp = original_compile_cpp
                self.random_test.run_binary = original_run_binary

            self.assertEqual(exit_code, 0)
            self.assertEqual(timeouts, [2.0, 2.0, 2.0])

    def test_run_random_tests_passes_custom_timeout(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            tmp_path = Path(tmp)
            (tmp_path / "main.cpp").write_text("int main(){return 0;}\n", encoding="utf-8")
            (tmp_path / "randomTest").mkdir()
            (tmp_path / "randomTest" / "gen.cpp").write_text("int main(){return 0;}\n", encoding="utf-8")
            (tmp_path / "randomTest" / "naive.cpp").write_text("int main(){return 0;}\n", encoding="utf-8")

            original_cwd = Path.cwd()
            original_compile_cpp = self.random_test.compile_cpp
            original_run_binary = self.random_test.run_binary

            timeouts: list[float | None] = []
            calls = iter(
                [
                    self.random_test.RunResult(b"input\n", b"", 0),
                    self.random_test.RunResult(b"answer\n", b"", 0),
                    self.random_test.RunResult(b"answer\n", b"", 0),
                ]
            )

            def fake_run_binary(command, input_data=None, timeout=None):
                timeouts.append(timeout)
                return next(calls)

            self.random_test.compile_cpp = lambda source, output: None
            self.random_test.run_binary = fake_run_binary
            try:
                os.chdir(tmp_path)
                with contextlib.redirect_stdout(io.StringIO()):
                    exit_code = self.random_test.run_random_tests(1, save=False, timeout=4.5)
            finally:
                os.chdir(original_cwd)
                self.random_test.compile_cpp = original_compile_cpp
                self.random_test.run_binary = original_run_binary

            self.assertEqual(exit_code, 0)
            self.assertEqual(timeouts, [4.5, 4.5, 4.5])


class InitCompilerSelectionTests(unittest.TestCase):
    def setUp(self) -> None:
        self.tmp = tempfile.TemporaryDirectory()
        self.fake_bin = Path(self.tmp.name)
        fake_compiler = self.fake_bin / "g++-15"
        fake_compiler.write_text("#!/usr/bin/env bash\nprintf 'fake g++-15\\n'\n", encoding="utf-8")
        fake_compiler.chmod(0o755)

    def tearDown(self) -> None:
        self.tmp.cleanup()

    def run_bash(self, command: str, env: dict[str, str]) -> subprocess.CompletedProcess[str]:
        return subprocess.run(
            ["bash", "-lc", command],
            cwd=ROOT,
            env=env,
            text=True,
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
            check=False,
        )

    def test_init_selects_first_available_versioned_gplusplus(self) -> None:
        env = {**os.environ, "PATH": f"{self.fake_bin}:{os.environ['PATH']}"}
        env.pop("CXX", None)

        result = self.run_bash("source init.sh && printf '%s' \"$CXX\"", env)

        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(result.stdout, "g++-15")

    def test_init_preserves_existing_cxx(self) -> None:
        env = {**os.environ, "CXX": "custom-cxx"}

        result = self.run_bash("source init.sh && printf '%s' \"$CXX\"", env)

        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(result.stdout, "custom-cxx")


class CheckCommandTests(unittest.TestCase):
    def setUp(self) -> None:
        self.tmp = tempfile.TemporaryDirectory()
        self.root = Path(self.tmp.name)
        self.fake_bin = self.root / "fake-bin"
        self.fake_bin.mkdir()
        (self.root / "bin").mkdir()
        shutil.copy2(ROOT / "bin" / "check", self.root / "bin" / "check")

        for command in ["python3", "g++", "start", "t", "st", "rt", "ct", "ace"]:
            path = self.fake_bin / command
            path.write_text("#!/usr/bin/env bash\nexit 0\n", encoding="utf-8")
            path.chmod(0o755)

    def tearDown(self) -> None:
        self.tmp.cleanup()

    def test_check_reports_commands_without_template_file_checks(self) -> None:
        env = {
            **os.environ,
            "CXX": "true",
            "ICPC_KIT": str(self.root),
            "PATH": f"{self.root / 'bin'}:{self.fake_bin}:{os.environ['PATH']}",
        }

        result = subprocess.run(
            ["bash", "-lc", "check"],
            env=env,
            text=True,
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
            check=False,
        )

        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertIn("OK   start", result.stdout)
        self.assertIn("OK   st", result.stdout)
        self.assertIn("OK   ct", result.stdout)
        self.assertIn("[INFO] compiler feature checks", result.stdout)
        self.assertNotIn("template/", result.stdout)


class RtCommandTests(unittest.TestCase):
    def test_rt_help_runs_through_command_entrypoint(self) -> None:
        env = {**os.environ, "ICPC_KIT": str(ROOT)}

        result = subprocess.run(
            [str(ROOT / "bin" / "rt"), "--help"],
            env=env,
            text=True,
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
            check=False,
        )

        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertIn("number of tests to run", result.stdout)


class RandomTestScaffoldTests(unittest.TestCase):
    def test_missing_random_test_files_are_created_from_template(self) -> None:
        random_test = load_random_test_module()
        with tempfile.TemporaryDirectory() as tmp:
            tmp_path = Path(tmp)
            (tmp_path / "main.cpp").write_text("int main(){return 0;}\n", encoding="utf-8")
            original_cwd = Path.cwd()
            try:
                os.chdir(tmp_path)
                with contextlib.redirect_stdout(io.StringIO()):
                    exit_code = random_test.run_random_tests(1, save=False)
            finally:
                os.chdir(original_cwd)

            self.assertEqual(exit_code, 1)
            self.assertTrue((tmp_path / "randomTest" / "gen.cpp").is_file())
            self.assertTrue((tmp_path / "randomTest" / "naive.cpp").is_file())


class PresetTests(unittest.TestCase):
    def setUp(self) -> None:
        self.tmp = tempfile.TemporaryDirectory()
        self.root = Path(self.tmp.name)
        (self.root / "contests").mkdir()

    def tearDown(self) -> None:
        self.tmp.cleanup()

    def write(self, body: str) -> None:
        (self.root / "contests" / "demo.ini").write_text(body, encoding="utf-8")

    def test_loads_defaults_and_problem_overrides(self) -> None:
        self.write(
            "[contest]\n"
            "directory = Asia/2099\n"
            "problems = A B C\n"
            "[default]\n"
            "time_limit = 3\n"
            "[B]\n"
            "judge = float  ; 小数\n"
            "eps = 1e-9\n"
            "time_limit = 6\n"
            "[C]\n"
            "judge = interactive\n"
        )

        preset = kit_preset.load_preset(self.root, "demo")

        self.assertEqual(list(preset.problems), ["A", "B", "C"])
        self.assertEqual(preset.minutes, 300)
        self.assertEqual(preset.archive, "")
        self.assertEqual(preset.problems["A"].cases, "A")
        self.assertEqual(preset.problems["A"].inputs, "*.in")
        self.assertEqual(preset.problems["A"].judge, "exact")
        self.assertEqual(preset.problems["A"].time_limit, 3.0)
        self.assertEqual(preset.problems["B"].judge, "float")
        self.assertEqual(preset.problems["B"].eps, 1e-9)
        self.assertEqual(preset.problems["B"].time_limit, 6.0)
        self.assertTrue(preset.problems["C"].uses_program)
        self.assertFalse(preset.problems["B"].uses_program)

    def test_rejects_unknown_judge(self) -> None:
        self.write("[contest]\ndirectory = X\nproblems = A\n[A]\njudge = special\n")
        with self.assertRaisesRegex(KitError, "judge = special"):
            kit_preset.load_preset(self.root, "demo")

    def test_digits_setting(self) -> None:
        self.write("[contest]\ndirectory = X\nproblems = A\n[A]\njudge = float\ndigits = 3\n")

        preset = kit_preset.load_preset(self.root, "demo")

        self.assertEqual(preset.problems["A"].digits, 3)

    def test_rejects_old_judge_program_keys(self) -> None:
        # 配布された判定プログラムを指定する古い書き方は使えない（キットの judges/ に置く決まり）
        self.write("[contest]\ndirectory = X\nproblems = A\n[A]\njudge = checker\nchecker = check.cpp\n")
        with self.assertRaisesRegex(KitError, "checker は使えない設定です"):
            kit_preset.load_preset(self.root, "demo")

    def test_rejects_section_not_in_problems(self) -> None:
        self.write("[contest]\ndirectory = X\nproblems = A\n[Z]\ntime_limit = 2\n")
        with self.assertRaisesRegex(KitError, r"\[Z\]"):
            kit_preset.load_preset(self.root, "demo")

    def test_rejects_directory_outside_kit(self) -> None:
        self.write("[contest]\ndirectory = ../outside\nproblems = A\n")
        with self.assertRaisesRegex(KitError, "directory"):
            kit_preset.load_preset(self.root, "demo")

    def test_missing_preset_lists_available_ones(self) -> None:
        self.write("[contest]\ndirectory = X\nproblems = A\n")
        with self.assertRaisesRegex(KitError, "demo"):
            kit_preset.load_preset(self.root, "nothing")


class CompareTests(unittest.TestCase):
    def test_exact_ignores_whitespace_layout(self) -> None:
        self.assertTrue(kit_judge.same_exact(b"1 2\n3\n", b"1\n2 3"))
        self.assertFalse(kit_judge.same_exact(b"1 2\n", b"1 3\n"))

    def test_float_error_modes(self) -> None:
        # 期待値 1000 に対して 0.05 ずれた出力：相対誤差 5e-5、絶対誤差 0.05
        self.assertTrue(kit_judge.same_float(b"1000.05", b"1000", 1e-4, "relative"))
        self.assertFalse(kit_judge.same_float(b"1000.05", b"1000", 1e-4, "absolute"))
        self.assertTrue(kit_judge.same_float(b"1000.05", b"1000", 1e-4, "either"))
        # 期待値 0.001 に対して 0.00005 ずれた出力：絶対誤差 5e-5、相対誤差 0.05
        self.assertTrue(kit_judge.same_float(b"0.00105", b"0.001", 1e-4, "absolute"))
        self.assertFalse(kit_judge.same_float(b"0.00105", b"0.001", 1e-4, "relative"))

    def test_float_digits_requires_exact_fraction_length(self) -> None:
        self.assertTrue(kit_judge.same_float(b"0.333 7", b"0.33333333 7", 1e-3, "absolute", 3))
        self.assertFalse(kit_judge.same_float(b"0.3333 7", b"0.33333333 7", 1e-3, "absolute", 3))
        self.assertFalse(kit_judge.same_float(b"0.33 7", b"0.33333333 7", 1e-2, "absolute", 3))
        self.assertTrue(kit_judge.same_float(b"-1.500", b"-1.5", 1e-6, "either", 3))

    def test_float_error_exactly_at_the_limit_is_accepted(self) -> None:
        # 2 進の小数で計算すると 0.1 + 0.2 != 0.3 のようにずれるが、10 進で正確に比べる
        self.assertTrue(kit_judge.same_float(b"0.30001", b"0.30000", 1e-5, "absolute"))
        self.assertTrue(kit_judge.same_float(b"1000000.000001", b"1000000", 1e-6, "absolute"))
        self.assertFalse(kit_judge.same_float(b"1000000.0000011", b"1000000", 1e-6, "absolute"))
        self.assertFalse(kit_judge.same_float(b"1_0", b"10", 1e-6, "absolute"))

    def test_float_accepts_absolute_or_relative_error(self) -> None:
        self.assertTrue(kit_judge.same_float(b"0.3333333\n", b"0.3333333333\n", 1e-6))
        self.assertTrue(kit_judge.same_float(b"1000000.5\n", b"1000000.0\n", 1e-6))
        self.assertFalse(kit_judge.same_float(b"0.333\n", b"0.3333333333\n", 1e-6))
        self.assertFalse(kit_judge.same_float(b"abc\n", b"0.5\n", 1e-6))
        self.assertFalse(kit_judge.same_float(b"nan\n", b"0.5\n", 1e-6))
        self.assertFalse(kit_judge.same_float(b"0.5 1\n", b"0.5\n", 1e-6))


class ContestRecordTests(unittest.TestCase):
    def setUp(self) -> None:
        self.start = datetime(2026, 12, 6, 11, 0, 0)
        self.record = kit_contest.Record(contest="demo", start=self.start, minutes=300)

    def submit(self, problem: str, verdict: str, minutes: int, after: bool = False) -> None:
        self.record.submissions.append(kit_contest.Submission(problem, minutes * 60, verdict, after))

    def test_penalty_counts_rejections_before_ac_but_not_compile_errors(self) -> None:
        self.submit("A", "WA", 10)
        self.submit("A", "CE", 20)
        self.submit("A", "AC", 42)
        self.submit("A", "WA", 50)

        status = kit_contest.problem_status(self.record, "A")

        self.assertTrue(status.solved)
        self.assertEqual(status.rejected, 1)
        self.assertEqual(status.penalty, 42 + 20)
        self.assertEqual(kit_contest.totals(self.record, ["A", "B"]), (1, 62))

    def test_after_contest_ac_is_kept_separately(self) -> None:
        self.submit("B", "TLE", 100)
        self.submit("B", "AC", 372, after=True)

        status = kit_contest.problem_status(self.record, "B")

        self.assertFalse(status.solved)
        self.assertEqual(status.after_ac_seconds, 372 * 60)
        self.assertEqual(kit_contest.totals(self.record, ["B"]), (0, 0))


def cpp(source: str) -> str:
    return source.strip() + "\n"


SUM_SOLUTION = cpp(
    """
#include <iostream>
int main() { long long a, b; std::cin >> a >> b; std::cout << a + b << std::endl; }
"""
)

# キットの判定プログラム（testlib 形式）
KIT_CHECKER = cpp(
    """
#include "testlib.h"
int main(int argc, char* argv[]) {
    registerTestlibCmd(argc, argv);
    long long n = inf.readLong();
    long long a = ouf.readLong(), b = ouf.readLong();
    if (a + b != n) quitf(_wa, "sum is %lld", a + b);
    quitf(_ok, "ok");
}
"""
)

KIT_INTERACTOR = cpp(
    """
#include "testlib.h"
#include <iostream>
int main(int argc, char* argv[]) {
    registerInteraction(argc, argv);
    long long x = inf.readLong();
    std::cout << x << std::endl;
    long long y = ouf.readLong();
    if (y != x + 1) quitf(_wa, "expected %lld", x + 1);
    quitf(_ok, "ok");
}
"""
)

KIT_DOUBLE_CHECKER = cpp(
    """
#include "testlib.h"
int main(int argc, char* argv[]) {
    registerTestlibCmd(argc, argv);
    long long n = inf.readLong();
    long long x = ouf.readLong();
    if (x != 2 * n) quitf(_wa, "not doubled");
    quitf(_ok, "ok");
}
"""
)

DEEP_RECURSION_SOLUTION = cpp(
    """
#include <iostream>
#include <vector>
std::vector<std::vector<int>> g;
std::vector<int> sz;
int dfs(int v, int p) {
    sz[v] = 1;
    for (int u : g[v]) if (u != p) sz[v] += dfs(u, v);
    return sz[v];
}
int main() {
    int n; std::cin >> n;
    g.resize(n); sz.resize(n);
    for (int i = 0; i + 1 < n; i++) { g[i].push_back(i + 1); g[i + 1].push_back(i); }
    std::cout << dfs(0, -1) << std::endl;
}
"""
)


class KitFlowTests(unittest.TestCase):
    """start → t / st → ct → もう一度 start（アーカイブ）までを、小さな大会データで通して確かめる。"""

    def setUp(self) -> None:
        self.tmp = tempfile.TemporaryDirectory()
        self.root = Path(self.tmp.name)
        for name in ("bin", "scripts", "template", "third_party"):
            shutil.copytree(ROOT / name, self.root / name, ignore=shutil.ignore_patterns("__pycache__"))
        (self.root / "contests").mkdir()
        (self.root / "data").mkdir()
        self.files = {
            "judgedata/A/001.in": "1 2\n",
            "judgedata/A/001.ans": "3\n",
            "judgedata/A/002.in": "5 7\n",
            "judgedata/A/002.ans": "12\n",
            "judgedata/B/001.in": "3\n",
            "judgedata/B/001.ans": "0.3333333333\n",
            "judgedata/C/001.in": "4\n",
            "judgedata/C/001.ans": "2 2\n",
            "judgedata/D/001.in": "5\n",
            "judgedata/D/001.ans": "6\n",
        }
        self.write_zip(self.files)
        self.write_judge("demo", "C", KIT_CHECKER)
        self.write_judge("demo", "D", KIT_INTERACTOR)
        self.write_preset()
        self.workspace = self.root / "Contest" / "demo"

    def tearDown(self) -> None:
        self.tmp.cleanup()

    def write_judge(self, contest: str, problem: str, source: str) -> None:
        directory = self.root / "judges" / contest
        directory.mkdir(parents=True, exist_ok=True)
        (directory / f"{problem}.cpp").write_text(source, encoding="utf-8")

    def write_zip(self, files) -> None:
        with zipfile.ZipFile(self.root / "data" / "demo.zip", "w") as archive:
            for name, body in files.items():
                archive.writestr(name, body)

    def write_preset(self, extra: str = "", sha256: str = "") -> None:
        digest = sha256 or kit_check_sha256(self.root / "data" / "demo.zip")
        (self.root / "contests" / "demo.ini").write_text(
            "[contest]\n"
            "title = Demo Contest\n"
            "directory = Contest/demo\n"
            "minutes = 60\n"
            "archive = demo.zip\n"
            "url = https://example.com/demo.zip\n"
            f"sha256 = {digest}\n"
            "problems = A B C D\n"
            "[default]\n"
            "cases = judgedata/{problem}\n"
            "[B]\n"
            "judge = float\n"
            "[C]\n"
            "judge = checker\n"
            "[D]\n"
            "judge = interactive\n" + extra,
            encoding="utf-8",
        )

    def run_kit(self, command: str, *args: str, cwd=None, at=None) -> subprocess.CompletedProcess:
        env = {
            **os.environ,
            "ICPC_KIT": str(self.root),
            "CXX": os.environ.get("CXX", "g++"),
            "NO_COLOR": "1",
            "PATH": f"{self.root / 'bin'}:{os.environ['PATH']}",
        }
        env.pop("ICPC_KIT_NOW", None)
        if at is not None:
            env["ICPC_KIT_NOW"] = at.isoformat(timespec="seconds")
        return subprocess.run(
            [str(self.root / "bin" / command), *args],
            cwd=str(cwd or self.root),
            env=env,
            stdin=subprocess.DEVNULL,
            text=True,
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
            check=False,
        )

    def start_contest(self) -> datetime:
        result = self.run_kit("start", "demo")
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        record = json.loads((self.workspace / ".contest" / "record.json").read_text(encoding="utf-8"))
        return datetime.fromisoformat(record["start"])

    def solve(self, problem: str, source: str) -> Path:
        directory = self.workspace / problem
        (directory / "main.cpp").write_text(source, encoding="utf-8")
        return directory

    def test_start_creates_workspace_and_record(self) -> None:
        self.start_contest()

        for problem in "ABCD":
            self.assertTrue((self.workspace / problem / "main.cpp").is_file())
            self.assertTrue((self.workspace / problem / "test").is_dir())
        self.assertTrue((self.root / "data" / "demo" / "judgedata" / "A" / "001.in").is_file())

    def test_st_records_penalty_like_icpc(self) -> None:
        start = self.start_contest()
        directory = self.solve("A", cpp("#include <iostream>\nint main(){ std::cout << 0 << std::endl; }"))
        wa = self.run_kit("st", cwd=directory, at=start + timedelta(minutes=10))
        self.solve("A", SUM_SOLUTION)
        ac = self.run_kit("st", cwd=directory, at=start + timedelta(minutes=30))

        self.assertIn("A: WA  ケース 001", wa.stdout)
        self.assertIn("A: AC", ac.stdout)
        self.assertIn("1完 50分（AC までの時間 30 ＋ ペナルティ 20）", ac.stdout)

    def test_compile_error_is_not_penalized_and_shows_message(self) -> None:
        start = self.start_contest()
        directory = self.solve("A", "int main( {\n")
        ce = self.run_kit("st", cwd=directory, at=start + timedelta(minutes=5))
        self.solve("A", SUM_SOLUTION)
        ac = self.run_kit("st", cwd=directory, at=start + timedelta(minutes=7))

        self.assertIn("error", ce.stdout)
        self.assertIn("A: CE", ce.stdout)
        self.assertIn("1完 7分（AC までの時間 7 ＋ ペナルティ 0）", ac.stdout)

    def test_float_checker_and_interactive_judges(self) -> None:
        start = self.start_contest()
        at = start + timedelta(minutes=1)
        float_ok = self.run_kit(
            "st",
            cwd=self.solve("B", cpp("#include <cstdio>\nint main(){ std::printf(\"%.7f\\n\", 1.0 / 3); }")),
            at=at,
        )
        checker_ok = self.run_kit(
            "st", cwd=self.solve("C", cpp("#include <cstdio>\nint main(){ std::printf(\"1 3\\n\"); }")), at=at
        )
        checker_ng = self.run_kit(
            "st", cwd=self.solve("C", cpp("#include <cstdio>\nint main(){ std::printf(\"1 1\\n\"); }")), at=at
        )
        interactive_ok = self.run_kit(
            "st",
            cwd=self.solve("D", cpp("#include <iostream>\nint main(){ long long x; std::cin >> x; std::cout << x + 1 << std::endl; }")),
            at=at,
        )
        interactive_ng = self.run_kit(
            "st",
            cwd=self.solve("D", cpp("#include <iostream>\nint main(){ long long x; std::cin >> x; std::cout << x << std::endl; }")),
            at=at,
        )

        self.assertIn("B: AC", float_ok.stdout)
        self.assertIn("C: AC", checker_ok.stdout, checker_ok.stdout + checker_ok.stderr)
        self.assertIn("C: WA", checker_ng.stdout)
        self.assertIn("D: AC", interactive_ok.stdout)
        self.assertIn("D: WA", interactive_ng.stdout)

    def test_submission_hides_judge_reason_but_single_case_shows_it(self) -> None:
        """判定プログラムが書く WA の理由は答えのヒントになるので、提出では出さず st -c でだけ出す。"""
        at = self.start_contest() + timedelta(minutes=5)
        checker_dir = self.solve("C", cpp("#include <cstdio>\nint main(){ std::printf(\"1 1\\n\"); }"))
        interactive_dir = self.solve(
            "D", cpp("#include <iostream>\nint main(){ long long x; std::cin >> x; std::cout << x << std::endl; }")
        )

        checker_submit = self.run_kit("st", cwd=checker_dir, at=at)
        checker_single = self.run_kit("st", "-c", "001", cwd=checker_dir, at=at)
        interactive_submit = self.run_kit("st", cwd=interactive_dir, at=at)
        interactive_single = self.run_kit("st", "-c", "001", cwd=interactive_dir, at=at)

        self.assertIn("C: WA  ケース 001", checker_submit.stdout, checker_submit.stdout + checker_submit.stderr)
        self.assertNotIn("sum is", checker_submit.stdout)
        self.assertIn("詳しく見る: st -c 001", checker_submit.stdout)
        self.assertIn("sum is 2", checker_single.stdout, checker_single.stdout + checker_single.stderr)
        self.assertIn("D: WA  ケース 001", interactive_submit.stdout, interactive_submit.stdout + interactive_submit.stderr)
        self.assertNotIn("expected 6", interactive_submit.stdout)
        self.assertIn("expected 6", interactive_single.stdout, interactive_single.stdout + interactive_single.stderr)
        # st -c は提出として記録しない
        record = json.loads((self.workspace / ".contest" / "record.json").read_text(encoding="utf-8"))
        self.assertEqual([s["problem"] for s in record["submissions"]], ["C", "D"])

    def test_sample_test_shows_expected_output_and_survives_deep_recursion(self) -> None:
        self.start_contest()
        directory = self.solve("A", DEEP_RECURSION_SOLUTION)
        (directory / "test" / "sample-1.in").write_text("1000000\n", encoding="utf-8")
        (directory / "test" / "sample-1.out").write_text("1000000\n", encoding="utf-8")
        (directory / "test" / "sample-2.in").write_text("3\n", encoding="utf-8")
        (directory / "test" / "sample-2.out").write_text("4\n", encoding="utf-8")

        result = self.run_kit("t", cwd=directory)

        self.assertIn("sample-1: AC", result.stdout, result.stdout + result.stderr)
        self.assertIn("sample-2: WA", result.stdout)
        self.assertIn("--- 期待する出力 ---\n4", result.stdout)
        self.assertIn("1 / 2 AC", result.stdout)

    def test_after_contest_submission_is_recorded_separately(self) -> None:
        start = self.start_contest()
        directory = self.solve("A", SUM_SOLUTION)
        result = self.run_kit("st", cwd=directory, at=start + timedelta(hours=2, minutes=5))
        board = self.run_kit("ct", cwd=self.workspace, at=start + timedelta(hours=2, minutes=6))

        self.assertIn("コンテスト後の提出", result.stdout)
        self.assertIn("0完 0分（AC までの時間 0 ＋ ペナルティ 0）", result.stdout)
        self.assertIn("(AC 2:05)", board.stdout)

    def test_restart_archives_previous_attempt(self) -> None:
        start = self.start_contest()
        directory = self.solve("A", SUM_SOLUTION)
        self.run_kit("st", cwd=directory, at=start + timedelta(minutes=12))

        running = self.run_kit("start", "demo", at=start + timedelta(minutes=30))
        restarted = self.run_kit("start", "demo", at=start + timedelta(hours=2))
        board = self.run_kit("ct", cwd=self.workspace, at=start + timedelta(hours=2, minutes=1))

        self.assertNotEqual(running.returncode, 0)
        self.assertIn("コンテスト中", running.stdout)
        self.assertEqual(restarted.returncode, 0, restarted.stdout + restarted.stderr)
        archived = list((self.root / "archive" / "demo").iterdir())
        self.assertEqual(len(archived), 1)
        self.assertEqual((archived[0] / "A" / "main.cpp").read_text(encoding="utf-8"), SUM_SOLUTION)
        self.assertNotEqual((self.workspace / "A" / "main.cpp").read_text(encoding="utf-8"), SUM_SOLUTION)
        self.assertNotIn("回目", board.stdout)
        self.assertIn("前回", board.stdout)
        self.assertIn("AC 0:12", board.stdout)

    def test_archive_keeps_only_problems_whose_main_cpp_was_written(self) -> None:
        start = self.start_contest()
        self.solve("A", SUM_SOLUTION)
        self.run_kit("st", cwd=self.workspace / "A", at=start + timedelta(minutes=12))
        self.solve("C", "// 途中まで\n")  # 書いたが提出していない
        (self.workspace / "B" / "test" / "sample-1.in").write_text("3\n", encoding="utf-8")  # サンプルだけ貼った

        restarted = self.run_kit("start", "demo", at=start + timedelta(hours=2))

        self.assertEqual(restarted.returncode, 0, restarted.stdout + restarted.stderr)
        self.assertIn("main.cpp を書いた問題だけです: A C", restarted.stdout)
        (archived,) = (self.root / "archive" / "demo").iterdir()
        self.assertEqual(sorted(path.name for path in archived.iterdir()), [".contest", "A", "C"])
        self.assertEqual((archived / "C" / "main.cpp").read_text(encoding="utf-8"), "// 途中まで\n")
        for problem in "ABCD":
            self.assertTrue((self.workspace / problem / "main.cpp").is_file())

    def test_archive_recognizes_other_templates_and_keeps_the_record(self) -> None:
        first = self.run_kit("start", "demo", "-t", "2")
        self.assertEqual(first.returncode, 0, first.stdout + first.stderr)
        record = json.loads((self.workspace / ".contest" / "record.json").read_text(encoding="utf-8"))
        start = datetime.fromisoformat(record["start"])

        restarted = self.run_kit("start", "demo", at=start + timedelta(hours=2))
        board = self.run_kit("ct", cwd=self.workspace, at=start + timedelta(hours=2, minutes=1))

        self.assertEqual(restarted.returncode, 0, restarted.stdout + restarted.stderr)
        self.assertIn("main.cpp を書いた問題だけです: なし", restarted.stdout)
        (archived,) = (self.root / "archive" / "demo").iterdir()
        self.assertEqual([path.name for path in archived.iterdir()], [".contest"])
        self.assertIn("前回", board.stdout)

    def test_ct_inside_archived_attempt_counts_only_earlier_attempts(self) -> None:
        first = self.start_contest()
        directory = self.solve("A", SUM_SOLUTION)
        self.run_kit("st", cwd=directory, at=first + timedelta(minutes=12))
        second = first + timedelta(hours=6)
        self.assertEqual(self.run_kit("start", "demo", at=second).returncode, 0)
        directory = self.solve("A", SUM_SOLUTION)
        self.run_kit("st", cwd=directory, at=second + timedelta(minutes=20))
        third = second + timedelta(hours=6)
        self.assertEqual(self.run_kit("start", "demo", at=third).returncode, 0)

        oldest, middle = sorted((self.root / "archive" / "demo").iterdir())
        now = third + timedelta(minutes=1)
        oldest_board = self.run_kit("ct", cwd=oldest / "A", at=now)
        middle_board = self.run_kit("ct", cwd=middle, at=now)
        latest_board = self.run_kit("ct", cwd=self.workspace, at=now)

        self.assertEqual(oldest_board.returncode, 0, oldest_board.stdout + oldest_board.stderr)
        self.assertNotIn("回目", oldest_board.stdout)
        self.assertNotIn("前回", oldest_board.stdout)
        # 最初の回は比べる相手がいないので、「今回」の見出しも付けない
        self.assertNotIn("今回", oldest_board.stdout)
        self.assertIn("\nA  AC 0:12\n", oldest_board.stdout)
        self.assertIn("\n1完 12分（AC までの時間 12 ＋ ペナルティ 0）", oldest_board.stdout)
        self.assertNotIn("AC 0:20", oldest_board.stdout)

        self.assertIn(f"前回（{first:%m/%d}）", middle_board.stdout)
        self.assertIn("A     AC 0:20  AC 0:12", middle_board.stdout)
        self.assertIn("今回  1完 20分（AC までの時間 20 ＋ ペナルティ 0）", middle_board.stdout)
        self.assertIn("前回  1完 12分（AC までの時間 12 ＋ ペナルティ 0）", middle_board.stdout)

        self.assertIn(f"前回（{second:%m/%d}）", latest_board.stdout)
        self.assertIn("AC 0:20", latest_board.stdout)
        self.assertNotIn("AC 0:12", latest_board.stdout)

    def test_start_leaves_foreign_directory_alone(self) -> None:
        (self.workspace / "A").mkdir(parents=True)
        (self.workspace / "A" / "main.cpp").write_text("mine\n", encoding="utf-8")

        result = self.run_kit("start", "demo")

        self.assertNotEqual(result.returncode, 0)
        self.assertIn("start で作ったフォルダではない", result.stderr)
        self.assertEqual((self.workspace / "A" / "main.cpp").read_text(encoding="utf-8"), "mine\n")

    def test_start_stops_when_judge_program_is_missing(self) -> None:
        (self.root / "judges" / "demo" / "C.cpp").unlink()

        result = self.run_kit("start", "demo")

        self.assertNotEqual(result.returncode, 0)
        self.assertIn("C: 判定プログラム judges/demo/C.cpp がありません", result.stderr)
        self.assertFalse(self.workspace.exists())

    def test_distributed_judge_programs_in_data_are_ignored(self) -> None:
        files = dict(self.files)
        files["judgedata/A/output_checker.cc"] = "this is not even C++\n"
        files["judgedata/C/validator.jar"] = "not a jar\n"
        self.write_zip(files)
        self.write_preset()
        start = self.start_contest()

        result = self.run_kit("st", cwd=self.solve("A", SUM_SOLUTION), at=start + timedelta(minutes=1))

        self.assertIn("A: AC", result.stdout, result.stdout + result.stderr)

    def test_judge_is_rebuilt_when_its_source_changes(self) -> None:
        start = self.start_contest()
        directory = self.solve("C", cpp("#include <cstdio>\nint main(){ std::printf(\"1 3\\n\"); }"))
        before = self.run_kit("st", cwd=directory, at=start + timedelta(minutes=1))
        # 判定を「和が n + 1 なら正解」に変えると、同じ出力（和 4）が WA になる
        self.write_judge("demo", "C", KIT_CHECKER.replace("if (a + b != n)", "if (a + b != n + 1)"))
        after = self.run_kit("st", cwd=directory, at=start + timedelta(minutes=2))

        self.assertIn("C: AC", before.stdout, before.stdout + before.stderr)
        self.assertIn("C: WA", after.stdout, after.stdout + after.stderr)

    def test_start_rejects_zip_with_different_checksum(self) -> None:
        self.write_preset(sha256="0" * 64)

        result = self.run_kit("start", "demo")

        self.assertNotEqual(result.returncode, 0)
        self.assertIn("中身が公式のファイルと違います", result.stderr)

    def test_missing_zip_shows_download_url(self) -> None:
        (self.root / "data" / "demo.zip").unlink()

        result = self.run_kit("start", "demo")

        self.assertNotEqual(result.returncode, 0)
        self.assertIn("data/ に Demo Contest のジャッジデータがありません", result.stderr)
        self.assertIn("https://example.com/demo.zip", result.stderr)

    def test_archive_is_found_by_content_regardless_of_name(self) -> None:
        (self.root / "data" / "demo.zip").rename(self.root / "data" / "judgedata.zip")

        self.start_contest()
        listing = self.run_kit("start")

        self.assertTrue((self.workspace / "A" / "main.cpp").is_file())
        self.assertIn("○  demo", listing.stdout)

    def test_tar_gz_with_flat_layout_and_extensionless_inputs(self) -> None:
        import io
        import tarfile

        files = {
            "data/A1": "1 2\n",
            "data/A1.ans": "3\n",
            "data/A2": "4 4\n",
            "data/A2.ans": "8\n",
            "data/B1": "21\n",
            "data/B1.ans": "42\n",
        }
        path = self.root / "data" / "flat.tar.gz"
        with tarfile.open(path, "w:gz") as archive:
            for name, body in files.items():
                data = body.encode()
                info = tarfile.TarInfo(name)
                info.size = len(data)
                archive.addfile(info, io.BytesIO(data))
        (self.root / "contests" / "flat.ini").write_text(
            "[contest]\n"
            "title = Flat Contest\n"
            "directory = Contest/flat\n"
            "minutes = 60\n"
            f"sha256 = {kit_check_sha256(path)}\n"
            "problems = A B\n"
            "[default]\n"
            "cases = data\n"
            "inputs = {problem}[0-9]*\n"
            "[B]\n"
            "judge = checker\n",
            encoding="utf-8",
        )
        self.write_judge("flat", "B", KIT_DOUBLE_CHECKER)
        started = self.run_kit("start", "flat")
        self.assertEqual(started.returncode, 0, started.stdout + started.stderr)
        workspace = self.root / "Contest" / "flat"
        (workspace / "A" / "main.cpp").write_text(SUM_SOLUTION, encoding="utf-8")
        (workspace / "B" / "main.cpp").write_text(
            cpp("#include <iostream>\nint main(){ long long n; std::cin >> n; std::cout << n * 2 << std::endl; }"),
            encoding="utf-8",
        )
        sum_ok = self.run_kit("st", cwd=workspace / "A")
        checker_ok = self.run_kit("st", cwd=workspace / "B")
        (workspace / "B" / "main.cpp").write_text(
            cpp("#include <iostream>\nint main(){ long long n; std::cin >> n; std::cout << n << std::endl; }"),
            encoding="utf-8",
        )
        checker_ng = self.run_kit("st", cwd=workspace / "B")

        self.assertIn("A: AC", sum_ok.stdout, sum_ok.stdout + sum_ok.stderr)
        self.assertIn("B: AC", checker_ok.stdout, checker_ok.stdout + checker_ok.stderr)
        self.assertIn("B: WA", checker_ng.stdout)

    def test_answer_template_and_txt_inputs(self) -> None:
        path = self.root / "data" / "txt.zip"
        with zipfile.ZipFile(path, "w") as archive:
            archive.writestr("d/A.txt", "21 21\n")
            archive.writestr("d/A_out.txt", "42\n")
            archive.writestr("d/README.txt", "this is not an input\n")
        (self.root / "contests" / "txt.ini").write_text(
            "[contest]\n"
            "directory = Contest/txt\n"
            f"sha256 = {kit_check_sha256(path)}\n"
            "problems = A\n"
            "[A]\n"
            "cases = d\n"
            "inputs = A.txt\n"
            "answer = {stem}_out.txt\n",
            encoding="utf-8",
        )
        started = self.run_kit("start", "txt")
        self.assertEqual(started.returncode, 0, started.stdout + started.stderr)
        problem_dir = self.root / "Contest" / "txt" / "A"
        (problem_dir / "main.cpp").write_text(SUM_SOLUTION, encoding="utf-8")

        result = self.run_kit("st", cwd=problem_dir)

        self.assertIn("A: AC", result.stdout, result.stdout + result.stderr)

    def test_extra_archive_adds_more_cases(self) -> None:
        main_zip = self.root / "data" / "main.zip"
        extra_zip = self.root / "data" / "extra.zip"
        with zipfile.ZipFile(main_zip, "w") as archive:
            archive.writestr("data/A.txt", "1 2\n")
            archive.writestr("data/A.out.txt", "3\n")
        with zipfile.ZipFile(extra_zip, "w") as archive:
            archive.writestr("A_data/A.txt", "10 20\n")
            archive.writestr("A_data/A.out.txt", "31\n")  # わざと違う答え：追加データも判定されていれば WA になる
        (self.root / "contests" / "extra.ini").write_text(
            "[contest]\n"
            "directory = Contest/extra\n"
            "archive = main.zip extra.zip\n"
            f"sha256 = {kit_check_sha256(main_zip)} {kit_check_sha256(extra_zip)}\n"
            "problems = A\n"
            "[A]\n"
            "cases = data A_data\n"
            "inputs = A.txt\n"
            "answer = {stem}.out.txt\n",
            encoding="utf-8",
        )
        extra_zip.rename(self.root / "data" / "renamed.zip")  # 名前が違っても中身で見つける
        started = self.run_kit("start", "extra")
        self.assertEqual(started.returncode, 0, started.stdout + started.stderr)
        problem_dir = self.root / "Contest" / "extra" / "A"
        (problem_dir / "main.cpp").write_text(SUM_SOLUTION, encoding="utf-8")

        result = self.run_kit("st", cwd=problem_dir)

        self.assertIn("A: WA  ケース A_data/A", result.stdout, result.stdout + result.stderr)

    def test_nested_problem_zips_are_extracted(self) -> None:
        inner = io.BytesIO()
        with zipfile.ZipFile(inner, "w") as archive:
            archive.writestr("1.in", "1 2\n")
            archive.writestr("1.out", "3\n")
        path = self.root / "data" / "nested.zip"
        with zipfile.ZipFile(path, "w") as archive:
            archive.writestr("pack/A.zip", inner.getvalue())
        (self.root / "contests" / "nested.ini").write_text(
            "[contest]\n"
            "directory = Contest/nested\n"
            f"sha256 = {kit_check_sha256(path)}\n"
            "problems = A\n"
            "[default]\n"
            "cases = pack/{problem}\n",
            encoding="utf-8",
        )
        started = self.run_kit("start", "nested")
        self.assertEqual(started.returncode, 0, started.stdout + started.stderr)
        problem_dir = self.root / "Contest" / "nested" / "A"
        (problem_dir / "main.cpp").write_text(SUM_SOLUTION, encoding="utf-8")

        result = self.run_kit("st", cwd=problem_dir)

        self.assertIn("A: AC", result.stdout, result.stdout + result.stderr)


def kit_check_sha256(path: Path) -> str:
    import hashlib

    return hashlib.sha256(path.read_bytes()).hexdigest()


if __name__ == "__main__":
    unittest.main()
