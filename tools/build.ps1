$ErrorActionPreference = "Stop"

$root = Split-Path -Parent $PSScriptRoot
Push-Location $root

try {
    # Find compiler from PATH.
    $gppCommand = Get-Command g++ -CommandType Application -ErrorAction Stop
    $gpp = $gppCommand.Path

    if ([string]::IsNullOrWhiteSpace($gpp)) {
        $gpp = $gppCommand.Definition
    }

    if (!(Test-Path $gpp)) {
        throw "Could not locate g++.exe"
    }

    # Find windres beside g++ or through PATH.
    $compilerDir = [System.IO.Path]::GetDirectoryName($gpp)
    $windres = Join-Path $compilerDir "windres.exe"

    if (!(Test-Path $windres)) {
        $windresCommand = Get-Command windres -CommandType Application -ErrorAction SilentlyContinue

        if ($windresCommand) {
            $windres = $windresCommand.Path
            if ([string]::IsNullOrWhiteSpace($windres)) {
                $windres = $windresCommand.Definition
            }
        }
    }

    if (!$windres -or !(Test-Path $windres)) {
        throw "windres.exe not found. Required for the LAVA icon."
    }

    Write-Host "=== LAVA BUILD SYSTEM ===" -ForegroundColor Cyan
    Write-Host "Compiler: $gpp"
    Write-Host "Resource compiler: $windres"

    New-Item -ItemType Directory -Force -Path "build","bin" | Out-Null

    $resourceObject = Join-Path $root "build\lava_icon.o"

    if (!(Test-Path "resources\lava.rc")) {
        throw "resources\lava.rc is missing."
    }

    if (!(Test-Path "assets\lava.ico")) {
        throw "assets\lava.ico is missing."
    }

    Write-Host "`nCompiling LAVA icon..."

    & $windres "resources/lava.rc" -O coff -o $resourceObject

    if ($LASTEXITCODE -ne 0) {
        throw "Icon resource compilation failed."
    }

    function Build-LavaExe(
        [string]$Source,
        [string]$Output,
        [switch]$Gui
    ) {
        $sourcePath = Join-Path $root $Source
        $commonPath = Join-Path $root "src\lava_common.cpp"
        $outputPath = Join-Path $root "bin\$Output"
        $includePath = Join-Path $root "include"

        if (!(Test-Path $sourcePath)) {
            throw "Missing source: $sourcePath"
        }

        $arguments = @(
            "-std=c++17",
            "-O2",
            "-Wall",
            "-Wextra",
            "-I$includePath",
            $sourcePath,
            $commonPath,
            $resourceObject,
            "-o",
            $outputPath
        )

        if ($Gui) {
            $arguments += @("-mwindows", "-lshell32")
        }

        Write-Host "`nBuilding $Output..." -ForegroundColor Yellow

        & $gpp @arguments

        if ($LASTEXITCODE -ne 0) {
            throw "Compilation failed: $Output"
        }

        Write-Host "SUCCESS: $Output" -ForegroundColor Green
    }

    Build-LavaExe "src\lav.cpp" "lav.exe"
    Build-LavaExe "src\lavaw.cpp" "lavaw.exe" -Gui
    Build-LavaExe "src\lconsole.cpp" "lconsole.exe"
    Build-LavaExe "src\lavac.cpp" "lavac.exe"
    Build-LavaExe "src\lava.cpp" "lava.exe"

    Write-Host "`n================================" -ForegroundColor Green
    Write-Host "     LAVA 0.1 BUILD SUCCESS"
    Write-Host "================================" -ForegroundColor Green

    Get-ChildItem "bin\*.exe" | Select-Object Name, Length

    Write-Host "`nExecutables: $root\bin"
}
finally {
    Pop-Location
}