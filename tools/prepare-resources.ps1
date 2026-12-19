#requires -Version 7.4
# Run from build.ps1. Read only the published artwork and the Windows icon.
[CmdletBinding()]
param([string]$ResourceZip)

$ErrorActionPreference = 'Stop'
$cache = Join-Path $PSScriptRoot '../check'
[void][IO.Directory]::CreateDirectory($cache)
$artFile = Join-Path $cache 'art.bin'
$iconFile = Join-Path $cache 'dragon.ico'
$url = 'https://github.com/JYG05/Gwen/releases/download/v0.1.3.6/Gwen-v0.1.3.6-windows-x64.zip'
$archiveHash = '35297aad78b7a8f531998984a27a79a9d917629e027e8030ab156632a62a95a1'
$imageHash = '8e60973549fbd04f39640f58d970e3ff8a778f5e56484bd22925a5ef77ecea89'
$artHash = '2f5f53b4222b232694c8507950331cc1f9bf2f40f9355d05651ec881c507e1a8'
$iconHash = 'be6d4db271fb3ddbe369af2031cd438e77f93bb88b5520f4b2ebbf2f1420ad7a'

function Test-ResourceFile([string]$Path, [string]$Expected) {
    return [IO.File]::Exists($Path) -and (Get-FileHash -LiteralPath $Path -Algorithm SHA256).Hash -eq $Expected
}

function Confirm-ResourceBytes([byte[]]$Data, [string]$Expected, [string]$Name) {
    if ([Convert]::ToHexString([Security.Cryptography.SHA256]::HashData($Data)) -ne $Expected) {
        throw "$Name failed SHA-256 verification."
    }
}

# An explicitly provided ZIP is always verified, even if a good cache exists.
if (!$ResourceZip -and (Test-ResourceFile $artFile $artHash) -and (Test-ResourceFile $iconFile $iconHash)) {
    Write-Host 'Using verified local Gwen resources.'
    return
}

$download = $null
try {
    if (!$ResourceZip) {
        $download = Join-Path $cache ([IO.Path]::GetRandomFileName())
        Write-Host 'Fetching the v0.1.3.6 release from GitHub for its artwork...'
        Invoke-WebRequest -Uri $url -OutFile $download -MaximumRetryCount 2 -TimeoutSec 180
        $ResourceZip = $download
    }
    if (!(Test-ResourceFile $ResourceZip $archiveHash)) {
        throw 'Missing or invalid ZIP (SHA-256 mismatch). Use the original Gwen-v0.1.3.6-windows-x64.zip.'
    }

    # Never extract arbitrary paths or launch anything from the downloaded archive.
    $archive = [IO.Compression.ZipFile]::OpenRead($ResourceZip)
    try {
        $entry = $archive.GetEntry('Gwen/WhiteDragon.exe')
        if (!$entry -or $entry.Length -ne 42874368) { throw 'Unexpected release contents.' }
        $bytes = [byte[]]::new($entry.Length)
        $stream = $entry.Open()
        try { $stream.ReadExactly($bytes, 0, $bytes.Length) } finally { $stream.Dispose() }
    } finally { $archive.Dispose() }
    Confirm-ResourceBytes $bytes $imageHash 'Release image'

    # These byte ranges belong only to the pinned release above. The 17 assets are
    # contiguous in .rdata with zero alignment padding. See assets.s and sky.s.
    $art = [byte[]]::new(0x28c1886 - 0x98b00)
    [Array]::Copy($bytes, 0x98b00, $art, 0, $art.Length)
    Confirm-ResourceBytes $art $artHash 'Artwork'

    # The PE stores the 128x128 icon without the single-entry ICO directory.
    $header = [Convert]::FromHexString('00000100010080800000010020007c7c000016000000')
    $icon = [byte[]]::new($header.Length + 31868)
    $header.CopyTo($icon, 0)
    [Array]::Copy($bytes, 0x28da978, $icon, $header.Length, 31868)
    Confirm-ResourceBytes $icon $iconHash 'Icon'

    [IO.File]::WriteAllBytes($artFile, $art)
    [IO.File]::WriteAllBytes($iconFile, $icon)
    Write-Host 'Verified the release, artwork and Windows icon.'
} finally {
    if ($download -and [IO.File]::Exists($download)) { [IO.File]::Delete($download) }
}
