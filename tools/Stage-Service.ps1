param([Parameter(Mandatory=$true)][string]$Destination)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
[void][System.IO.Directory]::CreateDirectory($Destination)
foreach ($name in @('server','src','node_modules','node_modules/ws','public/audio')) {
  [void][System.IO.Directory]::CreateDirectory((Join-Path $Destination $name))
}
Copy-Item -LiteralPath (Get-Command node.exe).Source -Destination (Join-Path $Destination 'node.exe') -Force
Copy-Item -Path (Join-Path $root 'server/*.ts'),(Join-Path $root 'server/*.ps1') -Destination (Join-Path $Destination 'server') -Force
Copy-Item -Path (Join-Path $root 'node_modules/ws/*') -Destination (Join-Path $Destination 'node_modules/ws') -Recurse -Force
Copy-Item -LiteralPath (Join-Path $root 'package.json') -Destination $Destination -Force
Copy-Item -LiteralPath (Join-Path $root 'public/audio/landlord.wav') -Destination (Join-Path $Destination 'public/audio') -Force
foreach ($script in @('world.ts','business.ts','dialogue.ts','rooms.ts')) {
  Copy-Item -LiteralPath (Join-Path $root "src/$script") -Destination (Join-Path $Destination 'src') -Force
}
$license = Join-Path (Split-Path -Parent (Get-Command node.exe).Source) 'LICENSE'
if(!(Test-Path -LiteralPath $license)){$license=Join-Path $root '.local/native/NODE-LICENSE.txt'}
if(Test-Path -LiteralPath $license){Copy-Item -LiteralPath $license -Destination (Join-Path $Destination 'NODE-LICENSE.txt') -Force}
