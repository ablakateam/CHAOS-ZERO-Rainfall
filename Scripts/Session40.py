"""Bind closed Verify.py or CheckBoot.ps1 runs to a build, without starting any game."""
import argparse
import hashlib
import json
import os
import re
import stat
import subprocess
import sys
from datetime import datetime, timezone
from pathlib import Path
from xml.etree import ElementTree

ROOT = Path(__file__).resolve().parents[1]
ENGINE_EXE = 'CHAOS_ZERO/Binaries/Win64/CHAOS_ZERO-Win64-Shipping.exe'


def require(condition, message):
    if not condition:
        raise ValueError(message)


def load(path):
    return json.loads(path.read_text(encoding='utf-8-sig'))


def git(*args):
    return subprocess.check_output(['git', *args], cwd=ROOT, text=True).strip()


def commit(ref):
    return git('rev-parse', '--verify', '--end-of-options', ref+'^{commit}')


DEV_EXE = "CHAOS_ZERO/Binaries/Win64/CHAOS_ZERO.exe"


def build_files(package, executable=ENGINE_EXE):
    paks = package/'CHAOS_ZERO/Content/Paks'
    content = sorted(p for p in paks.iterdir() if p.is_file() and p.suffix in ('.pak', '.ucas', '.utoc'))
    require({p.suffix for p in content} == {'.pak', '.ucas', '.utoc'}, 'Incomplete packaged content')
    return [package/'CHAOS_ZERO.exe', package/executable, *content]


def identity(folder, revision, source, cook, start, shipping=False):
    config, executable = ('Development', DEV_EXE) if revision in ('R2','R3') and not shipping else ('Shipping', ENGINE_EXE)
    package = ROOT/f'Builds/Rainfall{revision}/{config}/Windows'
    if (folder/'command.json').is_file():
        cmd = load(folder/'command.json')
        require(Path(cmd[0]).resolve() == (package/'CHAOS_ZERO.exe').resolve(), 'Run used a different package')
        require('-RenderOffscreen' in cmd and '-d3d11' in cmd, 'Unexpected renderer or display mode')
        binding = 'CheckBoot.ps1 command.json' if '-ZeroBoot' in cmd else 'Verify.py command.json'
    else:
        require((folder/'boot.txt').is_file(), 'No Verify.py command or boot record')
        binding = 'CheckBoot.ps1 revision supplied by operator'
    files = {}
    for file in build_files(package, executable):
        stat = file.stat()
        require(stat.st_size > 0 and stat.st_mtime <= start.timestamp(), f'Empty or newer than run: {file}')
        with file.open('rb') as data:
            files[file.relative_to(package).as_posix()] = hashlib.file_digest(data, 'sha256').hexdigest()
        require(file.stat().st_mtime_ns == stat.st_mtime_ns, f'Changed while hashing: {file}')
    return dict(source=source, cook=cook, files=files, revision=revision, binding=binding,
                provenance='Operator-supplied build and cook commits. Artifacts hashed after exit, with modification times checked against process start.')


def display_events(start, end):
    import win32evtlog as evt
    # EvtQuery uses UTC. Fail on access errors instead of counting them as zero.
    def utc(value):
        return value.astimezone(timezone.utc).strftime('%Y-%m-%dT%H:%M:%S.%fZ')
    query = ("*[System[Provider[@Name='Display' or @Name='nvlddmkm'] and "
             f"TimeCreated[@SystemTime>='{utc(start)}' and @SystemTime<='{utc(end)}']]]")
    stream = evt.EvtQuery('System', evt.EvtQueryChannelPath | evt.EvtQueryReverseDirection, query)
    records = []
    try:
        while batch := evt.EvtNext(stream, 64):
            for item in batch:
                xml = ElementTree.fromstring(evt.EvtRender(item, evt.EvtRenderEventXml))
                system = xml.find('{*}System')
                records.append(dict(id=system.findtext('{*}EventID'), provider=system.find('{*}Provider').get('Name'),
                                    utc=system.find('{*}TimeCreated').get('SystemTime')))
    finally:
        stream.Close()
    return records


def kernel_reports(start, end):
    root = Path(os.environ['ProgramData'])/'Microsoft/Windows/WER'
    reports = set()
    for queue in ('ReportQueue', 'ReportArchive'):
        for p in (root/queue).iterdir():
            if re.match(r'^Kernel_(116|117|141)_', p.name, re.I):
                info = p.stat()
                created = info.st_birthtime if hasattr(info, 'st_birthtime') else info.st_ctime
                if start.timestamp() <= created <= end.timestamp():
                    reports.add(p.name)
    return sorted(reports)


def publish(folder, filename, data, preview):
    path = folder/filename
    if preview:
        print(filename, json.dumps(data, indent=2))
    elif path.exists():
        require(load(path) == data, f'Existing {path} differs, preserved')
    else:
        with path.open('x', encoding='utf-8') as target:
            json.dump(data, target, indent=2)
            target.write('\n')


