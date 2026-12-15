param([Parameter(Mandatory=$true)][string]$Destination)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
[void][System.IO.Directory]::CreateDirectory($Destination)
foreach ($name in @('server','src','node_modules','node_modules/ws','public/audio')) {
  [void][System.IO.Directory]::CreateDirectory((Join-Path $Destination $name))
}
Copy-Item -LiteralPath (Get-Command node.exe).Source -Destination (Join-Path $Destination 'node.exe') -Force
foreach ($folder in 'server','src') {
  $files = Get-ChildItem -LiteralPath (Join-Path $root $folder) -File |
    Where-Object { $_.Extension -in '.ts','.ps1' }
  Copy-Item -LiteralPath $files.FullName -Destination (Join-Path $Destination $folder) -Force
}
Copy-Item -Path (Join-Path $root 'node_modules/ws/*') -Destination (Join-Path $Destination 'node_modules/ws') -Recurse -Force
Copy-Item -LiteralPath (Join-Path $root 'package.json') -Destination $Destination -Force
Copy-Item -LiteralPath (Join-Path $root 'public/audio/landlord.wav') -Destination (Join-Path $Destination 'public/audio') -Force
$license = Join-Path (Split-Path -Parent (Get-Command node.exe).Source) 'LICENSE'
if(!(Test-Path -LiteralPath $license)){$license=Join-Path $root '.local/native/NODE-LICENSE.txt'}
if(Test-Path -LiteralPath $license){Copy-Item -LiteralPath $license -Destination (Join-Path $Destination 'NODE-LICENSE.txt') -Force}
