param(
  [string]$Engine='D:\Unreal\UE_5.9',
  [ValidateSet('Body-Motion','Street-Surfaces','Fabric')][string[]]$Scripts=@('Body-Motion','Street-Surfaces','Fabric')
)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
$project=Join-Path $root 'Unreal/RusLife'
foreach($script in $Scripts){
  $log="$project/Saved/Logs/$script.log"
  $options=@("""$project/RusLife.uproject""","-ExecutePythonScript=""$PSScriptRoot/$script.py""",'-RenderOffscreen','-unattended','-nosplash','-NoP4',"-abslog=""$log""")
  $process=Start-Process -FilePath "$Engine/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" -WindowStyle Hidden -ArgumentList $options -PassThru
  Write-Host "$script PID $($process.Id)"
  $process.WaitForExit()
  Select-String -LiteralPath $log -Pattern 'RUS_MOTION|RUS_STREET|LogPython: Error' | Select-Object -Last 12 | ForEach-Object Line
  if ($process.ExitCode -ne 0){throw "Asset build failed. See $log"}
}
