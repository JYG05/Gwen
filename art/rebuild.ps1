#requires -Version 7.4
# Optional art build. The normal desktop build only needs the checked-in assets.
[CmdletBinding()]
param(
    [ValidateSet('Model', 'Standing', 'Frames', 'Lift', 'Instrument', 'Dials', 'All')]
    [string]$Part = 'Model',
    [switch]$Verify
)
$ErrorActionPreference = 'Stop'
if (!$IsWindows) { throw 'The original drawing tools require Windows and GDI+.' }
$art = $PSScriptRoot
$repo = Split-Path -Parent $art
$work = Join-Path $repo 'check/art-work'
$result = Join-Path $repo 'check/art-output'
$produced = [Collections.Generic.List[string]]::new()

function New-ArtFolder([string]$Path) {
    [void][IO.Directory]::CreateDirectory($Path)
}
function Copy-ArtFile([string]$From, [string]$To) {
    New-ArtFolder (Split-Path -Parent $To)
    Copy-Item -LiteralPath $From -Destination $To -Force
}
function Copy-ArtSources([string]$From, [string]$To) {
    foreach ($item in Get-ChildItem -LiteralPath $From -File -Recurse) {
        Copy-ArtFile $item.FullName (Join-Path $To ([IO.Path]::GetRelativePath($From,$item.FullName)))
    }
}
function Publish-ArtFile([string]$From, [string]$Relative) {
    Copy-ArtFile $From (Join-Path $result $Relative)
    $produced.Add($Relative)
}
function Get-ArtInput([string]$Relative) {
    if ($produced.Contains($Relative)) { return Join-Path $result $Relative }
    return Join-Path $repo $Relative
}
function Confirm-ArtStep([string]$Step) {
    if ($LASTEXITCODE -ne 0) { throw "$Step failed with exit code $LASTEXITCODE" }
}
function Build-ArtTool([string]$Source, [string]$Name, [string[]]$Flags = @(), [string[]]$Inputs = @()) {
    Write-Host "Building $Name..."
    g++ -pipe -std=c++17 -O3 @Flags -c $Source -o "check/$Name.o"
    Confirm-ArtStep "Compile $Name"
    g++ -s -static @Flags "check/$Name.o" @Inputs -o "check/$Name.exe" -lgdiplus -lshlwapi -lgdi32 -lole32 -luser32 -lshell32 -lz
    Confirm-ArtStep "Link $Name"
}
function Start-ArtStage([string]$Name) {
    $dir = Join-Path $work $Name
    New-ArtFolder (Join-Path $dir 'check')
    Push-Location -LiteralPath $dir
}
function Export-Standing {
    Start-ArtStage 'sleeves'
    try {
        Copy-ArtSources "$art/standing/sleeves/source" "$work/sleeves/source"
        Build-ArtTool source/final.cpp sleeves
        & ./check/sleeves.exe
        Confirm-ArtStep 'Sleeves and tail'
    } finally { Pop-Location }
    Start-ArtStage 'hair'
    try {
        Copy-ArtSources "$art/standing/hair/source" "$work/hair/source"
        Copy-ArtFile "$work/sleeves/Standing-final.png" "$work/hair/source/approved.png"
        Build-ArtTool source/compose.cpp hair
        & ./check/hair.exe 7  # The approved portrait used seven samples per axis.
        Confirm-ArtStep 'Standing portrait'
        Publish-ArtFile 'Standing.png' 'art/character/Standing-soft.png'
    } finally { Pop-Location }
}
function Export-Model {
    Start-ArtStage 'rig'
    try {
        Copy-ArtSources "$art/rig" "$work/rig"
        New-ArtFolder "$work/rig/dist/model"
        foreach ($file in Get-ChildItem -LiteralPath "$art/character" -Filter '*.png' -File) {
            Copy-ArtFile (Get-ArtInput "art/character/$($file.Name)") "$work/rig/assets/$($file.Name)"
        }
        Build-ArtTool src/atlas.cpp atlas @('-O2')
        & ./check/atlas.exe
        Confirm-ArtStep 'Atlas'
        python -B src/rig.py
        Confirm-ArtStep 'Character rig'
        gcc -c src/assets.s -o check/assets.o
        Confirm-ArtStep 'Embedded model'
        Build-ArtTool src/proof.cpp proof @() @('check/assets.o')
        & ./check/proof.exe
        Confirm-ArtStep 'Registration and motion sampling'
        python -B src/motions.py
        Confirm-ArtStep 'Motion curves'
        & ./src/icon.ps1
        Publish-ArtFile 'src/dragon.ico' 'art/runtime/dragon.ico'
        Publish-ArtFile 'src/fields.h' 'src/pet/fields.h'
        foreach ($file in Get-ChildItem -LiteralPath "$art/model" -File) {
            Publish-ArtFile "dist/model/$($file.Name)" "art/model/$($file.Name)"
        }
    } finally { Pop-Location }
}
function Export-Instrument {
    Start-ArtStage 'instrument'
    try {
        New-ArtFolder "$work/instrument/proof"
        Copy-ArtSources "$art/instrument/src" "$work/instrument/src"
        Copy-ArtFile "$art/character/dragon-open-palm.png" "$work/instrument/layers/dragon-open-palm.png"
        foreach ($name in 'test','stellar','curves') {
            Build-ArtTool "src/$name.cpp" $name @('-finput-charset=UTF-8','-fwide-exec-charset=UTF-16LE','-fopenmp')
            & "./check/$name.exe"
            Confirm-ArtStep "Instrument $name"
        }
        node "$art/instrument/render.cjs"
        Confirm-ArtStep 'Instrument composite'
        Publish-ArtFile 'layers/instrument-392.png' 'art/character/instrument-392.png'
        foreach ($file in 'A4-Greek-ink-2048.png','layers/A4-Greek-ink-layers.svg','Dragon-stellar-palm.svg','Dragon-stellar-palm.png') {
            Publish-ArtFile $file "art/instrument/$file"
        }
    } finally { Pop-Location }
}
function Export-Dials {
    Start-ArtStage 'dials'
    try {
        node "$art/dials/render.cjs" "$work/dials"
        Confirm-ArtStep 'Dial plates'
        foreach ($file in Get-ChildItem -LiteralPath "$art/dials" -Filter '*.svg' -File) {
            Publish-ArtFile "$($file.BaseName).png" "art/runtime/$($file.BaseName).png"
        }
    } finally { Pop-Location }
}
function Export-Frames {
    Start-ArtStage 'lift'
    try {
        Copy-ArtSources "$art/lift/source" "$work/lift/source"
        Copy-ArtFile (Get-ArtInput 'art/character/Standing-soft.png') "$work/lift/source/standing.png"
        foreach ($dir in 'check/front','check/reach','inspect/reach','L','front/L') {
            New-ArtFolder "$work/lift/$dir"
        }
        # The turn uses the previous pose as a reference. A separate shoulder
        # and occlusion pass is applied to those first 30 full-body drawings.
        Build-ArtTool source/render.cpp start
        & ./check/start.exe | Select-Object -Last 1
        Confirm-ArtStep 'Frames 1-15'
        Copy-ArtFile 'check/L15.png' "$work/lift/L/15.png"
        Build-ArtTool source/turn/render.cpp turn
        & ./check/turn.exe | Select-Object -Last 1
        Confirm-ArtStep 'Frames 16-30'
        foreach ($n in 1..30) {
            $png = '{0:D2}.png' -f $n
            Copy-ArtFile "check/L$png" "$work/lift/L/$png"
        }
        Build-ArtTool source/front/render.cpp front
        & ./check/front.exe all | Select-Object -Last 1
        Confirm-ArtStep 'Shoulder registration'
        Build-ArtTool source/reach/create.cpp raise @('-O2')
        & ./check/raise.exe 31 74
        Confirm-ArtStep 'Frames 31-74'
        if ($Verify) {
            # Validate against the approved frames, independent of the intermediate drawings.
            Copy-ArtSources "$art/lift/frames" "$work/lift/approved"
            Build-ArtTool source/reach/verify.cpp inspect @('-O2')
            & ./check/inspect.exe | Select-Object -Last 2
            Confirm-ArtStep 'Sleeve, hand and joint continuity'
        }
        foreach ($n in 1..74) {
            $png = '{0:D2}.png' -f $n
            $path = if ($n -le 30) { "front/L/$png" } else { "check/reach/L$png" }
            Publish-ArtFile $path "art/lift/frames/$png"
        }
    } finally { Pop-Location }
}
function Export-Lift {
    Start-ArtStage 'pack'
    try {
        Copy-ArtSources "$art/lift/source" "$work/pack/lift/source"
        Copy-ArtFile "$art/lift/strand.cpp" "$work/pack/lift/strand.cpp"
        Copy-ArtFile (Get-ArtInput 'art/character/Standing-soft.png') "$work/pack/lift/source/standing.png"
        Copy-ArtFile (Get-ArtInput 'art/model/Dragon.png') "$work/pack/model/Dragon.png"
        foreach ($n in 1..74) {
            $png = '{0:D2}.png' -f $n
            Copy-ArtFile (Get-ArtInput "art/lift/frames/$png") "$work/pack/lift/frames/$png"
        }
        New-ArtFolder "$work/pack/runtime"
        Build-ArtTool lift/strand.cpp strand @('-Ilift/source')
        & ./check/strand.exe
        Confirm-ArtStep 'Two-sided exposure pack'
        Publish-ArtFile 'runtime/lift.wd' 'art/runtime/lift.wd'
    } finally { Pop-Location }
}
if ($Part -in 'All','Standing')   { Export-Standing }
if ($Part -in 'All','Instrument') { Export-Instrument }
if ($Part -in 'All','Model')      { Export-Model }
if ($Part -in 'All','Frames')     { Export-Frames }
if ($Part -in 'All','Lift')       { Export-Lift }
if ($Part -in 'All','Dials')      { Export-Dials }

if ($Verify) {
    $different = foreach ($name in $produced) {
        $old = Join-Path $repo $name
        $new = Join-Path $result $name
        if ($name -match '\.(h|json)$') {
            # No line ending dependency for the generated Windows text files.
            if ([IO.File]::ReadAllText($old).Replace([Environment]::NewLine, "`n").TrimEnd() -cne
                [IO.File]::ReadAllText($new).Replace([Environment]::NewLine, "`n").TrimEnd()) { $name }
        } elseif ((Get-FileHash -LiteralPath $old).Hash -ne (Get-FileHash -LiteralPath $new).Hash) { $name }
    }
    if ($different) { throw "Different assets: $($different -join ', ')" }
    Write-Host "Verified $($produced.Count) generated files."
}
Write-Host "Output: $result"
