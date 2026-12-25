function Find-Engine([string]$Wanted){
 $places=@($Wanted,"$env:ProgramFiles\Epic Games\UE_5.9","$HOME\Epic Games\UE_5.9") | Where-Object {$_}
 foreach($place in $places){if(Test-Path -LiteralPath "$place\Engine\Build\BatchFiles\Build.bat"){return $place}}
 throw 'Unreal Engine 5.9 not found. Use -Engine <folder>.'
}