def frame_identity(path):
    info = path.lstat()
    require(stat.S_ISREG(info.st_mode) and info.st_nlink == 1
            and not info.st_file_attributes & stat.FILE_ATTRIBUTE_REPARSE_POINT
            and path.resolve(strict=True) == path, 'Linked scratch frame')
    return [info.st_size, info.st_mtime_ns, info.st_ino]


def scratch_manifest(folder, revision):
    files = {}
    for path in folder.iterdir():
        if not re.fullmatch(r'frame_[0-9]{5}\.(jpg|png)', path.name):
            continue
        files[path.name] = frame_identity(path)
    return dict(tag=folder.name, revision=revision, discard=True, files=files)


def release_scratch_frames(folder, revision):
    """Only disposable, explicitly opted-in movie diagnostics have this marker."""
    marker = folder/'scratch-frames.json'
    receipt = folder/'scratch-released.json'
    if not folder.name.startswith('Scratch_') or not marker.is_file() or receipt.exists():
        return
    from TestProcesses import exclusive_test
    with exclusive_test():
        require(folder.parent == ROOT/'Tests' and folder.resolve(strict=True) == folder
                and marker.resolve(strict=True) == marker, 'Redirected scratch folder or marker')
        flags = load(folder/'command.json')
        require('-ZeroMovie' in flags and '-ZeroDir='+str(folder) in flags, 'Not a scratch movie')
        require(not git('ls-files', '--', 'Tests/'+folder.name), 'Tracked scratch files')
        manifest = scratch_manifest(folder, revision)
        require(load(marker) == manifest, 'Changed scratch files or marker')
        frames = manifest['files']
        for name, identity in frames.items():
            path = folder/name
            require(frame_identity(path) == identity, 'Scratch frame changed during cleanup')
            path.unlink()
        result = dict(frames=len(frames), bytes=sum(data[0] for data in frames.values()))
        with receipt.open('x', encoding='utf-8') as out:
            json.dump(result, out)
        print(folder.name, 'released scratch frames', result)


def record(tag, args, source, cook):
    require(re.fullmatch(r'[A-Za-z0-9_-]+', tag), 'Invalid tag')
    folder = ROOT/'Tests'/tag
    process = load(folder/'processes.json')
    start, end = [datetime.fromisoformat(process[k]) for k in ('started', 'finished')]
    require(start.tzinfo and end.tzinfo and start < end, 'Invalid process interval')
    events = display_events(start, end)
    reports = kernel_reports(start, end)
    health = dict(revision=args.revision, start=process['started'], end=process['finished'],
                  driverEvents=len(events), newLiveKernelReports=len(reports),
                  remaining=process['remaining'], forced=process['forced_cleanup'],
                  game_processes_after=process['game_processes_after'], exit=process.get('exit'),
                  display_events=events, kernel_reports=reports,
                  scope='Process interval only. Retrospective System Display/nvlddmkm and retained WER 116/117/141 creation times. Late or purged reports may be absent.')
    publish(folder, 'health.json', health, args.preview)
    ident = identity(folder, args.revision, source, cook, start, args.shipping)
    if args.shipping:
        require(args.revision in ('R2','R3') and ident['binding'] == 'CheckBoot.ps1 command.json', 'Rainfall boot only')
        ident['config'] = 'Shipping'
    publish(folder, 'identity.json', ident, args.preview)
    print(tag, 'source', source[:12], 'cook', cook[:12], 'runtime', ident['files'][DEV_EXE if args.revision in ('R2','R3') and not args.shipping else ENGINE_EXE][:16],
          'remaining', health['remaining'], 'driver events', len(events), 'kernel reports', len(reports),
          'exit', health['exit'])
    require(not any(health[k] for k in ('remaining', 'forced', 'game_processes_after',
                                         'driverEvents', 'newLiveKernelReports')), 'Inspect health.json before further runs')
    if health['exit'] == 0 and not args.preview:
        release_scratch_frames(folder, args.revision)
    return health['exit'] == 0


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('tags', nargs='+')
    parser.add_argument('--source', required=True, help='Actual source commit used to build this executable')
    parser.add_argument('--cook', help='Actual cook commit if different from source')
    parser.add_argument('--revision', choices=('38','39','40','41','R2','R3'), default='40')
    parser.add_argument('--shipping', action='store_true', help='R2 Shipping startup check')
    parser.add_argument('--preview', action='store_true', help='Print JSON without writing any files')
    args = parser.parse_args()
    source = commit(args.source)
    cook = commit(args.cook) if args.cook else source
    require(cook == source or not git('diff', '--name-only', cook, source, '--', 'Content', 'Config', '*.uproject'),
            'Source and cook disagree on content, config or project')
    passed = [record(tag, args, source, cook) for tag in args.tags]
    return 0 if all(passed) else 1


if __name__ == '__main__':
    try:
        sys.exit(main())
    except (OSError, ValueError, KeyError, subprocess.CalledProcessError) as exc:
        sys.exit(str(exc))
