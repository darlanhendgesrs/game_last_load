"""Prepare the prototype assets automatically when Unreal Editor opens."""
from pathlib import Path
import runpy

project_root = Path(__file__).resolve().parents[2]
runpy.run_path(str(project_root / "Tools" / "import_meshes.py"), run_name="__main__")
