"""Run python -m Tools.qa.windows or use --verify-only Saved/Baltan for existing logs."""

import argparse
import os
import subprocess
import sys
import time
from datetime import datetime
from pathlib import Path

from .logs import SCENARIOS, check_errors, verify_session

ROOT = Path(__file__).resolve().parents[2]


def stage_command(engine: Path):
    return [
        engine / "Engine/Build/BatchFiles/RunUAT.bat",
        "BuildCookRun",
        f"-project={ROOT / 'baltan.uproject'}",
        "-noP4",
        "-platform=Win64",
        "-clientconfig=Development",
        "-build",
        "-cook",
        "-stage",
        "-pak",
        "-compressed",
        "-map=/Game/Forge/Caldera",
        "-unattended",
        "-utf8output",
        "-NoDebugInfo",
        "-nocompileeditor",
    ]


def game_command(flag: str):
    return [
        ROOT / "Windows/baltan.exe",
        flag,
        "-ForceRes",
        "-windowed",
        "-ResX=1920",
        "-ResY=1080",
        "-RenderOffscreen",
        "-unattended",
        "-nosound",
        "-NoScreenMessages",
        "-nosplash",
        "-stdout",
        "-FullStdOutLogOutput",
    ]


def execute(command, log: Path, timeout=None):
    started = time.monotonic()
    print(f"[RUN] {log}", flush=True)
    with log.open("xb") as output:
        subprocess.run(
            command,
            cwd=ROOT,
            stdout=output,
            stderr=subprocess.STDOUT,
            check=True,
            timeout=timeout,
            creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0),
        )
    print(f"[EXIT 0] {log.name} {time.monotonic() - started:.1f}s")


def build_and_package(folder: Path, run):
    engine = Path(os.environ.get("UE_ROOT") or r"C:\UE_5.5")
    run([ROOT / "Build.cmd"], folder / "Editor.log")
    stage = folder / "Stage.log"
    run(stage_command(engine), stage)
    check_errors(stage.read_text(encoding="utf-8-sig", errors="replace"))
    run([sys.executable, ROOT / "Tools/package_baltan.py"], folder / "Package.log")


def run_qa(folder: Path, run=execute):
    folder.mkdir(parents=True, exist_ok=False)
    build_and_package(folder, run)
    for scenario in SCENARIOS:
        run(game_command(scenario.flag), folder / scenario.filename, timeout=300)
        verify_session(folder, scenario)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--verify-only", type=Path, metavar="LOG_FOLDER")
    args = parser.parse_args()
    if args.verify_only:
        print("Existing logs only. No build, process exit or launch checks.")
        for scenario in SCENARIOS:
            verify_session(args.verify_only, scenario)
        return
    if os.name != "nt":
        parser.error("Build and execution require Windows and UE 5.5")
    run_qa(ROOT / "Saved/QA" / datetime.now().strftime("%Y%m%d-%H%M%S-%f"))


if __name__ == "__main__":
    try:
        main()
    except (OSError, ValueError, subprocess.SubprocessError) as error:
        sys.exit(f"[FAIL] {error}")
