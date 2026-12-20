"""Rebuild the combat floor and depth pass in an Unreal Python commandlet."""
import runpy
from pathlib import Path

for module in ('pavement','target_outline'):
    runpy.run_path(str(Path(__file__).with_name(module+'.py')))
