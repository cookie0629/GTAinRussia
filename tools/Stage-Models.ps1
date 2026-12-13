param([Parameter(Mandatory=$true)][string]$Destination)
$ErrorActionPreference='Stop'
$base=Join-Path (Split-Path -Parent $PSScriptRoot) '.local/models'
if (!(Test-Path -LiteralPath "$base/whisper.bin")) {Write-Host 'Offline model weights not present. Service can still use cloud or scripted dialogue.'; return}
$to=Join-Path $Destination 'models'
[void][System.IO.Directory]::CreateDirectory($to)
foreach($model in @('whisper.bin','qwen.gguf')){
 $from=Join-Path $base $model
 $target=Join-Path $to $model
 if(!(Test-Path -LiteralPath $from)){continue}
 if((Test-Path -LiteralPath $target) -and (Get-Item $target).Length -eq (Get-Item $from).Length -and (Get-Item $target).LastWriteTimeUtc -eq (Get-Item $from).LastWriteTimeUtc){continue}
 Copy-Item -LiteralPath $from -Destination $target -Force
}
Copy-Item -Path "$base/*-LICENSE.txt" -Destination $to -Force
foreach($runtime in @('llama/llama-server.exe','whisper/Release/whisper-cli.exe','vulkan/llama-server.exe')){
 if(!(Test-Path -LiteralPath "$base/$runtime")){continue}
 $directory=Split-Path -Parent $runtime
 [void][System.IO.Directory]::CreateDirectory((Join-Path $to $directory))
 Copy-Item -LiteralPath (Join-Path $base $runtime) -Destination (Join-Path $to $runtime) -Force
 Copy-Item -Path "$base/$directory/*.dll" -Destination "$to/$directory" -Force
}
