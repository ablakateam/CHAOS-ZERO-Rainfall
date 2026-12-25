"""Read device and Windows job GPU usage on the same adapter and QPC timeline.

Uses the installed NVIDIA driver and Windows GDI only. No command-line helper,
screen capture, rendering device, global counter configuration or settings.
"""
from contextlib import ExitStack
import csv
import ctypes as c
import hashlib
import json
from pathlib import Path
import threading
import time

import win32api
import win32con
import win32event
import win32job


# SDK shared/d3dkmthk.h, Windows x64. All structures use native alignment.
U32, U64, Ptr = c.c_uint32, c.c_uint64, c.c_void_p


class OpenDisplay(c.Structure):
    _fields_ = [('name', c.c_wchar * 32), ('adapter', U32), ('luid', U32 * 2), ('source', U32)]


class AdapterInfo(c.Structure):
    _fields_ = [('adapter', U32), ('kind', U32), ('data', Ptr), ('length', U32)]


class ProcessStats(c.Structure):
    # D3DKMT_QUERYSTATISTICS_PROCESS_SEGMENT_GROUP=9. Local segment group 0.
    # The first three fields of the result union are Budget, Requested, Usage.
    _fields_ = [('kind', U32), ('luid', U32 * 2), ('process', Ptr), ('budget', U64),
                ('requested', U64), ('usage', U64), ('rest', c.c_byte * 752), ('group', U32)]


def check(result, name):
    if result:
        raise RuntimeError(f'{name} failed 0x{result & 0xffffffff:08X}')


def qpc():
    now = U64()
    if not c.windll.kernel32.QueryPerformanceCounter(c.byref(now)):
        raise c.WinError()
    return now.value


def frequency():
    hz = U64()
    if not c.windll.kernel32.QueryPerformanceFrequency(c.byref(hz)):
        raise c.WinError()
    return hz.value


class Adapter(ExitStack):
    def __enter__(self):
        try:
            self.open_device()
            return self
        except BaseException:
            self.close()
            raise

    def open_device(self):
        if (c.sizeof(Ptr), c.sizeof(OpenDisplay), c.sizeof(AdapterInfo), c.sizeof(ProcessStats)) != (8, 80, 24, 0x328):
            raise RuntimeError('VRAM telemetry requires Windows x64 ABI')
        self.gdi = c.WinDLL('gdi32.dll', winmode=0x800)
        self.nv = c.WinDLL('nvml.dll', winmode=0x800)
        # Select the tested primary panel's adapter. Never combine whole-device
        # accounting from one GPU with process accounting from a different one.
        display = OpenDisplay(r'\\.\DISPLAY1')
        check(self.gdi.D3DKMTOpenAdapterFromGdiDisplayName(c.byref(display)), 'open DISPLAY1')
        self.adapter = U32(display.adapter)
        self.callback(self.gdi.D3DKMTCloseAdapter, c.byref(self.adapter))
        address = (U32 * 3)()
        query = AdapterInfo(self.adapter.value, 6, c.addressof(address), c.sizeof(address))
        check(self.gdi.D3DKMTQueryAdapterInfo(c.byref(query)), 'PCI address')
        pci = '0000:%02x:%02x.%x' % tuple(address)
        check(self.nv.nvmlInit_v2(), 'NVML init')
        self.callback(self.nv.nvmlShutdown)
        self.device = Ptr()
        check(self.nv.nvmlDeviceGetHandleByPciBusId_v2(pci.encode('ascii'), c.byref(self.device)), 'NVML adapter')
        name = c.create_string_buffer(128)
        check(self.nv.nvmlDeviceGetName(self.device, name, len(name)), 'device name')
        self.info = dict(pci=pci, name=name.value.decode('ascii'), luid=list(display.luid),
                         total_bytes=self.memory()[0])
        self.luid = display.luid
        if self.query(int(win32api.GetCurrentProcess())) is None:
            raise RuntimeError('No WDDM context for local adapter')

    def memory(self):
        values = (U64 * 3)()
        check(self.nv.nvmlDeviceGetMemoryInfo(self.device, c.byref(values)), 'NVML memory')
        return values[0], values[2]  # total, used

    def query(self, handle):
        query = ProcessStats(kind=9, luid=self.luid, process=handle)
        status = self.gdi.D3DKMTQueryStatistics(c.byref(query))
        if status & 0xffffffff == 0xc000000d:
            # STATUS_INVALID_PARAMETER also occurs on processes without
            # a WDDM context. Preserve as unavailable rather than claiming 0.
            return None
        check(status, 'D3DKMT process segment group')
        return query.usage


