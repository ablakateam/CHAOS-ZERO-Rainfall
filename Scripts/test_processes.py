"""Exercise the Windows job with disposable Python children only."""
import json
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import patch

import TestProcesses as guard


class ProcessTests(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.out = Path(folder.name)
        # Isolate the fake launcher from any real interactive game session.
        self.games = self.enterContext(patch.object(guard, "game_processes", return_value={}))
        self.space = self.enterContext(patch.object(guard.disk, "free_bytes", return_value=80*guard.disk.GIB))
        self.enterContext(patch.object(guard.disk, "reserve_bytes", return_value=32*guard.disk.GIB))

    def test_physical_or_conflicting_launch_rejected_before_spawn(self):
        for args in ([], ['-d3d11'], ['-RenderOffscreen'], ['-RenderOffscreen','-d3d11','-DX12'],
                     ['-RenderOffscreen','-d3d11','-fullscreen']):
            with self.subTest(args=args), patch.object(guard, 'start_in_job') as start:
                with self.assertRaisesRegex(ValueError, 'RenderOffscreen'):
                    guard.run_test(['CHAOS_ZERO.exe', *args], self.out)
                start.assert_not_called()

    def run_python(self, source, **kwargs):
        return guard.run_test([sys.executable, "-c", source], self.out, **kwargs)

    def check_empty(self, forced, child=False):
        info = json.loads((self.out / "processes.json").read_text())
        # Windows may also create a private conhost.exe in this job.
        self.assertGreaterEqual(info["total"], 2 if child else 1)
        self.assertEqual(info["remaining"], 0)
        self.assertEqual(info["forced_cleanup"], forced)
        live = {row[1] for row in guard.win32ts.WTSEnumerateProcesses(None, 1, 0)}
        self.assertNotIn(info["pid"], live)
        if child:
            child_id = int((self.out / "child.pid").read_text())
            self.assertNotIn(child_id, live)
            if forced:
                self.assertIn(child_id, {row["pid"] for row in info["members_before_cleanup"]})

    def launcher(self):
        pid_file = str(self.out / "child.pid")
        return ("import subprocess,sys,time,pathlib; "
                "p=subprocess.Popen([sys.executable,'-c','import time; time.sleep(15)']); "
                f"pathlib.Path({pid_file!r}).write_text(str(p.pid)); ")

    def test_normal_exit(self):
        self.assertEqual(self.run_python("import sys; sys.exit(7)"), 7)
        self.check_empty(False)

    def test_preexisting_game(self):
        self.games.return_value = {123: "CHAOS_ZERO.exe"}
        with self.assertRaisesRegex(RuntimeError, "already running"):
            self.run_python("pass")
        self.assertFalse((self.out / "processes.json").exists())

    def test_simultaneous_tests(self):
        with guard.exclusive_test(), self.assertRaisesRegex(RuntimeError, "in progress"):
            self.run_python("pass")

    def test_sample_failure(self):
        def fail():
            raise ValueError("sampler unavailable")
        with self.assertRaisesRegex(ValueError, "sampler unavailable"):
            self.run_python("import time; time.sleep(15)", sample=fail)
        self.check_empty(True)

    def test_timeout_with_child(self):
        with self.assertRaises(TimeoutError):
            self.run_python(self.launcher() + "time.sleep(15)", timeout=1)
        self.check_empty(True, child=True)

    def test_disk_preflight_starts_nothing(self):
        self.space.return_value = 32*guard.disk.GIB
        with patch.object(guard, "start_in_job") as start, self.assertRaises(guard.disk.LowSpace):
            self.run_python("pass")
        start.assert_not_called()
        self.assertFalse((self.out / "processes.json").exists())

    def test_disk_drop_closes_job_with_child(self):
        self.space.side_effect = [80*guard.disk.GIB, 15*guard.disk.GIB]
        with self.assertRaises(guard.disk.LowSpace):
            self.run_python(self.launcher() + "time.sleep(15)", timeout=6)
        self.check_empty(True, child=True)
        state = json.loads((self.out / "processes.json").read_text())
        self.assertIsNone(state["exit"])
        disk = state["disk"]
        self.assertTrue(disk["low_space"])
        self.assertEqual(disk["free_min"], 15*guard.disk.GIB)

    def test_export_directory_can_be_retried(self):
        folder = self.out / "export"
        command = [sys.executable, "-c", "pass"]
        self.space.side_effect = [30*guard.disk.GIB, 80*guard.disk.GIB]
        with self.assertRaises(guard.disk.LowSpace):
            guard.run_test(command, folder, create_output=True)
        self.assertFalse(folder.exists())
        self.assertEqual(guard.run_test(command, folder, create_output=True), 0)
        self.assertEqual(json.loads((folder / "command.json").read_text()), command)
        self.assertEqual(json.loads((folder / "processes.json").read_text())["remaining"], 0)

    def test_lingering_child(self):
        with self.assertRaisesRegex(RuntimeError, "live descendants"):
            self.run_python(self.launcher())
        self.check_empty(True, child=True)


if __name__ == "__main__":
    unittest.main()
