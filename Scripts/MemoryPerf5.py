"""Read the OS high-water mark on Verify's own Shipping child, on the existing GPU cadence."""
import ctypes as c
from ctypes import wintypes as w
import os, hashlib
from pathlib import Path
import win32api, win32process, pywintypes


def payload(folder):
    result = {}
    child = folder/'CHAOS_ZERO/Binaries/Win64/CHAOS_ZERO-Win64-Shipping.exe'
    files = [folder/'CHAOS_ZERO.exe', child]
    for group in ('Paks','Attract5'):
        files.extend(sorted(p for p in (folder/'CHAOS_ZERO/Content'/group).rglob('*') if p.is_file()))
    for path in files:
        if not path.resolve().is_relative_to(folder.resolve()):
            raise ValueError('Unexpected payload link')
        with path.open('rb') as f:
            result[path.relative_to(folder).as_posix()] = hashlib.file_digest(f,'sha256').hexdigest()
    return result


class Entry(c.Structure):
    _fields_ = [('size', w.DWORD), ('usage', w.DWORD), ('pid', w.DWORD), ('heap', c.c_size_t),
                ('mid', w.DWORD), ('threads', w.DWORD), ('parent', w.DWORD), ('base', w.LONG),
                ('flags', w.DWORD), ('name', w.WCHAR * 260)]


def child(exe):
    api = c.WinDLL("kernel32", use_last_error=True)
    api.CreateToolhelp32Snapshot.argtypes = [w.DWORD, w.DWORD]
    api.CreateToolhelp32Snapshot.restype = w.HANDLE
    api.CloseHandle.argtypes = [w.HANDLE]
    for func in (api.Process32FirstW, api.Process32NextW):
        func.argtypes = [w.HANDLE, c.POINTER(Entry)]
    snapshot = api.CreateToolhelp32Snapshot(2, 0)
    if snapshot == w.HANDLE(-1).value:
        raise c.WinError(c.get_last_error())
    try:
        entry = Entry(size=c.sizeof(Entry))
        found = api.Process32FirstW(snapshot, c.byref(entry))
        procs = {}
        while found:
            procs[entry.pid] = (entry.parent, entry.name.casefold())
            found = api.Process32NextW(snapshot, c.byref(entry))
    finally:
        api.CloseHandle(snapshot)
    image = exe.parent/'CHAOS_ZERO/Binaries/Win64/CHAOS_ZERO-Win64-Shipping.exe'
    matches = [pid for pid,(parent,name) in procs.items() if name == image.name.casefold()
               and procs.get(parent) == (os.getpid(), exe.name.casefold())]
    if len(matches) != 1:
        return None
    handle = win32api.OpenProcess(0x410, False, matches[0])  # QUERY_INFORMATION | VM_READ
    try:
        if Path(win32process.GetModuleFileNameEx(handle, 0)).resolve() != image.resolve():
            return None
        return matches[0], procs[matches[0]][0], int(win32process.GetProcessMemoryInfo(handle)['PeakWorkingSetSize'])
    finally:
        handle.Close()


def poll(exe, stats, elapsed):
    try:
        result = child(exe)
    except (OSError, pywintypes.error, KeyError) as error:
        stats['last_error'] = type(error).__name__
        return
    if not result:
        return
    pid, parent, peak = result
    if stats.setdefault('pid', pid) != pid:
        stats['ambiguous'] = True
        return
    stats.update(launcher_pid=parent, samples=stats.get('samples',0)+1, last_sample_s=round(elapsed,3),
                 peak_working_set_bytes=max(peak, stats.get('peak_working_set_bytes',0)))
