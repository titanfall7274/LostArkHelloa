"""Evidence required from a single packaged UE process."""

import re
from dataclasses import dataclass
from pathlib import Path


@dataclass(frozen=True)
class Scenario:
    flag: str
    filename: str
    completion: str


COMBAT = Scenario("-ForgeCheck", "Combined.log", "CINDER check complete")
BOOK = Scenario("-ArkCheck", "ArkValidation.log", "BookCheck import save and reload passed")
SCENARIOS = (COMBAT, BOOK)
ERROR = re.compile(
    r":\s*(?:Error|Fatal):|Fatal error|Unhandled Exception|Assertion failed|"
    r"Ensure condition failed|Failed to compile Material",
    re.IGNORECASE,
)
RIG = re.compile(r"VALTAN rig ready=1 bones=31 triangles=[1-9]\d*$")


def check_errors(text: str):
    for line in text.splitlines():
        if ERROR.search(line):
            raise ValueError(line.strip()[:240])


def validate(text: str, scenario: Scenario) -> str:
    check_errors(text)
    display = [s.strip() for s in text.splitlines() if "LogTemp: Display:" in s]
    rigs = [s for s in display if "VALTAN rig " in s]
    if not rigs or not all(RIG.search(s) for s in rigs):
        raise ValueError("Expected a loaded 31-joint Valtan rig for each instance")
    if not any(line.endswith(scenario.completion) for line in display):
        raise ValueError(f"Missing completion marker: {scenario.completion}")
    if "LogExit: Exiting." not in text:
        raise ValueError("Missing UE shutdown marker")
    return f"{RIG.search(rigs[0]).group()} | {scenario.completion}"


def verify_session(folder: Path, scenario: Scenario):
    path = folder / scenario.filename
    try:
        evidence = validate(path.read_text(encoding="utf-8-sig", errors="replace"), scenario)
    except ValueError as error:
        raise ValueError(f"{path}: {error}") from error
    print(f"[PASS] {scenario.flag} {evidence}")
