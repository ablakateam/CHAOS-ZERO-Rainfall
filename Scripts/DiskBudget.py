"""Space checks for local QA captures, supervised exports and packaging."""
import argparse
import os
from pathlib import Path
import shutil

GIB = 1024**3
MIB = 1024**2
POLL_SECONDS = 2


def movie_frames(flags):
    for flag in flags:
        if flag.startswith('-zerowo2='):
            return {'still': 8, 'title': 1800, 'probe': 360, 'run': 2700, 'nova': 2700,
                    'destruction': 900, 'echo': 0, 'pulse': 0}.get(flag.split('=',1)[1], 3300)
    # Keep in sync with Proof.cpp, PersonaReel40.inl and Review36.inl.
    if '-zeroambient37' in flags:
        return 270 if '-zeromotion38' in flags else 540
    if '-zeroportrait40' in flags:
        return 204
    if '-zeropersona40' in flags:
        return 360 if '-zeromotion41' in flags else 660
    if '-zeroreel36' in flags:
        for flag, count in (('-zeropose38', 480), ('-zerowet38', 285), ('-zerofx38', 420),
                            ('-zerorooms38', 300), ('-zerodetail37', 330), ('-zeroalternate37', 330)):
            if flag in flags:
                return count  # Include room lane's unsampled frames as headroom.
        return 2370
    if '-zeroreel35' in flags:
        return 900
    if '-zerostudy' in flags:
        return 894
    return 3000  # Time-based movie. The live check also covers variable cadence.


def estimate(command):
    flags = {str(s).lower() for s in command}
    if '-zeromovie' not in flags:
        return GIB if '-zerodemo' in flags else 256 * MIB
    width, height = (3840, 2160) if '-zerouhd' in flags else (1920, 1080)
    for arg in flags:
        key, _, value = arg.partition('=')
        if key == '-resx':
            width = max(width, int(value))
        if key == '-resy':
            height = max(height, int(value))
    # Allow ~2 MiB/1080p for JPEG, raw BGRA plus overhead for either PNG mode.
    bpp = 1 if '-zerojpeg39' in flags else 4
    return movie_frames(flags) * (width * height * bpp + 64 * 1024) + 512 * MIB


def free_bytes(folder):
    folder = Path(folder)
    while not folder.exists() and folder != folder.parent:
        folder = folder.parent
    return shutil.disk_usage(folder).free


def reserve_bytes():
    value = os.environ.get('CHAOS_ZERO_RESERVE_GIB', '32')
    if not value.isdecimal() or int(value) < 1:
        raise ValueError('CHAOS_ZERO_RESERVE_GIB must be a positive integer')
    return int(value) * GIB


class LowSpace(RuntimeError):
    pass


def preflight(folder, expected):
    reserve = reserve_bytes()
    # R4–R7 builds and captures must retain the owner reserve during a take,
    # including child processes monitored by TestProcesses.
    retained = any(part.lower() in ('rainfallr4', 'rainfallr5', 'rainfallr6', 'rainfallr7') or part.lower().startswith(('r4_', 'r5_', 'r6_', 'r7_'))
                   for part in Path(folder).parts)
    if retained:
        reserve = max(reserve, 100 * GIB)
    free = free_bytes(folder)
    if free < expected + reserve:
        raise LowSpace(f'Insufficient space at {folder}. Free {free/GIB:.2f} GiB, '
                       f'estimated output {expected/GIB:.2f} GiB, reserve {reserve/GIB:.0f} GiB. '
                       'Review obsolete scratch takes before retrying.')
    return dict(estimated_bytes=expected, reserve_bytes=reserve, free_start=free,
                free_min=free, stop_below=reserve if retained or reserve >= 100 * GIB else min(reserve // 2, 16 * GIB))


def monitor(folder, status):
    free = free_bytes(folder)
    status['free_min'] = min(free, status['free_min'])
    if free < status['stop_below']:
        status['low_space'] = True
        raise LowSpace(f'Stopping this job at {free/GIB:.2f} GiB free on the output volume')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('output', type=Path)
    parser.add_argument('--build', action='store_true')
    args = parser.parse_args()
    try:
        state = preflight(args.output, 12 * GIB if args.build else 256 * MIB)
    except (ValueError, LowSpace) as error:
        parser.error(str(error))
    print(f"QA disk space {state['free_start']/GIB:.1f} GiB free, "
          f"{state['reserve_bytes']/GIB:.0f} GiB reserve")
