# Compiles, cooks and packs the game. Needs the content, see docs/ASSETS.md.
param(
 [ValidateSet('Development','Shipping')][string]$Config='Shipping',
 [string]$Engine=''
)
$ErrorActionPreference='Stop'
. "$PSScriptRoot\Engine.ps1"
$Engine=Find-Engine $Engine
$root=(Resolve-Path "$PSScriptRoot\..").Path
if(!(Test-Path -LiteralPath "$root\Content\Zero\Signal.umap")){throw 'The content is missing. See docs/ASSETS.md.'}
$archive="$root\Builds\RainfallR13\$Config"
$log="$root\Saved\Package-$Config-$(Get-Date -Format yyyyMMdd-HHmmss).log"
New-Item -ItemType Directory -Force "$root\Saved" | Out-Null
& "$Engine\Engine\Build\BatchFiles\RunUAT.bat" BuildCookRun "-project=$root\CHAOS_ZERO.uproject" -noP4 -platform=Win64 "-clientconfig=$Config" -build -cook -stage -pak -iostore -archive "-archivedirectory=$archive" -prereqs -unattended -utf8output *> $log
if($LASTEXITCODE){throw "Packaging failed. See $log"}
if(Select-String -LiteralPath $log -Pattern 'Failed to compile Material|Default Material will be used' -Quiet){throw "A material fell back to the default one. See $log"}
$pkg="$archive\Windows"
# The C++ runtime goes beside both executables, so that players need no extra setup.
foreach($place in $pkg,"$pkg\CHAOS_ZERO\Binaries\Win64"){
 Copy-Item "$Engine\Engine\Binaries\ThirdParty\AppLocalDependencies\Win64\x64\Microsoft.VC.CRT\*.dll" $place -Force
}
'R13' | Set-Content -LiteralPath "$pkg\RainfallVersion.txt" -Encoding ascii
Get-Item "$pkg\CHAOS_ZERO.exe" | Select-Object FullName,Length
