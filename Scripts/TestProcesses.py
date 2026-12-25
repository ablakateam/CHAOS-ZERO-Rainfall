"""Windows process ownership for packaged CHAOS ZERO tests. No game starts on --check."""
import json
import subprocess
import sys
import time
from contextlib import contextmanager
from datetime import datetime
from pathlib import Path

import win32api
import win32con
import win32event
import win32job
import win32process
import win32ts
import winerror
import DiskBudget as disk
import LocalQA


def game_processes():
    return {pid: name for _, pid, name, _ in win32ts.WTSEnumerateProcesses(None, 1, 0)
            if name.lower() == "chaos_zero.exe" or name.lower().startswith("chaos_zero-win64-")}


@contextmanager
def exclusive_test():
    # The mutex and job handles are private to this runner, never inherited.
    lock = win32event.CreateMutex(None, False, r"Local\CHAOS_ZERO_PackagedTest")
    try:
        if win32api.GetLastError() == winerror.ERROR_ALREADY_EXISTS:
            raise RuntimeError("Another CHAOS ZERO test is in progress")
        running = game_processes()
        if running:
            raise RuntimeError(f"Game already running, left untouched: {running}")
        yield
    finally:
        lock.Close()


def start_in_job(job, command):
    limits = win32job.QueryInformationJobObject(job, win32job.JobObjectExtendedLimitInformation)
    limits["BasicLimitInformation"]["LimitFlags"] |= win32job.JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE
    win32job.SetInformationJobObject(job, win32job.JobObjectExtendedLimitInformation, limits)
    startup = win32process.STARTUPINFO()
    startup.dwFlags = win32process.STARTF_USESHOWWINDOW
    startup.wShowWindow = win32con.SW_HIDE
    process, thread, pid, _ = win32process.CreateProcess(
        command[0], subprocess.list2cmdline(command), None, None, False,
        win32process.CREATE_SUSPENDED | win32process.CREATE_NO_WINDOW,
        None, str(Path(command[0]).parent), startup)
    try:
        # Do not let the bootstrap spawn the actual game outside our job.
        win32job.AssignProcessToJobObject(job, process)
        win32process.ResumeThread(thread)
        return process, pid
    except BaseException:
        win32process.TerminateProcess(process, 1)
        win32event.WaitForSingleObject(process, 5000)
        process.Close()
        raise
    finally:
        thread.Close()


def job_counts(job):
    return win32job.QueryInformationJobObject(job, win32job.JobObjectBasicAccountingInformation)


def job_members(job):
    """Keep executable names only for PIDs assigned to this job."""
    current = win32job.QueryInformationJobObject(job, win32job.JobObjectBasicProcessIdList)
    names = {pid: name for _, pid, name, _ in win32ts.WTSEnumerateProcesses(None, 1, 0)
             if pid in current}
    return [{"pid": pid, "image": names.get(pid, "<exited>")} for pid in current]


def wait_empty(job, seconds):
    deadline = time.monotonic() + seconds
    while job_counts(job)["ActiveProcesses"]:
        if time.monotonic() >= deadline:
            return False
        time.sleep(0.05)
    return True


def run_test(command, out, *, timeout=440, sample=None, create_output=False, telemetry7=False):
    if Path(command[0]).name.casefold().startswith('chaos_zero'):
        flags = {arg.casefold() for arg in command[1:]}
        switches = {flag.partition('=')[0] for flag in flags}
        if not {'-renderoffscreen', '-d3d11'} <= flags or switches.intersection({
                '-dx12', '-d3d12', '-vulkan', '-fullscreen', '-forceresolutionfullscreen',
                '-forcerhi', '-execcmds', '-norenderoffscreen'}):
            raise ValueError('Packaged tests require -RenderOffscreen -d3d11 without overrides')
    with exclusive_test():
        space = disk.preflight(out, disk.estimate(command))
        if create_output:
            out.mkdir(exist_ok=False)
            (out / "command.json").write_text(json.dumps(command, indent=2), encoding="utf-8")
        actual = LocalQA.prepare(command, out)
        job = win32job.CreateJobObject(None, "")
        process = None
        monitor7 = None
        report = {"started": datetime.now().astimezone().isoformat(), "forced_cleanup": False, "exit": None,
                  "disk": space}
        try:
            if actual != command:
                report.update(verified_copy="local-qa.json", executed_executable=actual[0])
            if telemetry7:
                from Vram7 import Sampler
                monitor7 = Sampler(out, job)
                monitor7.start()
            process, report["pid"] = start_in_job(job, actual)
            deadline = time.monotonic() + timeout
            next_check = time.monotonic() + disk.POLL_SECONDS
            while win32event.WaitForSingleObject(process, 0) == win32event.WAIT_TIMEOUT:
                now = time.monotonic()
                if now >= deadline:
                    raise TimeoutError("Packaged test timed out")
                if now >= next_check:
                    disk.monitor(out, space)
                    next_check = now + disk.POLL_SECONDS
                if monitor7 is not None:
                    monitor7.raise_if_failed()
                if sample:
                    sample()
                win32event.WaitForSingleObject(process, 550 if sample else 100)
            report["exit"] = win32process.GetExitCodeProcess(process)
            if not wait_empty(job, 5):
                raise RuntimeError("Test launcher exited with live descendants")
        finally:
            try:
                if job_counts(job)["ActiveProcesses"]:
                    report["forced_cleanup"] = True
                    # Diagnostics must never stand between the guard and cleanup.
                    try:
                        report["members_before_cleanup"] = job_members(job)
                    except Exception as error:
                        report["member_query_error"] = type(error).__name__
                    finally:
                        win32job.TerminateJobObject(job, 1)
                    wait_empty(job, 5)
                counts = job_counts(job)
                report.update(total=counts["TotalProcesses"], remaining=counts["ActiveProcesses"])
            finally:
                try:
                    # Stop and join the reader before releasing its job handle.
                    if monitor7 is not None:
                        report["vram7"] = monitor7.finish()
                except Exception as error:
                    report["vram7_error"] = str(error)
                finally:
                    job.Close()
                    if process is not None:
                        process.Close()
            report["finished"] = datetime.now().astimezone().isoformat()
            report["game_processes_after"] = game_processes()
            (out / "processes.json").write_text(json.dumps(report, indent=2), encoding="utf-8")
            if report["remaining"] or report["game_processes_after"]:
                raise RuntimeError(f"Processes still running. Check {out / 'processes.json'}")
            if "vram7_error" in report:
                raise RuntimeError(report["vram7_error"])
        return report["exit"]


if __name__ == "__main__":
    if sys.argv[1:] == ["--check"]:
        try:
            with exclusive_test():
                print("CHAOS ZERO: no packaged game or active test runner")
                free = disk.free_bytes(Path(__file__).resolve().parents[1] / "Tests")
                print(f"Tests volume {free/disk.GIB:.1f} GiB free")
        except RuntimeError as error:
            sys.exit(str(error))
    elif len(sys.argv) >= 5 and sys.argv[1] == "--boot":
        folder = Path(sys.argv[2])
        code = run_test(sys.argv[3:], folder, timeout=90)
        (folder / "exit.txt").write_text(str(code))
        sys.exit(code)
    else:
        sys.exit("Use --check or run CheckBoot.ps1")
