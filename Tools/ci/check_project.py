"""Check the inputs of a clean Unreal checkout independently of the engine."""

import subprocess
from pathlib import Path

REQUIRED = {
    "baltan.uproject",
    "Build.cmd",
    "Source/baltan.Target.cs",
    "Source/baltanEditor.Target.cs",
    "Source/Baltan/Baltan.Build.cs",
}
LOCAL_ONLY = {"Binaries", "DerivedDataCache", "Intermediate", "Saved", "Windows"}


def validate_config(path):
    if path.match("Config/User*.ini"):
        raise ValueError(f"Local UE settings in Git: {path}")
    for setting in path.read_text(encoding="utf-8-sig").splitlines():
        key, _, value = setting.partition("=")
        if key.strip().lower() == "securitytoken":
            if value.strip():
                raise ValueError(f"Remove the local Android service token from {path}")


def check_project():
    raw = subprocess.check_output(["git", "ls-files", "-z"])
    files = set(raw.decode("utf8").split("\0")) - {""}
    missing = REQUIRED - files
    if missing:
        raise ValueError(f"Missing build inputs: {sorted(missing)}")
    for name in sorted(files):
        path = Path(name)
        if path.parts[0] in LOCAL_ONLY:
            raise ValueError(f"Generated file in Git: {name}")
        if path.suffix == ".ini":
            validate_config(path)
    print("Project inputs OK")


if __name__ == "__main__":
    check_project()
