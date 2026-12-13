$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
Set-Location -LiteralPath $root
$raylib=Join-Path $root '.local/native/raylib-5.5_win64_mingw-w64'
$out=Join-Path $root 'Win64'
[void][System.IO.Directory]::CreateDirectory($out)
if (!(Test-Path -LiteralPath $raylib)) {
  [void][System.IO.Directory]::CreateDirectory((Join-Path $root '.local/native'))
  Invoke-WebRequest -UseBasicParsing -Uri 'https://github.com/raysan5/raylib/releases/download/5.5/raylib-5.5_win64_mingw-w64.zip' -OutFile '.local/native/raylib.zip'
  Expand-Archive -Path '.local/native/raylib.zip' -DestinationPath '.local/native' -Force
}
if (!(Test-Path -LiteralPath '.local/native/json.hpp')) {
  Invoke-WebRequest -UseBasicParsing -Uri 'https://raw.githubusercontent.com/nlohmann/json/v3.11.3/single_include/nlohmann/json.hpp' -OutFile '.local/native/json.hpp'
}
& g++.exe -std=c++17 -O2 -finput-charset=UTF-8 -fexec-charset=UTF-8 -I".local/native" -I"$raylib/include" -I"Unreal/RusLife/Source/RusLife" Preview/Host.cpp Preview/Preview.cpp -L"$raylib/lib" -lraylibdll -lopengl32 -lgdi32 -lwinmm -lcrypt32 -static -mwindows -o "$out/RusLife-Preview.exe"
if ($LASTEXITCODE -ne 0) {throw "C++ build failed: $LASTEXITCODE"}
Copy-Item -LiteralPath "$raylib/lib/raylib.dll" -Destination $out -Force
& "$PSScriptRoot/Stage-Service.ps1" -Destination $out
& "$PSScriptRoot/Stage-Models.ps1" -Destination $out
$glyphs = Get-ChildItem -Path 'Preview/*','src/*.ts','server/*.ts','Unreal/RusLife/Source/RusLife/*' -File | ForEach-Object { [System.IO.File]::ReadAllText($_.FullName) }
$chars = [regex]::Matches(($glyphs -join ''),'[^\x00-\x7f]') | ForEach-Object Value | Sort-Object -Unique
[System.IO.File]::WriteAllText("$out/glyphs.txt",($chars -join ''),[System.Text.UTF8Encoding]::new($false))
Copy-Item -Path '.local/native/*-LICENSE.txt' -Destination $out -Force
Write-Host "Win64 preview: $out"
