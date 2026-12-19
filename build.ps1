#requires -Version 7.4
# Windows x64, MSYS2 UCRT64 / MinGW-w64. See BUILD.md.
[CmdletBinding()]
param(
    [ValidateNotNullOrEmpty()][string]$ResourceZip,
    [switch]$Tests,
    [switch]$Previews
)

$ErrorActionPreference = 'Stop'
if (!$IsWindows) { throw 'Build Gwen on Windows x64.' }
if ($ResourceZip) { $ResourceZip = (Resolve-Path -LiteralPath $ResourceZip).ProviderPath }

function Confirm-BuildStep([string]$Step) {
    if ($LASTEXITCODE -ne 0) { throw "$Step failed (exit $LASTEXITCODE)" }
}

function Build-GwenModule([string]$File, [string]$Name, [string[]]$Options, [string[]]$Objects) {
    Write-Host "Building $Name..."
    $warnings = @('-Wall', '-Wno-unknown-pragmas', '-Wno-missing-field-initializers',
                  '-Wno-misleading-indentation', '-Wno-unused-function')
    $libs = @('-lgdiplus', '-lshlwapi', '-lgdi32', '-luser32', '-lole32', '-lshell32',
              '-ldwmapi', '-lz', '-lcomctl32', '-ladvapi32', '-lshcore')
    g++ -pipe -O3 -std=c++17 @warnings -DNDEBUG -Isrc -Isrc/pet @Options -c $File -o "check/$Name.o"
    Confirm-BuildStep "Compile $Name"
    g++ -s -static "-Wl,--no-insert-timestamp" @Options "check/$Name.o" @Objects -o "check/$Name.exe" @libs
    Confirm-BuildStep "Link $Name"
}

Push-Location -LiteralPath $PSScriptRoot
try {
    $required = @('gcc', 'g++', 'windres')
    if ($Tests) { $required += 'python' }
    foreach ($tool in $required) {
        if (!(Get-Command $tool -CommandType Application -ErrorAction SilentlyContinue)) {
            throw "$tool is missing from PATH. See BUILD.md."
        }
    }
    foreach ($dir in 'check', 'dist', 'inspect') {
        [void][IO.Directory]::CreateDirectory((Join-Path $PWD.Path $dir))
    }

    $asmFlags = @()
    $iconFlags = @()
    if ($ResourceZip) {
        & ./tools/prepare-resources.ps1 -ResourceZip $ResourceZip
        $asmFlags = @('-Wa,--defsym,GWEN_RELEASE_ART=1')
        $iconFlags = @('--preprocessor-arg=-DGWEN_RELEASE_ART')
    } else {
        Write-Host 'Using the artwork in art/model and art/runtime.'
    }
    gcc @asmFlags -c src/pet/assets.s -o check/model.o
    Confirm-BuildStep 'Standing artwork'
    gcc @asmFlags -c src/sky.s -o check/sky.o
    Confirm-BuildStep 'Spell artwork'
    windres @iconFlags --preprocessor "gcc" --preprocessor-arg=-E --preprocessor-arg=-xc -i src/pet/app.rc -o check/icon.o -O coff
    Confirm-BuildStep 'Windows resources'
    $art = @('check/model.o', 'check/sky.o')
    $resources = $art + @('check/icon.o')
    Build-GwenModule src/pet/main.cpp WhiteDragon @('-municode', '-mwindows') $resources

    if ($Tests) {
        Build-GwenModule tools/check-data.cpp check-data @('-municode') @()
        Build-GwenModule tools/check-tasks.cpp check-tasks @() @()
        Build-GwenModule tools/check-window.cpp check-window @() $resources
        Build-GwenModule tools/check-menu.cpp check-menu @() $resources

        Write-Host 'Running local tests with synthetic data...'
        $self = Start-Process -FilePath (Join-Path $PWD.Path 'check/WhiteDragon.exe') -ArgumentList '--self-test' -WorkingDirectory $PWD.Path -WindowStyle Hidden -Wait -PassThru
        if ($self.ExitCode -ne 0) { throw "Desktop self-test failed (exit $($self.ExitCode))" }
        & ./check/check-window.exe
        Confirm-BuildStep 'Window and dial tests'
        & ./check/check-menu.exe
        Confirm-BuildStep 'Context menu tests'
        python -B tools/fixtures.py --motion
        Confirm-BuildStep 'Synthetic data and motion tests'
        Write-Host 'All tests passed.'
    }
    if ($Previews) {
        Build-GwenModule tools/preview.cpp preview @() $art
        & ./check/preview.exe
        Confirm-BuildStep 'Generate preview frames'
    }
    Copy-Item -LiteralPath check/WhiteDragon.exe -Destination dist/WhiteDragon.exe -Force
    Get-Item -LiteralPath dist/WhiteDragon.exe | Select-Object Name, Length, @{Name='Version';Expression={$_.VersionInfo.FileVersion}}
} finally { Pop-Location }
