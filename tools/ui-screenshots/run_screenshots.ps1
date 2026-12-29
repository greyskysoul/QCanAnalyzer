param(
    [ValidateSet('zh_CN', 'en_US', 'all')]
    [string]$Locale = 'all',
    [string]$BuildDir = '',
    [string]$Qmake = '',
    [string]$Make = '',
    [switch]$NoBuild
)

$ErrorActionPreference = 'Stop'

$toolDir = $PSScriptRoot
$repoRoot = Split-Path -Parent (Split-Path -Parent $toolDir)
$proFile = Join-Path $toolDir 'ui-screenshots.pro'
if ([string]::IsNullOrWhiteSpace($BuildDir))
{
    $BuildDir = Join-Path $repoRoot 'build\ui-screenshots'
}
$BuildDir = [System.IO.Path]::GetFullPath($BuildDir)
$outDir = Join-Path $BuildDir 'out'

function Resolve-Tool([string]$Explicit, [string[]]$Names)
{
    if ($Explicit)
    {
        if (Test-Path -LiteralPath $Explicit)
        {
            return (Resolve-Path -LiteralPath $Explicit).Path
        }
        $command = Get-Command $Explicit -ErrorAction SilentlyContinue
        if ($command) { return $command.Source }
        throw "Tool not found: $Explicit"
    }
    foreach ($name in $Names)
    {
        $command = Get-Command $name -ErrorAction SilentlyContinue
        if ($command) { return $command.Source }
    }
    return $null
}

$qmakeExe = Resolve-Tool $Qmake @('qmake', 'qmake6')
if (-not $qmakeExe)
{
    throw 'qmake was not found. Add Qt bin to PATH or pass -Qmake <path>.'
}
$qtBin = Split-Path -Parent $qmakeExe
if ($env:PATH -notlike "*$qtBin*") { $env:PATH = "$qtBin;$env:PATH" }

$makeExe = Resolve-Tool $Make @('mingw32-make', 'make')
if (-not $makeExe)
{
    throw 'make was not found. Add MinGW bin to PATH or pass -Make <path>.'
}
$makeBin = Split-Path -Parent $makeExe
if ($env:PATH -notlike "*$makeBin*") { $env:PATH = "$makeBin;$env:PATH" }

# The executable imports the vendor adapters even though screenshots use MockCAN.
foreach ($dllDir in @('third_party\zcan', 'third_party\zcanfd', 'third_party\pcan'))
{
    $vendorBin = Join-Path $repoRoot $dllDir
    if (Test-Path -LiteralPath $vendorBin)
    {
        $env:PATH = "$vendorBin;$env:PATH"
    }
}

if (-not $NoBuild)
{
    New-Item -ItemType Directory -Force -Path $BuildDir | Out-Null
    Push-Location $BuildDir
    try
    {
        & $qmakeExe $proFile 'CONFIG+=release'
        if ($LASTEXITCODE -ne 0) { throw "qmake failed with exit code $LASTEXITCODE" }
        & $makeExe -j4
        if ($LASTEXITCODE -ne 0) { throw "Build failed with exit code $LASTEXITCODE" }
    }
    finally
    {
        Pop-Location
    }
}

$exeCandidates = @(
    (Join-Path $BuildDir 'ui-screenshots.exe'),
    (Join-Path $BuildDir 'ui-screenshots'),
    (Join-Path $BuildDir 'release\ui-screenshots.exe'),
    (Join-Path $BuildDir 'release\ui-screenshots')
)
$exe = $exeCandidates | Where-Object { Test-Path -LiteralPath $_ } | Select-Object -First 1
if (-not $exe)
{
    throw "Screenshot executable not found under $BuildDir. Run without -NoBuild first."
}

New-Item -ItemType Directory -Force -Path $outDir | Out-Null
$env:UI_SCREENSHOT_OUT_DIR = $outDir

$locales = if ($Locale -eq 'all') { @('zh_CN', 'en_US') } else { @($Locale) }
$suffixes = @()
foreach ($item in $locales)
{
    Write-Host "==> $item"
    & $exe $item
    if ($LASTEXITCODE -ne 0) { throw "Screenshot generation failed for $item (exit $LASTEXITCODE)" }
    $suffixes += if ($item -eq 'en_US') { 'en' } else { 'zh' }
}

Get-ChildItem -LiteralPath $outDir -Filter '*.png' |
    Where-Object { $suffixes -contains ($_.BaseName -replace '^.*_', '') } |
    Sort-Object Name |
    Format-Table Name, Length, LastWriteTime -AutoSize

Write-Host "Output directory: $outDir"
