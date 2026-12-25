# 🔨 Building

## What works with this repository alone

The complete C++ code compiles. To **run** the game you also need its content, which is not in the repository. [ASSETS.md](ASSETS.md) explains why and lists what is missing. If you only want to play, take the [release](https://github.com/ablakateam/CHAOS-ZERO-Rainfall/releases).

## You need

* Windows 10 or 11
* Unreal Engine **5.9** from the Epic Games Launcher, with the MetaHuman plugins
* Visual Studio 2022 with *Desktop development with C++* and *Game development with C++*
* PowerShell 7, and Python 3.12 for the tools
* about 40 GB of free space for a package

## Compile

```powershell
git clone https://github.com/ablakateam/CHAOS-ZERO-Rainfall.git
cd CHAOS-ZERO-Rainfall
.\Scripts\Compile.ps1                      # editor target, Development
.\Scripts\Compile.ps1 -Game -Config Shipping
```

`Compile.ps1` looks for the engine in `C:\Program Files\Epic Games\UE_5.9` and `%USERPROFILE%\Epic Games\UE_5.9`. Another place: `-Engine D:\UE_5.9`.

Some warnings are errors here, above all *declaration hides…*. Give a new local name the number of the version you work on.

## Package

With the content in place:

```powershell
.\Scripts\Package.ps1 -Config Shipping
```

The game lands in `Builds\RainfallR13\Shipping\Windows`. `Package.ps1` cooks, puts the C++ runtime beside the exe and stops if a material fell back to the default one.

## Make the release files

```powershell
winget install JRSoftware.InnoSetup 7zip.7zip
$env:ISCC = "${env:ProgramFiles(x86)}\Inno Setup 6\ISCC.exe"
python Scripts\Release13.py --package Builds\RainfallR13\Shipping\Windows
```

This makes, in `Saved\Release13\local\Upload`:

| File | |
|---|---|
| `CHAOS-ZERO-Beta1.7z.001`, `.002` … | the game in volumes below 2 GiB, the limit of GitHub |
| `CHAOS-ZERO-Beta1-Setup.exe` | the installer. It knows the SHA-256 of every volume, takes them from its own folder or downloads them |
| `SHA256SUMS.txt` | checksums for players |

The installer is `Installer\ChaosZero.iss`, its texts are in `Installer\Text`, its pictures come from `Installer\Art.py`. To try a download without publishing anything, serve the folder yourself:

```powershell
python -m http.server 8013 --bind 127.0.0.1 --directory Saved\Release13\local\Upload
# copy Setup.exe somewhere else, then
.\CHAOS-ZERO-Beta1-Setup.exe /BaseUrl=http://127.0.0.1:8013
```

## Useful flags of the game

| Flag | |
|---|---|
| `-ZeroWindow7 -windowed -ResX=1600 -ResY=900` | start in a window |
| `-ZeroTrack=0..8` | music: 0 all, 1 to 8 one track |
| `-RenderOffscreen` | no window at all, for tests |

The game starts with DirectX 11. DirectX 12 is not tested.
