# 🧪 Testing

The Development build can play itself. That is how we find out whether a change broke something, and how all pictures on the front page were taken. The tests need the content, so for now they are mostly here to read.

> [!IMPORTANT]
> Run automatic tests with `-RenderOffscreen -d3d11`, one after another. They need no window and leave the monitor to you.

## The runner

```powershell
python Scripts\TestProcesses.py --check        # is a game or a test still running?
python Scripts\Verify.py Development Test MyFirstRun --revision R13 --size 1600x900
```

`Verify.py CONFIG MODE NAME` starts the game, waits, checks that no process stays behind and writes everything to `Tests\NAME`: `checks.txt` with PASS and FAIL lines, the log, frame times and memory.

| Mode | What it does |
|---|---|
| `Boot` | starts and proves that window, driver and heroes are there |
| `Test` | 103 checks of rules, physics, sound and menus |
| `Keys` | 65 checks with real key presses |
| `Movie` | records a staged film, see below |
| `DuelPerf`, `GamePerf`, `TitlePerf`, `StressPerf` | frame times of the Shipping build |

## Films

`-ZeroWO2=<name>` chooses a film. Each one stages a situation and checks it, and leaves one picture per frame.

| Film | Question |
|---|---|
| `Duel8`, `Echo11` | does a whole match work, with a scripted player? |
| `Fall10` | do six houses lean and fall as they should? |
| `Burial8`, `Death10`, `Kill10`, `Blow12` | is the fall of a fighter right, and does the camera see it? |
| `Edge13` | can debris push somebody out of the map? |
| `Study13` | how do houses fall and break, and would a person in front of them live? `-ZeroManner13=0` to `5` chooses the way |
| `Recall13` | does the flight over a SOLO round show the same round? |
| `Settings13` | does a new resolution apply, ask and stay? |
| `Menu11` | every page of the menu |
| `Alley10`, `Signs9` | the signs, one by one |

A fix is only believed when the film shows the fault without it. For the border of the map:

```powershell
# the old behaviour: must fail
python Scripts\Verify.py Development Movie EdgeOld --revision R13 --size 1600x900 -UseFixedTimeStep -FPS=30 -ZeroWO2=Edge13 -ZeroTake10=0 -ZeroOldEdge13
# the fix: must pass
python Scripts\Verify.py Development Movie EdgeNew --revision R13 --size 1600x900 -UseFixedTimeStep -FPS=30 -ZeroWO2=Edge13 -ZeroTake10=0
```

## Testing by hand

Play. Then tell us with the [forms](https://github.com/ablakateam/CHAOS-ZERO-Rainfall/issues/new/choose). The most useful reports say what you did in the ten seconds before.
