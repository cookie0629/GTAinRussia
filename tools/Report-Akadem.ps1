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

function Export-AkademDriveCells($Series, $Folder) {
  # The reviewed planning grid is read-only. UE X is north and Y is east.
  $plan=Join-Path $PSScriptRoot '../docs/GTAinRussian/Akadem-cells.csv'
  if (!(Test-Path -LiteralPath $plan -PathType Leaf)) {
    Write-Warning 'Local grid plan unavailable. Skipping drive-cells.csv.'
    return
  }
  $grid=@{}
  foreach ($entry in (Import-Csv -LiteralPath $plan -Encoding UTF8)) {
    $grid["$($entry.西界E_m),$($entry.南界N_m)"]=$entry
  }
  $cells=[ordered]@{}
  function Get-AkademDriveCell([double]$X, [double]$Y) {
    $east=[int]([Math]::Floor($Y/50000)*500)
    $north=[int]([Math]::Floor($X/50000)*500)
    $key="$east,$north"
    if (!$cells.Contains($key)) {
      $entry=$grid[$key]
      if (!$entry) {throw "Drive at E=$east N=$north is outside Akadem-cells.csv"}
      $cells[$key]=[PSCustomObject]@{
        zone=$entry.制作区; cellId=$entry.网格ID; westM=$east; southM=$north
        distanceM=0.0; frames=0; peakKmh=$null; worstFrameMs=$null
        worstSeconds=$null; worstXcm=$null; worstYcm=$null; worstZcm=$null; worstYawDeg=$null
      }
    }
    $cells[$key]
  }

  $previous=$null
  foreach ($frame in $Series) {
    if ($frame.phase -ne '14') { $previous=$null; continue }
    foreach ($field in 'car_x_cm','car_y_cm','car_z_cm','yaw_deg') {
      $v=[double]$frame.$field
      if ([string]::IsNullOrWhiteSpace($frame.$field) -or [double]::IsNaN($v) -or [double]::IsInfinity($v)) {
        throw "Invalid $field in $Folder at $($frame.seconds) seconds"
      }
    }
    $x=[double]$frame.car_x_cm
    $y=[double]$frame.car_y_cm
    $cell=Get-AkademDriveCell $x $y
    if ($previous) {
      $dx=$x-$lastX
      $dy=$y-$lastY
      $metres=[Math]::Sqrt($dx*$dx+$dy*$dy)/100
      if ($cell -eq $previous) {
        $cell.distanceM+=$metres
      } else {
        # Match split_cells in Akadem-Roads.py. Split only the distance at
        # grid lines. Performance and speed samples belong to real frames.
        $cuts=@(0.0,1.0)
        foreach ($axis in @(@($lastX,$x),@($lastY,$y))) {
          $a,$b=$axis
          $line=([Math]::Floor([Math]::Min($a,$b)/50000)+1)*50000
          for (; $line -lt [Math]::Max($a,$b); $line+=50000) {
            $cuts+=($line-$a)/($b-$a)
          }
        }
        $cuts=@($cuts | Sort-Object -Unique)
        for ($i=1; $i -lt $cuts.Count; ++$i) {
          $mid=($cuts[$i-1]+$cuts[$i])/2
          $part=Get-AkademDriveCell ($lastX+$dx*$mid) ($lastY+$dy*$mid)
          $part.distanceM+=$metres*($cuts[$i]-$cuts[$i-1])
        }
      }
    }
    ++$cell.frames
    $speed=[Math]::Abs([double]$frame.speed)
    if ($speed -gt $cell.peakKmh) { $cell.peakKmh=$speed }
    if ([double]$frame.ms -gt $cell.worstFrameMs) {
      $cell.worstFrameMs=[double]$frame.ms
      $cell.worstSeconds=$frame.seconds
      $cell.worstXcm=$x
      $cell.worstYcm=$y
      $cell.worstZcm=$frame.car_z_cm
      $cell.worstYawDeg=$frame.yaw_deg
    }
    $previous=$cell
    $lastX=$x
    $lastY=$y
  }
  if ($cells.Count) {
    foreach ($cell in $cells.Values) { $cell.distanceM=[Math]::Round($cell.distanceM,3) }
    $csvOptions=@{}
    if ($PSVersionTable.PSVersion.Major -lt 6) { $csvOptions.NoTypeInformation=$true }
    $cells.Values | Export-Csv -LiteralPath "$Folder/drive-cells.csv" -Encoding UTF8 @csvOptions
  }
}

# Test-Akadem archives the ParkTour driving leg under drive/ before ResumePark.
# Older four-column CSVs and unrelated scenarios retain their JSON-only report.
$folder=Get-Item -LiteralPath $Directory
if ($samples[0].PSObject.Properties['car_x_cm'] -and
    ($folder.Name -match '(^|-)(LongTour|Tour)(-\d+)?$' -or
     ($folder.Name -eq 'drive' -and $folder.Parent.Name -match '(^|-)ParkTour(-\d+)?$'))) {
  Export-AkademDriveCells $samples $Directory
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
