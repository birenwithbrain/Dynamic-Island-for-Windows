[CmdletBinding()]
param(
    [string]$WindhawkRoot,
    [string]$SourcePath = (Join-Path $PSScriptRoot "..\dynamic-island-for-windows.wh.cpp"),
    [string]$OutputPath = (Join-Path $PSScriptRoot "..\build\windhawk-check\dynamic-island-for-windows.dll")
)

$ErrorActionPreference = "Stop"

if ([string]::IsNullOrWhiteSpace($WindhawkRoot)) {
    $candidateRoots = @()
    if ($env:ProgramFiles) {
        $candidateRoots += Join-Path $env:ProgramFiles "Windhawk"
    }
    $programFilesX86 = [Environment]::GetEnvironmentVariable("ProgramFiles(x86)")
    if ($programFilesX86) {
        $candidateRoots += Join-Path $programFilesX86 "Windhawk"
    }

    $candidateRoots = @($candidateRoots | Where-Object { Test-Path -LiteralPath $_ })
    if ($candidateRoots.Count -eq 0) {
        throw "Windhawk installation not found. Pass -WindhawkRoot with the installation directory."
    }
    $WindhawkRoot = $candidateRoots[0]
}

$WindhawkRoot = [IO.Path]::GetFullPath($WindhawkRoot)
$SourcePath = [IO.Path]::GetFullPath($SourcePath)
$OutputPath = [IO.Path]::GetFullPath($OutputPath)

$compiler = Join-Path $WindhawkRoot "Compiler\bin\clang++.exe"
$includeDirectory = Join-Path $WindhawkRoot "Compiler\include"
$apiHeader = Join-Path $includeDirectory "windhawk_api.h"
$engineRoot = Join-Path $WindhawkRoot "Engine"

foreach ($requiredPath in @($compiler, $apiHeader, $SourcePath)) {
    if (-not (Test-Path -LiteralPath $requiredPath -PathType Leaf)) {
        throw "Required file not found: $requiredPath. Ensure Windhawk development tools are installed."
    }
}

if (-not (Test-Path -LiteralPath $includeDirectory -PathType Container)) {
    throw "Windhawk compiler include directory not found: $includeDirectory"
}

$engineLibrary = Get-ChildItem -Path $engineRoot -Directory -ErrorAction SilentlyContinue |
    Sort-Object Name -Descending |
    ForEach-Object {
        $candidate = Join-Path $_.FullName "64\windhawk.lib"
        if (Test-Path -LiteralPath $candidate -PathType Leaf) {
            Get-Item -LiteralPath $candidate
        }
    } |
    Select-Object -First 1

if (-not $engineLibrary) {
    throw "Could not find Engine\<version>\64\windhawk.lib under $engineRoot."
}

$source = Get-Content -LiteralPath $SourcePath -Raw
$idMatch = [regex]::Match($source, '(?m)^//\s*@id\s+([^\s]+)\s*$')
$versionMatch = [regex]::Match($source, '(?m)^//\s*@version\s+([^\s]+)\s*$')
$compilerOptionsMatch = [regex]::Match($source, '(?m)^//\s*@compilerOptions\s+(.+?)\s*$')

if (-not $idMatch.Success -or -not $versionMatch.Success) {
    throw "Could not read @id and @version from the Windhawk manifest."
}
if (-not $compilerOptionsMatch.Success) {
    throw "Could not read @compilerOptions from the Windhawk manifest."
}

$modId = $idMatch.Groups[1].Value
$modVersion = $versionMatch.Groups[1].Value
$linkOptions = @([regex]::Split($compilerOptionsMatch.Groups[1].Value.Trim(), '\s+') |
    Where-Object { $_ })

$outputDirectory = Split-Path -Parent $OutputPath
New-Item -ItemType Directory -Path $outputDirectory -Force | Out-Null

$definesHeader = Join-Path $env:TEMP ("windhawk-mod-defines-" + $PID + ".h")
$definesContent = @"
#define WH_MOD_ID L"$modId"
#define WH_MOD_VERSION L"$modVersion"
"@
[IO.File]::WriteAllText($definesHeader, $definesContent, [Text.Encoding]::ASCII)

$arguments = @(
    "-std=c++23",
    "-O2",
    "-shared",
    "-target", "x86_64-w64-mingw32",
    "-DWH_MOD",
    "-DUNICODE",
    "-D_UNICODE",
    "-DWINVER=0x0A00",
    "-D_WIN32_WINNT=0x0A00",
    "-D_WIN32_IE=0x0A00",
    "-DNTDDI_VERSION=0x0A000008",
    "-D__USE_MINGW_ANSI_STDIO=0",
    "-include", $definesHeader,
    "-include", $apiHeader,
    "-I", $includeDirectory,
    "-Wno-pragma-pack",
    "-Wno-pragma-system-header-outside-header",
    "-Wl,--export-all-symbols",
    $SourcePath,
    $engineLibrary.FullName
) + $linkOptions + @("-o", $OutputPath)

Write-Host "Windhawk compiler: $compiler"
Write-Host "Windhawk engine import library: $($engineLibrary.FullName)"
Write-Host "Source: $SourcePath"
Write-Host "Target: x86_64-w64-mingw32"
Write-Host "Building x64 Windhawk DLL..."

try {
    & $compiler @arguments
    if ($LASTEXITCODE -ne 0) {
        throw "Windhawk compilation failed with exit code $LASTEXITCODE."
    }
}
finally {
    Remove-Item -LiteralPath $definesHeader -Force -ErrorAction SilentlyContinue
}

$artifact = Get-Item -LiteralPath $OutputPath
$hash = Get-FileHash -LiteralPath $OutputPath -Algorithm SHA256
Write-Host ""
Write-Host "Build succeeded."
Write-Host "Artifact: $($artifact.FullName)"
Write-Host "Size: $($artifact.Length) bytes"
Write-Host "SHA256: $($hash.Hash)"
