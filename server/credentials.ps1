param([switch]$Load,[string]$Folder = "$env:LOCALAPPDATA\RusLife")
$ErrorActionPreference = 'Stop'
$path = Join-Path $Folder 'credentials.xml'
if ($Load) {
  $values = Import-Clixml -LiteralPath $path
  $map = @{}
  foreach ($name in @('OPENAI_API_KEY','ELEVENLABS_API_KEY')) {
    if ($values[$name]) {
      $map[$name] = [System.Net.NetworkCredential]::new('', $values[$name]).Password
    }
  }
  [Console]::Write(($map | ConvertTo-Json -Compress))
  exit
}
[void][System.IO.Directory]::CreateDirectory($Folder)
$values = if (Test-Path -LiteralPath $path) {Import-Clixml -LiteralPath $path} else {@{}}
foreach ($name in @('OPENAI_API_KEY','ELEVENLABS_API_KEY')) {
  $answer = Read-Host -AsSecureString -Prompt "$name (Enter keeps the current value)"
  if ($answer.Length -gt 0) {$values[$name]=$answer}
}
$values | Export-Clixml -LiteralPath $path
$settingsFile = Join-Path $Folder 'settings.json'
$settings = @{CITY_DAILY_USD=2;OPENAI_MODEL='gpt-4o-mini';CITY_PROVIDER='local'}
if (Test-Path -LiteralPath $settingsFile) {
  $old = Get-Content -Raw -LiteralPath $settingsFile | ConvertFrom-Json
  foreach ($kv in $old.psobject.Properties) { $settings[$kv.Name]=$kv.Value }
}
foreach ($person in @('LENA','TIMUR','SONYA','LANDLORD')) {
  $voice = Read-Host "ElevenLabs licensed voice ID for $person (Enter to keep or skip)"
  if ($voice) {
    if ($voice -notmatch '^[a-zA-Z0-9_-]{1,128}$') {throw 'Invalid voice ID'}
    $settings["ELEVEN_VOICE_$person"]=$voice
  }
}
$amount = Read-Host "Daily estimated USD cap (Enter to keep, 0 for local only)"
if ($amount) {
  if ($amount -notmatch '^\d+(\.\d+)?$') {throw 'Invalid budget'}
  $settings.CITY_DAILY_USD = [double]::Parse($amount,[Globalization.CultureInfo]::InvariantCulture)
}
$provider = Read-Host "Dialogue provider [local/cloud] (Enter keeps $($settings.CITY_PROVIDER)). Cloud sends speech and dialogue to your providers"
if ($provider) {
  if ($provider -notin @('local','cloud')) {throw 'Choose local or cloud'}
  $settings.CITY_PROVIDER=$provider.ToLowerInvariant()
}
if ($settings.CITY_DAILY_USD -eq 0) {$settings.CITY_PROVIDER='local'}
[System.IO.File]::WriteAllText($settingsFile,($settings | ConvertTo-Json),[System.Text.UTF8Encoding]::new($false))
Write-Host "Saved for Windows user $env:USERNAME. Restart RusLife to apply."
