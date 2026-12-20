"""Check exactly the change that GitHub will display in the pull request."""

import subprocess
import sys
from pathlib import PurePosixPath

MAX_LINES = 500
MAX_BYTES = 50 * 1024 * 1024
MEDIA = {".mp4", ".mov", ".avi", ".mkv", ".webm", ".wmv", ".zip", ".exe", ".pcm", ".pak"}


def git(*args):
    return subprocess.check_output(["git", *args]).decode("utf-8")


def require_linear_branch(base):
    if git("merge-base", "HEAD", base).strip() != git("rev-parse", base).strip():
        raise ValueError("Rebase this branch onto the latest main")
    if git("rev-list", "--merges", f"{base}..HEAD"):
        raise ValueError("Remove merge commits with rebase")
    git("merge-tree", "--write-tree", base, "HEAD")


def count_changed_lines(stats):
    total = 0
    for record in stats.rstrip("\0").split("\0"):
        if record:
            added, removed, _ = record.split("\t", 2)
            if added != "-":
                total += int(added) + int(removed)
    return total


def check_size(lines):
    if lines > MAX_LINES:
        raise ValueError(f"PR changes {lines} lines, limit {MAX_LINES} including tests")


def check_assets(base):
    names = git("diff", "--name-only", "--diff-filter=AMT", "--no-renames", "-z", base, "HEAD")
    for name in names.split("\0"):
        if not name:
            continue
        if PurePosixPath(name).suffix.lower() in MEDIA:
            raise ValueError(f"Keep recordings and builds outside Git: {name}")
        if int(git("cat-file", "-s", f"HEAD:{name}")) >= MAX_BYTES:
            raise ValueError(f"Asset at or above 50 MiB: {name}")


def review(base):
    require_linear_branch(base)
    lines = count_changed_lines(git("diff", "--no-renames", "--numstat", "-z", base, "HEAD"))
    check_size(lines)
    check_assets(base)
    git("diff", "--check", base, "HEAD")
    print(f"Linear branch, conflict check passed, {lines}/{MAX_LINES} lines")


if __name__ == "__main__":
    review(sys.argv[1] if len(sys.argv) > 1 else "origin/main")
