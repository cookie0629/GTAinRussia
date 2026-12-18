param(
  [ValidateSet('Editor','Shipping')][string]$Mode='Shipping',
  [switch]$LocalHero,
  [switch]$Launcher,
  [ValidateSet('Smoke','Drive','Doors','Slalom','Tour','LongTour','ParkTour','Garage','Sights','Brake','Brake30','Grade')][string]$Test='Smoke',
  [ValidateRange(1,86400)][int]$Seconds=1200,
  [string]$Engine='D:\Unreal\UE_5.9'
)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
$Test=@('Smoke','Drive','Doors','Slalom','Tour','LongTour','ParkTour','Garage','Sights','Brake','Brake30','Grade') -eq $Test | Select-Object -First 1
$map='L_Akadem'
$program=Join-Path $root 'Build/AkademLocal/Windows/RusLife/Binaries/Win64/RusLife-Win64-Shipping.exe'
if ($Launcher) {
  if ($Mode -ne 'Shipping') {throw 'Use -Launcher with -Mode Shipping.'}
  $program=Join-Path $root 'Build/AkademLocal/Windows/RusLife.exe'
}
if ($Mode -eq 'Editor') {$program="$Engine/Engine/Binaries/Win64/UnrealEditor.exe"}
if (!(Test-Path -LiteralPath $program -PathType Leaf)) {throw "Not built: $program"}
$run=Join-Path $root ('.local/qa/Akadem-'+(Get-Date -Format 'yyyyMMdd-HHmmss-fff')+"-$Test-$PID")
[void][IO.Directory]::CreateDirectory($run)
$options=@('-unattended','-nosplash','-NoSteam','-windowed','-ResX=1920','-ResY=1080','-ForceRes','-RenderOffscreen','-NoScreenMessages',"-abslog=""$run\UE.log""")
if ($Mode -eq 'Editor') {
  $options=@("""$root\Unreal\RusLife\RusLife.uproject""","/Game/RusLife/Maps/$map",'-game')+$options
}
$previousDir=$env:AKADEM_AUDIT_DIR
$previousTest=$env:AKADEM_AUDIT_TEST
$phases=@($Test)
if ($Test -eq 'ParkTour') {$phases+='ResumePark'}
$attempt=0
foreach ($phase in $phases) {
  ++$attempt
  if ($attempt -gt 1) {
    $first=Join-Path $run 'drive'
    [void][IO.Directory]::CreateDirectory($first)
    foreach ($item in Get-ChildItem -LiteralPath $run -File) {
      if ($item.Name -ne 'route.txt') {Move-Item -LiteralPath $item.FullName -Destination $first}
    }
    & "$PSScriptRoot/Report-Akadem.ps1" -Directory $first
  }
  try {
    $env:AKADEM_AUDIT_DIR=$run
    $env:AKADEM_AUDIT_TEST=$phase
    $clock=[Diagnostics.Stopwatch]::StartNew()
    $process=Start-Process -WindowStyle Hidden -FilePath $program -ArgumentList $options -WorkingDirectory (Split-Path -Parent $program) -PassThru
  } finally {
    $env:AKADEM_AUDIT_DIR=$previousDir
    $env:AKADEM_AUDIT_TEST=$previousTest
  }
  Write-Host "Akadem $Mode $phase PID $($process.Id) $run"
  try {
    while (!$process.HasExited) {
      $left=$Seconds*1000-$clock.ElapsedMilliseconds
      if ($left -le 0) {throw "Akadem $Test timed out after $Seconds seconds. See $run"}
      if ($process.WaitForExit([int][Math]::Min(5000L,$left))) {break}
      if ($clock.Elapsed.TotalSeconds -ge $Seconds) {continue}
      $process.Refresh()
      if ($process.HasExited) {break}
      # The launcher is a bootstrapper. Its memory counters do not describe the game.
      if ($Launcher) {continue}
      $memory=$process.WorkingSet64
      $prefix="pid_$($process.Id)_"
      $gpu=Get-CimInstance -ClassName Win32_PerfFormattedData_GPUPerformanceCounters_GPUProcessMemory -Filter "Name like '$prefix%'" -OperationTimeoutSec 2 -ErrorAction SilentlyContinue |
        Where-Object { $_.Name.StartsWith($prefix) }
      [PSCustomObject]@{
        elapsed=[Math]::Round($clock.Elapsed.TotalSeconds,2)
        memoryMiB=[Math]::Round($memory / 1MB)
        dedicatedMiB=if ($gpu) {[Math]::Round(($gpu|Measure-Object DedicatedUsage -Sum).Sum / 1MB)}
        sharedMiB=if ($gpu) {[Math]::Round(($gpu|Measure-Object SharedUsage -Sum).Sum / 1MB)}
      } | Export-Csv -LiteralPath "$run/resources.csv" -Append
    }
    if ($process.ExitCode -ne 0) {throw "UE exited $($process.ExitCode). See $run"}
  } finally {
    # Stop only the process started here, never another editor or game instance.
    if (!$process.HasExited) {
      try {$process.Kill()} catch [InvalidOperationException] {if (!$process.HasExited) {throw}}
      [void]$process.WaitForExit(5000)
    }
    $process.Dispose()
  }
  $last=Get-Content -LiteralPath "$run/route.txt" -Tail 1
  if ($phase -eq 'ParkTour') {
    if ($last -cne 'RESTART ParkTour') {throw "Failed to save at Akadempark. Last step $last. See $run"}
  } elseif ($last -cne "PASS $Test") {throw "Failed $Test. Last step $last. See $run"}
  if ((Select-String -LiteralPath "$run/route.txt" -Pattern "^portrait=1$" | Measure-Object).Count -ne $attempt) {
    throw "Expected portrait=1. See $run"
  }
}
if ($Test -eq 'Sights') {
  foreach ($step in 0..34) {
    $image=Join-Path $run ('step-{0:D2}.png' -f $step)
    if (!(Test-Path -LiteralPath $image -PathType Leaf) -or (Get-Item -LiteralPath $image).Length -eq 0) {
      throw "Missing or empty Sights capture $image"
    }
  }
}
& "$PSScriptRoot/Report-Akadem.ps1" -Directory $run
Write-Host "$last ($Mode). See $run"
