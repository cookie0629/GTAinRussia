param([Parameter(Mandatory=$true)][string]$Directory)
$ErrorActionPreference='Stop'
$rows = Import-Csv -LiteralPath (Join-Path $Directory 'frametimes.csv')
$resources = Import-Csv -LiteralPath (Join-Path $Directory 'resources.csv')
$speech = Import-Csv -LiteralPath (Join-Path $Directory 'speech.csv')
$scenes = 'street','arch','shop','conversation','cafe','apartment entrance'
$last = 0
$samples = foreach($row in $rows) {
  $interval = [double]$row.seconds - $last
  $last = [double]$row.seconds
  [pscustomobject]@{
    scene = [int]$row.scene
    seconds = $interval
    frames = [Math]::Round([double]$row.fps * $interval)
    fps = [double]$row.fps
    slow = [int]$row.slowFrames
    worst = [double]$row.worstMs
  }
}
function Get-FrameReport($Series) {
  $seconds = ($Series | Measure-Object seconds -Sum).Sum
  $frames = ($Series | Measure-Object frames -Sum).Sum
  $sorted = @($Series.fps | Sort-Object)
  [ordered]@{
    seconds = [Math]::Round($seconds,2)
    frames = $frames
    averageFPS = [Math]::Round($frames / $seconds,2)
    medianOneSecondFPS = $sorted[[int][Math]::Floor($sorted.Count/2)]
    lowestOneSecondFPS = $sorted[0]
    worstFrameMs = ($Series | Measure-Object worst -Maximum).Maximum
    over35msPercent = [Math]::Round(100*($Series | Measure-Object slow -Sum).Sum / $frames,2)
  }
}
$breakdown = [ordered]@{}
foreach($group in ($samples | Group-Object scene)) {
  $breakdown[$scenes[[int]$group.Name]] = Get-FrameReport $group.Group
}
$times = @($speech | ForEach-Object { [double]$_.requestToPlaybackMs } | Sort-Object)
$first = @($speech | Group-Object actor,kind | ForEach-Object {[double]$_.Group[0].requestToPlaybackMs})
$report = [ordered]@{
  run = Split-Path -Leaf $Directory
  overall = Get-FrameReport $samples
  scenes = $breakdown
  peakWorkingSetMiB = ($resources | Measure-Object memoryMiB -Maximum).Maximum
  peakDedicatedMiB = ($resources | Measure-Object dedicatedMiB -Maximum).Maximum
  peakSharedMiB = ($resources | Measure-Object sharedMiB -Maximum).Maximum
  firstPlaybackMsByActorAndKind = $first
  cachedAndFirstPlaybacks = $times.Count
  medianRequestToPlaybackMs = if($times.Count) { $times[[int][Math]::Floor($times.Count/2)] }
}
$json = $report | ConvertTo-Json -Depth 4
$json | Set-Content -LiteralPath (Join-Path $Directory 'report.json') -Encoding utf8
$json
