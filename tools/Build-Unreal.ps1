param(
  [string]$Engine,
  [ValidateSet('Editor','Game','Shipping','Maps')][string]$Mode='Editor',
  [switch]$Akadem,
  [switch]$LocalHero,
  [string]$EditorScript
)
$ErrorActionPreference='Stop'
if ($EditorScript -and $Mode -ne 'Maps') {throw 'Use -EditorScript with -Mode Maps -Akadem.'}
$root=Split-Path -Parent $PSScriptRoot
Set-Location -LiteralPath $root
$portrait=Join-Path $root '.local/AkademPortrait/Hero_v05.akhead'
$project=Join-Path $root 'Unreal/RusLife/RusLife.uproject'
if (!$Engine) {
  $roots=@('D:/Unreal','D:/Epic Games','C:/Program Files/Epic Games')
  $Engine=Get-ChildItem -Path $roots -Directory -Filter 'UE_5.*' -ErrorAction SilentlyContinue |
    Where-Object {Test-Path -LiteralPath "$($_.FullName)/Engine/Binaries/Win64/UnrealEditor.exe"} |
    Sort-Object Name -Descending | Select-Object -First 1 -ExpandProperty FullName
}
$build="$Engine/Engine/Build/BatchFiles/Build.bat"
$uat="$Engine/Engine/Build/BatchFiles/RunUAT.bat"
if (!$Engine -or !(Test-Path -LiteralPath $build) -or !(Test-Path -LiteralPath "$Engine/Engine/Build/Build.version")) {
  throw 'Unreal Engine is not ready. Wait for Epic to finish or pass -Engine D:\Unreal\UE_5.9.'
}
$version=Get-Content -LiteralPath "$Engine/Engine/Build/Build.version" -Raw | ConvertFrom-Json
Write-Host "Unreal $($version.MajorVersion).$($version.MinorVersion).$($version.PatchVersion) · $Engine"
if ($Mode -eq 'Maps') {
  # Run after -Mode Editor -Akadem. ExecutePythonScript initializes the full editor.
  if (!$EditorScript) {$EditorScript="$PSScriptRoot/Akadem-Maps.py"}
  $scriptFile=Get-Item -LiteralPath $EditorScript
  if ($scriptFile.Extension -ne '.py') {throw 'Expected an Unreal Python script.'}
  $log=Join-Path $root "Unreal/RusLife/Saved/Logs/$($scriptFile.BaseName).log"
  $options=@("""$project""","-ExecutePythonScript=""$($scriptFile.FullName)""",'-RenderOffscreen','-unattended','-nosplash','-NoP4',"-abslog=""$log""")
  $process=Start-Process -WindowStyle Hidden -FilePath "$Engine/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" -ArgumentList $options -PassThru
  $process.WaitForExit()
  Select-String -LiteralPath $log -Pattern 'AKADEM|LogPython: Error' | Select-Object -Last 20 | ForEach-Object Line
  if ($process.ExitCode -ne 0 -or (Select-String -LiteralPath $log -Quiet -Pattern 'LogPython: Error')) {
    throw "Editor script failed. See $log"
  }
  if ($scriptFile.Name -eq 'Akadem-Maps.py' -and !(Select-String -LiteralPath $log -Quiet -Pattern 'AKADEM_MAPS completed')) {
    throw "Map generation incomplete. See $log"
  }
  return
}
if ($Mode -eq 'Shipping') {
  $project=& "$PSScriptRoot/Stage-Akadem.ps1"
}
if ($Mode -eq 'Game') {
  & $build RusLife Win64 Development "-Project=$project" -WaitMutex -NoHotReloadFromIDE -MaxParallelActions=4
  if ($LASTEXITCODE) {throw "Game compilation failed ($LASTEXITCODE)"}
  exit 0
}
& $build RusLifeEditor Win64 Development "-Project=$project" -WaitMutex -NoHotReloadFromIDE -MaxParallelActions=4
if ($LASTEXITCODE) {throw "Editor compilation failed ($LASTEXITCODE)"}
if ($Mode -eq 'Editor') {Write-Host "Open $project with $Engine\Engine\Binaries\Win64\UnrealEditor.exe"; exit 0}
# The editor project and the Windows package share the same single map.
$out=Join-Path $root 'Build/AkademLocal'
& $uat BuildCookRun "-project=$project" -noP4 -platform=Win64 -clientconfig=Shipping -build -cook -stage -pak -iostore -archive "-archivedirectory=$out" -utf8output -unattended
if ($LASTEXITCODE) {throw "BuildCookRun failed ($LASTEXITCODE)"}
$bundle=Join-Path $out 'Windows/RusLife'
if (!(Test-Path -LiteralPath "$bundle/Binaries/Win64/RusLife-Win64-Shipping.exe") -or
    !(Test-Path -LiteralPath "$out/Windows/RusLife.exe") -or
    !(Test-Path -LiteralPath "$bundle/Content/Paks/RusLife-Windows.ucas")) {
  throw 'Incomplete Akadem archive.'
}
# A private asset is copied after the cook, outside project Content and the pak.
[void][IO.Directory]::CreateDirectory("$bundle/PrivateHero")
$destination="$bundle/PrivateHero/Hero_v05.akhead"
Copy-Item -LiteralPath $portrait -Destination $destination -Force
if ((Get-FileHash -LiteralPath $destination).Hash -ne (Get-FileHash -LiteralPath $portrait).Hash) {
  throw 'The local avatar copy failed verification.'
}
Copy-Item -LiteralPath "$root/docs/科学城试玩指南.md" -Destination "$out/Windows/试玩指南.md" -Force
Copy-Item -LiteralPath "$root/docs/科学城首圈.png" -Destination "$out/Windows/科学城首圈.png" -Force
Copy-Item -LiteralPath "$root/docs/科学城地标.jpg" -Destination "$out/Windows/科学城地标.jpg" -Force
Set-Content -LiteralPath "$out/Windows/仅限本机.txt" -Value '此目录包含个人肖像模型，请勿上传或转发。'
Write-Host "Akadem Shipping build ready: $out\Windows\RusLife.exe"
