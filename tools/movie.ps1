param([string]$Ffmpeg='ffmpeg.exe')
$ErrorActionPreference='Stop'
Push-Location (Join-Path $PSScriptRoot '..')
try {
  $render = [Diagnostics.ProcessStartInfo]::new((Resolve-Path .\check\preview.exe).Path,'movie')
  $render.UseShellExecute=$false
  $render.RedirectStandardOutput=$true
  $render.CreateNoWindow=$true
  $render.WorkingDirectory=$PWD.Path
  $info = [Diagnostics.ProcessStartInfo]::new($Ffmpeg,'-v error -y -f rawvideo -pix_fmt bgra -s 1080x544 -r 60 -i pipe:0 -c:v libx264 -preset fast -crf 15 -pix_fmt yuv420p -movflags +faststart -threads 4 -an inspect/WhiteDragon-StarDial.mp4')
  $info.UseShellExecute=$false
  $info.RedirectStandardInput=$true
  $info.CreateNoWindow=$true
  $info.WorkingDirectory=$PWD.Path
  $enc = [Diagnostics.Process]::Start($info)
  try {
    $source=[Diagnostics.Process]::Start($render)
    try { $source.StandardOutput.BaseStream.CopyTo($enc.StandardInput.BaseStream,1048576) }
    finally { $source.StandardOutput.Close() }
    $source.WaitForExit()
    if($source.ExitCode){throw "Preview failed $($source.ExitCode)"}
  } finally { $enc.StandardInput.Close() }
  $enc.WaitForExit()
  if($enc.ExitCode){throw "Video encoding failed $($enc.ExitCode)"}
  Get-Item -LiteralPath 'inspect/WhiteDragon-StarDial.mp4' | Select-Object Name,Length
} finally {
  Pop-Location
}
