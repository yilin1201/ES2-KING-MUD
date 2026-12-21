#!/usr/bin/env python3
"""ES2M master 缺檔同步隔離測試：新增、相同、衝突都必須安全處理。"""
import tempfile
import unittest
from pathlib import Path
from import_es2m_master_missing_files import sync_missing_files


class MasterMissingFilesTests(unittest.TestCase):
    def test_copy_only_missing_preserve_existing_conflicts_and_idempotent(self):
        with tempfile.TemporaryDirectory() as tmp:
            source = Path(tmp) / "source"
            runtime = Path(tmp) / "runtime"
            source.mkdir()
            runtime.mkdir()

            (source / "new.c").write_text("ES2M NEW", encoding="utf-8")
            (source / "same.c").write_text("SAME", encoding="utf-8")
            (source / "conflict.c").write_text("ES2M MASTER", encoding="utf-8")

            (runtime / "same.c").write_text("SAME", encoding="utf-8")
            (runtime / "conflict.c").write_text("KING CUSTOM", encoding="utf-8")

            first = sync_missing_files(source, runtime)
            self.assertEqual(first["source_file_count"], 3)
            self.assertEqual(first["copied_new_count"], 1)
            self.assertEqual(first["already_matching_count"], 1)
            self.assertEqual(first["preserved_conflict_count"], 1)
            self.assertEqual((runtime / "new.c").read_text(), "ES2M NEW")
            self.assertEqual((runtime / "conflict.c").read_text(), "KING CUSTOM")

            second = sync_missing_files(source, runtime)
            self.assertEqual(second["copied_new_count"], 0)
            self.assertEqual(second["already_matching_count"], 2)
            self.assertEqual(second["preserved_conflict_count"], 1)


if __name__ == "__main__":
    unittest.main()
