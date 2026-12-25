"""Turns a checked Shipping package into the files of a public release.

  python Scripts/Release13.py H13xx            payload, archive volumes, Setup.exe, checksums
  python Scripts/Release13.py --package DIR    the same for any Shipping package
  Add --setup to make only Setup.exe and the checksums again.

Everything lands in Saved/Release13/<candidate or local>/Upload. Nothing is sent anywhere.
"""
import argparse, hashlib, os, re, shutil, subprocess, sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
PLACE = ROOT / 'Release' if (ROOT / 'Release/Installer').is_dir() else ROOT   # studio or public repository
STEM, LABEL, FILE_VERSION = 'CHAOS-ZERO-Beta1', 'Beta 1', '0.13.0.1'
VOLUME = 1_900_000_000          # GitHub refuses an asset of 2 GiB or more
SEVEN = Path(os.environ.get('SEVENZIP', r'C:\Program Files\7-Zip\7z.exe'))
ISCC = Path(os.environ.get('ISCC', ROOT / 'Saved/Tools/InnoSetup6/ISCC.exe'))

# What a player gets. Launchers for our own diagnostics, notes and symbols stay in the studio.
TOP = {'CHAOS_ZERO.exe', 'CHAOS_ZERO', 'Engine'}
DROP = re.compile(r'\.(pdb|cmd|bat|log|debug)$|d3d12SDKLayers\.dll$|vc_redist\.arm64\.exe$|(^|/)(Manifest_.*\.txt|Saved)(/|$)', re.I)


def sha(path):
    h = hashlib.sha256()
    with open(path, 'rb') as f:
        while block := f.read(1 << 22):
            h.update(block)
    return h.hexdigest()


def stage(package, payload):
    if payload.exists():
        shutil.rmtree(payload)
    payload.mkdir(parents=True)
    for src in sorted(package.rglob('*')):
        rel = src.relative_to(package)
        if src.is_dir() or DROP.search(rel.as_posix()):
            continue
        if rel.parts[0] not in TOP and rel.suffix.lower() != '.dll':
            continue
        dst = payload / rel
        dst.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(src, dst)
    lic = payload / 'Licenses'
    lic.mkdir()
    for f in (ROOT / 'Content/Zero/UI/Fonts').rglob('OFL.txt'):
        shutil.copy2(f, lic / f'OFL-{f.parent.name}.txt')
    roboto = ROOT / 'Tests/RobotoLicense.txt'
    if roboto.is_file():
        shutil.copy2(roboto, lic / 'Roboto.txt')
    text = PLACE / 'Installer/Text'
    shutil.copy2(PLACE / 'THIRD_PARTY.md', lic / 'THIRD_PARTY.md')
    for lang in ('en', 'ru'):
        shutil.copy2(text / f'License-{lang}.txt', lic / f'CHAOS-ZERO-{lang}.txt')
        shutil.copy2(text / f'Before-{lang}.txt', payload / f'READ-ME-{lang}.txt')
    files = [p for p in payload.rglob('*') if p.is_file()]
    big = [p for p in files if p.stat().st_size == 0]
    if big or not (payload / 'CHAOS_ZERO.exe').is_file():
        sys.exit(f'Incomplete payload {big}')
    print(f'payload {len(files)} files {sum(p.stat().st_size for p in files):,} bytes')


def main():
    a = argparse.ArgumentParser()
    a.add_argument('candidate', nargs='?', default='local')
    a.add_argument('--package', type=Path)
    a.add_argument('--setup', action='store_true')
    a.add_argument('--repo')
    args = a.parse_args()
    package = args.package or ROOT / f'Builds/RainfallR13/Candidates/{args.candidate}/Shipping/Windows'
    base = ROOT / f'Saved/Release13/{args.candidate}'
    payload, upload = base / 'Payload', base / 'Upload'
    if not args.setup:
        if not package.is_dir():
            sys.exit(f'No package {package}')
        stage(package, payload)
        upload.mkdir(parents=True, exist_ok=True)
        for old in upload.iterdir():
            old.unlink()
        # The containers are compressed already: a fast setting, volumes under the limit of GitHub.
        subprocess.run([SEVEN, 'a', '-t7z', '-mx=3', '-m0=lzma2', '-ms=off', '-mmt=on', f'-v{VOLUME}b', '-bso0', '-bsp0',
                        str(upload / f'{STEM}.7z'), '.'], cwd=payload, check=True)
        subprocess.run([SEVEN, 't', '-bso0', '-bsp0', str(upload / f'{STEM}.7z.001')], check=True)
    volumes = sorted(upload.glob(f'{STEM}.7z.*'))
    if not volumes or any(v.stat().st_size >= 2 << 30 for v in volumes):
        sys.exit('Volumes missing or too large')
    unpacked = sum(p.stat().st_size for p in payload.rglob('*') if p.is_file())
    download = sum(v.stat().st_size for v in volumes)
    sums = {v.name: sha(v) for v in volumes}
    lines = [f'#define Parts {len(volumes)}', f'#dim Hashes[{len(volumes) + 1}]']
    lines += [f'#define Hashes[{i}] "{sums[v.name]}"' for i, v in enumerate(volumes, 1)]
    lines += [f'#define Unpacked "{unpacked}"', f'#define Download "{download}"',
              f'#define UnpackedText "{unpacked / 1e9:.1f}"', f'#define DownloadText "{download / 1e9:.1f}"']
    (PLACE / 'Installer/Payload.iss').write_text('\n'.join(lines) + '\n', encoding='ascii', newline='\r\n')
    command = [str(ISCC), '/Qp', f'/O{upload}', f'/DLabel={LABEL}', f'/DFileVersion={FILE_VERSION}', f'/DStem={STEM}']
    if args.repo:
        command.append(f'/DRepo={args.repo}')
    subprocess.run(command + [str(PLACE / 'Installer/ChaosZero.iss')], check=True)
    setup = upload / f'{STEM}-Setup.exe'
    sums[setup.name] = sha(setup)
    (upload / 'SHA256SUMS.txt').write_text(''.join(f'{v}  {k}\n' for k, v in sums.items()), encoding='ascii', newline='\n')
    for p in sorted(upload.iterdir()):
        print(f'{p.stat().st_size:>13,}  {p.name}')


main()
