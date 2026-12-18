# Validate the one source project before the full local cook.
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
$source=Join-Path $root 'Unreal/RusLife'
$maps=@(Get-ChildItem -LiteralPath "$source/Content" -Filter '*.umap' -File -Recurse)
if ($maps.Count -ne 1 -or $maps[0].FullName -ne [IO.Path]::GetFullPath("$source/Content/RusLife/Maps/L_Akadem.umap")) {
  throw 'L_Akadem must be the only map in the project.'
}
foreach ($file in @('MetaHumans/player/Body/SKM_player_BodyMesh','RusLife/Motion/Idle','RusLife/Motion/Walk',
                     'RusLife/Motion/Run','RusLife/Akadem/M_AvatarSurface')) {
  if (!(Test-Path -LiteralPath "$source/Content/$file.uasset" -PathType Leaf)) {throw "Missing $file"}
}
if (Get-ChildItem -LiteralPath "$source/Content" -Recurse -Filter '*.akhead' -File) {
  throw 'Keep private geometry outside the project.'
}
$head=Join-Path $root '.local/AkademPortrait/Hero_v05.akhead'
$stream=[IO.BinaryReader]::new([IO.File]::OpenRead($head))
try {
  $tag=[Text.Encoding]::ASCII.GetString($stream.ReadBytes(4))
  $vertices=$stream.ReadInt32()
  $indices=$stream.ReadInt32()
  $width=$stream.ReadInt32()
  $height=$stream.ReadInt32()
  if ($tag -ne 'AKH2' -or $vertices -lt 1 -or $vertices -gt 300000 -or
      $indices -lt 3 -or $indices -gt 12*$vertices -or $indices%3 -ne 0 -or
      $width -ne 2048 -or $height -ne 2048 -or $stream.BaseStream.Length -ne 20+32*$vertices+4*$indices+4*$width*$height) {
    throw 'Invalid local avatar data.'
  }
} finally {
  $stream.Dispose()
}
Join-Path $source 'RusLife.uproject'
