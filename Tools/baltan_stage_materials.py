"""Rebuild the playable arena's three cooperating surface layers in Unreal."""
from pathlib import Path
import runpy
for script in ('pavement.py', 'atmosphere.py'):
    runpy.run_path(str(Path(__file__).with_name(script)))
