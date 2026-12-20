"""Use the same tracked paths for local and hosted checks."""

import argparse
import os
import shutil
import subprocess
from pathlib import Path


def tracked(*patterns):
    files = subprocess.check_output(["git", "ls-files", "-z", "--", *patterns])
    return sorted(set(files.decode().strip("\0").split("\0")) - {""})


def run(tool, *args):
    executable = shutil.which(tool)
    if not executable:
        raise SystemExit(f"Missing formatter: {tool}")
    subprocess.run([executable, *args], check=True)


def check_whitespace(paths):
    for name in paths:
        data = Path(name).read_bytes().replace(b"\r\n", b"\n")
        if data and not data.endswith(b"\n"):
            raise ValueError(f"Missing final newline in {name}")
        for line, text in enumerate(data.splitlines(), 1):
            if text.rstrip(b" \t") != text:
                raise ValueError(f"Trailing whitespace in {name}:{line}")


def verify(write):
    frontend = tracked("*.cjs", "*.yml", "*.json")
    if frontend:
        run("prettier", "--write" if write else "--check", *frontend)
    helpers = tracked("Tools/*.cpp", "Tools/*.h")
    if helpers:
        flags = ["-i"] if write else ["--dry-run", "--Werror"]
        run("clang-format", *flags, *helpers)
    python = tracked(
        "Tools/ci/*.py",
        "Tools/qa/*.py",
        "Tools/valtan_model/*.py",
        "Tools/vanguard_model/*.py",
        "Tests/test_*.py",
    )
    run("ruff", "format", *([] if write else ["--check"]), *python)
    run("ruff", "check", *tracked("*.py"))
    check_whitespace(tracked("*.cpp", "*.h", "*.inl", "*.cs", "*.cmd", "*.py", "*.md", "*.ps1"))


if __name__ == "__main__":
    os.chdir(Path(__file__).resolve().parents[2])
    parser = argparse.ArgumentParser()
    parser.add_argument("--write", action="store_true")
    verify(parser.parse_args().write)
