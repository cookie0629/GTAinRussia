param(
 [ValidateSet('Editor','Shipping')][string]$Mode='Shipping',
 [ValidateRange(18,1800)][int]$Seconds=1800,
 [switch]$Story,
 [switch]$Playtest,
 [string]$Engine='D:\Unreal\UE_5.9'
)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
$run=Join-Path $root ('.local/qa/UE-'+(Get-Date -Format 'yyyyMMdd-HHmmss'))
[void][System.IO.Directory]::CreateDirectory($run)
$env:RUS_AUDIT_DIR=$run
$env:GAME_DATA_DIR=Join-Path $run 'data'
$env:CITY_DAILY_USD='0'
$env:CITY_SYSTEM_VOICE='on'
$program=Join-Path $root 'Build/Windows/RusLife/Binaries/Win64/RusLife-Win64-Shipping.exe'
if ($Playtest) { $program=Join-Path $root 'Build/Playtest/Windows/RusLife/Binaries/Win64/RusLife-Win64-Shipping.exe' }
$options=@("-RusAudit=$Seconds",'-unattended','-nosplash','-NoSteam','-windowed','-ResX=1920','-ResY=1080','-ForceRes','-RenderOffscreen','-NoScreenMessages','-NoSplash',"-abslog=""$run\UE.log""")
if($Story){$options+='-RusStory'}
if($Mode -eq 'Editor'){
 $program="$Engine/Engine/Binaries/Win64/UnrealEditor.exe"
 $options=@("""$root\Unreal\RusLife\RusLife.uproject""",'-game')+$options
}
if(!(Test-Path -LiteralPath $program)){throw "Not built: $program"}
$process=Start-Process -WindowStyle Hidden -FilePath $program -ArgumentList $options -WorkingDirectory (Split-Path -Parent $program) -PassThru
Write-Host "UE $Mode $($process.Id) $run"
$start=Get-Date
while(!$process.WaitForExit(5000)){
  $process.Refresh()
  $gpu=Get-CimInstance -ClassName Win32_PerfFormattedData_GPUPerformanceCounters_GPUProcessMemory -Filter "Name like 'pid_$($process.Id)_%'" -ErrorAction SilentlyContinue
  [PSCustomObject]@{
    elapsed=[Math]::Round(((Get-Date)-$start).TotalSeconds,2)
    memoryMiB=[Math]::Round($process.WorkingSet64 / 1MB)
    dedicatedMiB=if($gpu){[Math]::Round(($gpu|Measure-Object DedicatedUsage -Sum).Sum / 1MB)}
    sharedMiB=if($gpu){[Math]::Round(($gpu|Measure-Object SharedUsage -Sum).Sum / 1MB)}
  } | Export-Csv -Path "$run/resources.csv" -Append
  if(((Get-Date)-$start).TotalSeconds -gt $Seconds+1800){throw "UE did not finish within startup allowance, see $run"}
}
if($process.ExitCode -ne 0){throw "UE exited $($process.ExitCode), see $run"}
$cast=Import-Csv -LiteralPath "$run/cast.csv"
if($cast.Count -ne 12 -or ($cast | Where-Object { $_.body -eq 'None' -or $_.face -eq 'None' -or $_.pose -eq 'None' })){
  throw "Incomplete MetaHuman or motion assets. See $run/cast.csv"
}
$rows=Import-Csv -LiteralPath "$run/frametimes.csv"
if($Story){
 $last=Get-Content -LiteralPath "$run/route.txt" -Tail 1
 if($last -ne 'PASS day=2 balance=2331'){throw "Failed walking route. Last step $last. See $run"}
 Write-Host $last
 return
}
if([double]($rows[-1].seconds) -lt ($Seconds-2)){throw "Incomplete test. See $run"}
$rows | Group-Object scene | ForEach-Object {
  $values=$_.Group | Measure-Object -Property fps -Minimum -Average
  [pscustomobject]@{scene=$_.Name;samples=$_.Count;minFPS=$values.Minimum;averageFPS=[Math]::Round($values.Average,2)}
} | Format-Table
