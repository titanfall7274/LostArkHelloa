import subprocess
import sys
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

from Tools.qa.logs import BOOK, COMBAT, validate
from Tools.qa.windows import execute, run_qa


def game_log(scenario):
    return (
        "LogTemp: Display: VALTAN rig ready=1 bones=31 triangles=1050498\n"
        f"LogTemp: Display: {scenario.completion}\n"
        "LogExit: Exiting.\n"
    )


class EvidenceTest(unittest.TestCase):
    def test_optional_profiler_warning_does_not_reject_success(self):
        # given
        text = "LogWindows: Failed to load 'aqProf.dll'\n" + game_log(COMBAT)

        # when
        evidence = validate(text, COMBAT)

        # then
        self.assertIn("CINDER check complete", evidence)

    def test_failed_gear_check_overrides_later_save_success(self):
        # given
        text = "LogTemp: Error: BookCheck gem filter failed\n" + game_log(BOOK)

        # when
        def verify():
            validate(text, BOOK)

        # then
        self.assertRaisesRegex(ValueError, "gem filter failed", verify)

    def test_unloaded_second_rig_fails_the_session(self):
        # given
        text = "LogTemp: Display: VALTAN rig ready=0 bones=31 triangles=0\n" + game_log(COMBAT)

        # when
        def verify():
            validate(text, COMBAT)

        # then
        self.assertRaisesRegex(ValueError, "31-joint", verify)

    def test_combat_completion_cannot_stand_in_for_book_completion(self):
        # given
        text = game_log(COMBAT)

        # when
        def verify():
            validate(text, BOOK)

        # then
        self.assertRaisesRegex(ValueError, "Missing completion marker", verify)

    def test_truncated_shutdown_fails_after_completion(self):
        # given
        text = game_log(COMBAT).split("LogExit:")[0]

        # when
        def verify():
            validate(text, COMBAT)

        # then
        self.assertRaisesRegex(ValueError, "shutdown", verify)


@patch("builtins.print")
class WindowsQATest(unittest.TestCase):
    def test_nonzero_exit_stops_execution(self, _):
        # given
        command = [sys.executable, "-c", "raise SystemExit(7)"]
        with tempfile.TemporaryDirectory() as folder:
            # when
            with self.assertRaises(subprocess.CalledProcessError) as raised:
                execute(command, Path(folder) / "fail.log")

            # then
            self.assertEqual(raised.exception.returncode, 7)

    def test_success_runs_each_stage_in_order(self, _):
        # given
        calls = []

        def run(command, path, timeout=None):
            calls.append(path.stem)
            logs = {"-ForgeCheck": game_log(COMBAT), "-ArkCheck": game_log(BOOK)}
            output = next((logs[flag] for flag in logs if flag in command), "")
            path.write_text(output, encoding="utf8")

        # when
        with tempfile.TemporaryDirectory() as folder:
            run_qa(Path(folder) / "run", run)

        # then
        self.assertEqual(calls, ["Editor", "Stage", "Package", "Combined", "ArkValidation"])

    def test_material_failure_stops_before_packaging(self, _):
        # given
        calls = []

        def run(command, path):
            calls.append(path.stem)
            path.write_text("Failed to compile Material", encoding="utf8")

        # when
        with tempfile.TemporaryDirectory() as folder:
            with self.assertRaises(ValueError):
                run_qa(Path(folder) / "run", run)

        # then
        self.assertEqual(calls, ["Editor", "Stage"])