def digest(path):
    with path.open('rb') as f:
        return hashlib.file_digest(f, 'sha256').hexdigest()


def members(job):
    return win32job.QueryInformationJobObject(job, win32job.JobObjectBasicProcessIdList)


class Sampler:
    """A reader thread in the runner. Only PIDs still assigned to its private job count."""
    period = .040
    baseline_s = 1.0
    tail_s = .50

    def __init__(self, out, job):
        self.out, self.job = out, job
        self.worker = threading.Thread(name='WO7 GPU accounting', target=self._run)
        self.ready = threading.Event()
        self.stop = threading.Event()
        self.error = None
        self.launch = self.end = None
        self.live = {}
        self.csv = out/'vram7.csv'
        self.meta = out/'vram7.json'
        self.info = dict(hz=frequency(), cadence_s=self.period, pids=[], images={}, samples=0,
                         process_query='D3DKMTQueryStatistics PROCESS_SEGMENT_GROUP LOCAL',
                         device_query='NVML used', units='bytes', sampler_sha256=digest(Path(__file__)))

    def raise_if_failed(self):
        if self.error is not None:
            raise RuntimeError('GPU sampler failed: '+str(self.error)) from self.error

    def start(self):
        self.worker.start()
        if not self.ready.wait(15):
            raise TimeoutError('GPU baseline timeout')
        self.raise_if_failed()
        self.launch = qpc()

    def finish(self):
        self.end = qpc()
        try:
            if self.worker.ident is not None and self.ready.is_set() and self.error is None:
                self.worker.join(self.tail_s)
        finally:
            self.stop.set()
            if self.worker.ident is not None:
                self.worker.join()
        self.raise_if_failed()
        self.info.update(launch_qpc=self.launch, empty_qpc=self.end, csv_sha256=digest(self.csv))
        with self.meta.open('x', encoding='utf-8') as f:
            json.dump(self.info, f, indent=2)
            f.write('\n')
        return dict(samples=self.info['samples'], metadata_sha256=digest(self.meta))

    def _usage(self, adapter):
        pids = set(members(self.job))
        for pid in self.live.keys() - pids:
            self.live.pop(pid).Close()
        result = {}
        for pid in sorted(pids):
            if pid not in self.live:
                try:
                    handle = win32api.OpenProcess(win32con.PROCESS_QUERY_INFORMATION | win32con.SYNCHRONIZE,
                                                  False, pid)
                except Exception:
                    if pid in members(self.job):
                        raise
                    continue
                if not win32job.IsProcessInJob(handle, self.job):
                    handle.Close()
                    continue
                self.live[pid] = handle
                self.info['pids'].append(pid)
                name, length = c.create_unicode_buffer(32768), U32(32768)
                if c.windll.kernel32.QueryFullProcessImageNameW(Ptr(int(handle)), 0, name, c.byref(length)):
                    self.info['images'][pid] = Path(name.value).name
            handle = self.live[pid]
            try:
                result[pid] = adapter.query(int(handle))
            except RuntimeError:
                # The game can exit between enumeration and the kernel query.
                if win32event.WaitForSingleObject(handle, 0) != win32event.WAIT_OBJECT_0:
                    raise
        return result

    def _run(self):
        try:
            with Adapter() as adapter, self.csv.open('x', encoding='ascii', newline='') as f:
                self.info['adapter'] = adapter.info
                writer = csv.writer(f)
                writer.writerow(('begin_qpc','qpc','end_qpc','utc_ns','device_bytes','job_bytes','pid_bytes'))
                first = target = time.monotonic()
                while not self.stop.is_set():
                    begin = qpc()
                    utc = time.time_ns()
                    _, device = adapter.memory()
                    per_pid = self._usage(adapter)
                    end = qpc()
                    total = sum(value for value in per_pid.values() if value is not None)
                    writer.writerow((begin,(begin+end)//2,end,utc,device,total,
                                     '|'.join(f'{pid}:{value if value is not None else "na"}'
                                              for pid,value in per_pid.items())))
                    f.flush()
                    self.info['samples'] += 1
                    now = time.monotonic()
                    if now - first >= self.baseline_s:
                        self.ready.set()
                    # Do not fake catch-up samples after a stalled driver call.
                    target = max(target+self.period, now+.001)
                    self.stop.wait(target-now)
        except BaseException as error:
            self.error = error
        finally:
            self.ready.set()
            for handle in self.live.values():
                handle.Close()
            self.live.clear()
