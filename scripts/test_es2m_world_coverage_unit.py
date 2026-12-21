#!/usr/bin/env python3
"""ES2M 最新 master 世界區域 coverage gate 的離線單元測試。"""

from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
SCRIPT = ROOT / "scripts/test_es2m_world_coverage.py"


class TestES2MWorldCoverage(unittest.TestCase):
    def setUp(self):
        self.tempdir = tempfile.TemporaryDirectory()
        self.addCleanup(self.tempdir.cleanup)
        base = Path(self.tempdir.name)
        self.snapshot = base / "master"
        self.runtime = base / "runtime"
        for name in ("lee", "oldpine", "wutang", "snow", "npc", "obj"):
            for root in (self.snapshot, self.runtime):
                room = root / "d" / name / "entry.c"
                room.parent.mkdir(parents=True, exist_ok=True)
                room.write_text("inherit ROOM;\n", encoding="utf-8")

    def run_coverage(self):
        return subprocess.run(
            [sys.executable, str(SCRIPT),
             "--snapshot", str(self.snapshot),
             "--runtime", str(self.runtime)],
            capture_output=True,
            text=True,
        )

    def test_all_zones_and_shared_dirs_pass(self):
        result = self.run_coverage()
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        self.assertIn("ES2M_WORLD_COVERAGE_STATIC_PASS", result.stdout)
        self.assertIn("shared_dirs=npc,obj", result.stdout)

    def test_missing_runtime_source_file_fails(self):
        (self.runtime / "d" / "lee" / "entry.c").unlink()
        result = self.run_coverage()
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("missing runtime files", result.stderr)

    def test_new_master_zone_uses_generic_overlay_handler(self):
        for root in (self.snapshot, self.runtime):
            file = root / "d" / "newzone" / "entry.c"
            file.parent.mkdir(parents=True, exist_ok=True)
            file.write_text("inherit ROOM;\n", encoding="utf-8")
        result = self.run_coverage()
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        self.assertIn("handler=scripts/import_es2m_master_missing_files.py", result.stdout)


if __name__ == "__main__":
    unittest.main(verbosity=2)
