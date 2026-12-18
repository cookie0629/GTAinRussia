param([Parameter(Mandatory=$true)][string]$Directory)
$ErrorActionPreference='Stop'
$samples=@(Import-Csv -LiteralPath "$Directory/frametimes.csv")
if (!$samples.Count) {throw "Missing frame samples in $Directory"}
$last=0.0
foreach ($row in $samples) {
  $seconds=[double]$row.seconds
  $ms=[double]$row.ms
  $speed=[double]$row.speed
  if (!$row.seconds -or !$row.speed -or !$row.phase -or $ms -le 0 -or $seconds -lt $last -or
      [double]::IsNaN($seconds+$ms+$speed) -or [double]::IsInfinity($seconds+$ms+$speed)) {
    throw "Invalid frame in $Directory at $($row.seconds) seconds"
  }
  $last=$seconds
}

function Get-AkademFrameSummary($Series) {
  # Use individual frames and nearest-rank percentiles, including cold frames.
  [double[]]$times=$Series.ms
  [Array]::Sort($times)
  $n=$times.Length
  $seconds=($times | Measure-Object -Sum).Sum / 1000
  [ordered]@{
    frames=$n
    seconds=[Math]::Round($seconds,3)
    averageFPS=[Math]::Round($n / $seconds,2)
    p95Ms=$times[[Math]::Ceiling(0.95*$n)-1]
    p99Ms=$times[[Math]::Ceiling(0.99*$n)-1]
    worstFrameMs=$times[-1]
  }
}
$phases=[ordered]@{}
foreach ($group in ($samples | Group-Object phase)) {
  $phases[$group.Name]=Get-AkademFrameSummary $group.Group
}
$resources=@()
if (Test-Path -LiteralPath "$Directory/resources.csv") {
  $resources=@(Import-Csv -LiteralPath "$Directory/resources.csv")
}
$report=[ordered]@{
  run=Split-Path -Leaf $Directory
  overall=Get-AkademFrameSummary $samples
  phases=$phases
  framesOver100ms=@($samples | Where-Object { [double]$_.ms -gt 100 })
  peakWorkingSetMiB=($resources | Measure-Object memoryMiB -Maximum).Maximum
  peakDedicatedMiB=($resources | Where-Object dedicatedMiB | Measure-Object dedicatedMiB -Maximum).Maximum
  peakSharedMiB=($resources | Where-Object sharedMiB | Measure-Object sharedMiB -Maximum).Maximum
}
$json=$report | ConvertTo-Json -Depth 5
$json | Set-Content -LiteralPath "$Directory/report.json" -Encoding utf8
$json
