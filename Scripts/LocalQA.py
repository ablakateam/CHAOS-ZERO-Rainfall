"""One Windows application path for unattended Development packages.

Caller holds TestProcesses.exclusive_test for preparation and the whole run.
The runner has no administrative privileges and never edits firewall policy.
"""
import hashlib
import json
from pathlib import Path
import re
import shutil
import stat
import tempfile

import DiskBudget as disk

BUILDS = Path(__file__).resolve().parents[1] / 'Builds'
CHILD = 'CHAOS_ZERO/Binaries/Win64/CHAOS_ZERO.exe'
PACKAGED = re.compile(r'Rainfall[0-9R]*/(?:Candidates/[0-9A-Za-z_-]+/)?Development/Windows/CHAOS_ZERO\.exe',re.I)


def ordinary(path):
    info = path.lstat()
    if (getattr(info, 'st_file_attributes', 0) & stat.FILE_ATTRIBUTE_REPARSE_POINT
            or not (stat.S_ISREG(info.st_mode) or stat.S_ISDIR(info.st_mode))):
        raise ValueError(f'Refusing link or special file {path}')


def inventory(folder):
    ordinary(folder)
    result = {}
    # Inspect a directory entry before descending into it, including junctions.
    for p in sorted(folder.iterdir()):
        ordinary(p)
        if p.is_dir():
            result.update({p.name+'/'+k:v for k,v in inventory(p).items()})
        else:
            with p.open('rb') as f:
                result[p.name] = hashlib.file_digest(f, 'sha256').hexdigest()
    return result


def prepare(command, out, builds=BUILDS):
    exe = Path(command[0])
    if not exe.is_relative_to(builds) or not PACKAGED.fullmatch(exe.relative_to(builds).as_posix()):
        return command
    source = exe.parent
    if source.resolve(strict=True) != source or builds.resolve(strict=True) != builds:
        raise ValueError('Archive must be a real folder inside Builds')
    files = inventory(source)
    if CHILD not in files or exe.name not in files:
        raise ValueError('Incomplete Development package')
    owned = builds/'LocalQA'/'Development'
    for parent in (owned.parent,owned):
        parent.mkdir(exist_ok=True)
        ordinary(parent)
    current = owned/'Windows'
    manifest = owned/'cache.json'
    needs_copy = True
    if current.exists():
        ordinary(manifest)
        known = json.loads(manifest.read_bytes())
        if known.get('owner') != 'CHAOS_ZERO.LocalQA.v1' or inventory(current) != known['files']:
            raise ValueError('Preserving unknown or modified LocalQA data, inspect cache')
        needs_copy = known['files'] != files
    if needs_copy:
        size = sum((source/k).stat().st_size for k in files)
        if disk.free_bytes(owned) < max(100*disk.GIB, disk.reserve_bytes()) + size + disk.estimate(command):
            raise disk.LowSpace('Insufficient space for one new Development snapshot')
        if manifest.exists():
            ordinary(manifest)
            if not current.exists():
                raise ValueError('Preserving orphaned LocalQA manifest')
        with tempfile.TemporaryDirectory(dir=owned, prefix='stage-') as tmp:
            stage = Path(tmp)
            if stage.resolve().parent != owned.resolve() or owned.resolve() != owned:
                raise ValueError('Unexpected stage directory')
            copy = stage/'Windows'
            shutil.copytree(source, copy, copy_function=shutil.copyfile)
            if inventory(copy) != files:
                raise ValueError('Source changed during copy')
            state = stage/'cache.json'
            state.write_text(json.dumps(dict(owner='CHAOS_ZERO.LocalQA.v1',files=files)),encoding='utf8')
            # Preserve any old cache until every new file is verified. Only the
            # previously matched, runner-owned copy can retire with this stage.
            old = stage/'previous'
            if current.exists():
                current.rename(old)
            try:
                copy.rename(current)
                state.replace(manifest)
            except OSError:
                if current.exists():
                    current.rename(copy)
                if old.exists():
                    old.rename(current)
                raise
    actual = [str(current/exe.name), *command[1:]]
    record = dict(requested=str(exe), executed=actual, child=str(current/CHILD),
                  copied=needs_copy, sha256=files)
    with (out/'local-qa.json').open('x',encoding='utf8') as f:
        json.dump(record,f,indent=2)
    return actual
