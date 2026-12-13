param([string]$Engine='D:\Unreal\UE_5.9',[ValidateSet('prepare','lena','timur','sonya','player','all')][string]$Mode='prepare')
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
if(!(Test-Path -LiteralPath "$Engine/Engine/Plugins/MetaHuman/MetaHumanCharacter/Content/Optional/Presets/Jelena.uasset")){
 throw 'Install MetaHuman Creator Core Data using Epic Launcher.'
}
if ($Mode -eq 'all') {
 # A second assembly in the same editor can bind ARKit to a stale transient skeleton.
 foreach ($person in 'lena','timur','sonya','player') {
   & $PSCommandPath -Engine $Engine -Mode $person
 }
 return
}
$log=Join-Path $root "Unreal/RusLife/Saved/Logs/Cast-$Mode.log"
$env:RUS_ASSEMBLE=if($Mode -eq 'prepare'){''}else{$Mode}
$launch=@("""$root\Unreal\RusLife\RusLife.uproject""","-ExecutePythonScript=""$PSScriptRoot\Assemble-Cast.py""",'-RenderOffscreen','-unattended','-nosplash','-NoP4',"-abslog=""$log""")
$p=Start-Process -WindowStyle Hidden -FilePath "$Engine/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" -ArgumentList $launch -PassThru
Write-Host "MetaHuman $Mode PID $($p.Id)"
$p.WaitForExit()
Select-String -LiteralPath $log -Pattern 'RUS_CAST|LogPython: Error' | Select-Object -Last 12 | ForEach-Object Line
if ($p.ExitCode -ne 0 -or !(Select-String -LiteralPath $log -Quiet -Pattern 'RUS_CAST completed')) {throw "See $log"}
