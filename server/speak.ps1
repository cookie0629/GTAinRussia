param([ValidateSet("lena","timur","sonya","landlord")] [string]$Character, [string]$Utterance, [switch]$StreamMode)
$ErrorActionPreference='Stop'
# OneCore exposes installed Windows language-pack voices that desktop SAPI
# cannot enumerate. Return its WAV so Node can resample at the playback rate.
function Wait-SpeechOperation($Operation,[Type]$ResultType) {
  $method=[System.WindowsRuntimeSystemExtensions].GetMethods() | Where-Object {
    $_.Name -eq 'AsTask' -and $_.IsGenericMethod -and $_.GetParameters().Count -eq 1 -and
    $_.GetParameters()[0].ParameterType.Name -eq 'IAsyncOperation`1'
  } | Select-Object -First 1
  $task=$method.MakeGenericMethod($ResultType).Invoke($null,@($Operation))
  $task.GetAwaiter().GetResult()
}
function Write-RussianSpeech([string]$Character, [string]$Utterance) {
$line=[System.Text.Encoding]::UTF8.GetString([Convert]::FromBase64String($Utterance))
if ($Character -ne 'lena') {
  $reader=$audio=$synth=$null
  try {
    Add-Type -AssemblyName System.Runtime.WindowsRuntime
    $type=[Windows.Media.SpeechSynthesis.SpeechSynthesizer,Windows.Media.SpeechSynthesis,ContentType=WindowsRuntime]
    $name=if($Character -eq 'sonya'){'Microsoft Irina'}else{'Microsoft Pavel'}
    $voice=$type::AllVoices | Where-Object { $_.DisplayName -eq $name } | Select-Object -First 1
    if($voice){
      $synth=$type::new()
      $synth.Voice=$voice
      $synth.Options.SpeakingRate=if($Character -eq 'landlord'){.93}else{1.08}
      $synth.Options.AudioPitch=if($Character -eq 'sonya'){1.12}elseif($Character -eq 'timur'){1.04}else{.94}
      $audio=Wait-SpeechOperation ($synth.SynthesizeTextToStreamAsync($line)) ([Windows.Media.SpeechSynthesis.SpeechSynthesisStream,Windows.Media.SpeechSynthesis,ContentType=WindowsRuntime])
      $reader=[Windows.Storage.Streams.DataReader,Windows.Storage.Streams,ContentType=WindowsRuntime]::new($audio.GetInputStreamAt(0))
      $count=Wait-SpeechOperation ($reader.LoadAsync([uint32]$audio.Size)) ([uint32])
      $bytes=New-Object byte[] $count
      $reader.ReadBytes($bytes)
      [Console]::Write('wav:'+[Convert]::ToBase64String($bytes))
      return
    }
  } catch {
    [Console]::Error.WriteLine("OneCore unavailable: " + $_.Exception.Message)
  } finally {
    foreach($item in $reader,$audio,$synth){
      if($item -is [IDisposable]){([IDisposable]$item).Dispose()}
    }
  }
}
Add-Type -AssemblyName System.Speech
$speaker = New-Object System.Speech.Synthesis.SpeechSynthesizer
$stream = New-Object System.IO.MemoryStream
try {
  $name = if ($Character -in @("timur","landlord")) {"Microsoft Pavel"} elseif ($Character -eq "lena") {"Microsoft Irina Desktop"} else {"Microsoft Irina"}
  $available = $speaker.GetInstalledVoices() | Where-Object { $_.Enabled -and $_.VoiceInfo.Culture.Name -eq 'ru-RU' } | ForEach-Object { $_.VoiceInfo.Name }
  if (!$available) {return}
  if ($available -notcontains $name) {$name = @($available)[0]}
  $speaker.SelectVoice($name)
  $speaker.Rate = if ($Character -eq 'timur') {1} elseif ($Character -eq 'lena') {-1} else {0}
  $format = New-Object System.Speech.AudioFormat.SpeechAudioFormatInfo(24000, [System.Speech.AudioFormat.AudioBitsPerSample]::Sixteen, [System.Speech.AudioFormat.AudioChannel]::Mono)
  $speaker.SetOutputToAudioStream($stream,$format)
  $speaker.Speak($line)
  [Console]::Write([Convert]::ToBase64String($stream.ToArray()))
} finally {
  $speaker.Dispose()
  $stream.Dispose()
}
}
if (!$StreamMode) {
  Write-RussianSpeech $Character $Utterance
  return
}
# Requests are data only. Each response occupies exactly one ASCII line.
while ($null -ne ($request = [Console]::ReadLine())) {
  if ($request -match '^(lena|timur|sonya|landlord) ([A-Za-z0-9+/=]+)$') {
    try { Write-RussianSpeech $Matches[1] $Matches[2] }
    catch { [Console]::Error.WriteLine($_.Exception.Message) }
  }
  [Console]::WriteLine()
  [Console]::Out.Flush()
}
