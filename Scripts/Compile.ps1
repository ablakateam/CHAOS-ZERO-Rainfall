# Compiles the C++ code. No content needed.
param(
 [ValidateSet('Development','Shipping')][string]$Config='Development',
 [switch]$Game,
 [string]$Engine=''
)
$ErrorActionPreference='Stop'
. "$PSScriptRoot\Engine.ps1"
$Engine=Find-Engine $Engine
$project=(Resolve-Path "$PSScriptRoot\..\CHAOS_ZERO.uproject").Path
$target=if($Game){'CHAOS_ZERO'}else{'CHAOS_ZEROEditor'}
if(!$Game -and $Config -eq 'Shipping'){throw 'The editor has no Shipping build. Add -Game.'}
& "$Engine\Engine\Build\BatchFiles\Build.bat" $target Win64 $Config "-Project=$project" -WaitMutex -NoHotReloadFromIDE
exit $LASTEXITCODE
