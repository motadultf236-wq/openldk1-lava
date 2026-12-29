param(
    [string]$InstallRoot = (Split-Path -Parent $PSScriptRoot)
)

$ErrorActionPreference = "Stop"
$InstallRoot = [System.IO.Path]::GetFullPath($InstallRoot)
$bin = Join-Path $InstallRoot "bin"
$icon = Join-Path $InstallRoot "assets\lava.ico"

$required = @("lav.exe", "lava.exe", "lavac.exe", "lavaw.exe")
foreach ($file in $required) {
    if (!(Test-Path (Join-Path $bin $file))) {
        throw "Missing $file. Build LAVA first using tools\build.ps1."
    }
}
if (!(Test-Path $icon)) { throw "Missing LAVA icon: $icon" }

$classes = @(
    @{ Extension = ".lava"; ProgId = "LAVA.Source"; Description = "LAVA Source File"; Exe = "lavac.exe"; Args = '"%1"' },
    @{ Extension = ".lavc"; ProgId = "LAVA.CompiledClass"; Description = "LAVA Compiled Class"; Exe = "lava.exe"; Args = '"%1"' },
    @{ Extension = ".lav"; ProgId = "LAVA.Program"; Description = "LAVA Executable"; Exe = "lav.exe"; Args = '-run "%1"' }
)

foreach ($item in $classes) {
    $extensionKey = "HKCU:\Software\Classes\$($item.Extension)"
    $classKey = "HKCU:\Software\Classes\$($item.ProgId)"
    New-Item -Path $extensionKey -Force | Out-Null
    Set-Item -Path $extensionKey -Value $item.ProgId

    New-Item -Path $classKey -Force | Out-Null
    Set-Item -Path $classKey -Value $item.Description

    New-Item -Path "$classKey\DefaultIcon" -Force | Out-Null
    Set-Item -Path "$classKey\DefaultIcon" -Value ('"' + $icon + '",0')

    $exePath = Join-Path $bin $item.Exe
    New-Item -Path "$classKey\shell\open\command" -Force | Out-Null
    $command = '"' + $exePath + '" ' + $item.Args
    Set-Item -Path "$classKey\shell\open\command" -Value $command
}

Write-Host "LAVA file types registered for this Windows user." -ForegroundColor Green
Write-Host "Extensions: .lava, .lavc, .lav"
Write-Host "Windows may need Explorer restart or sign-out to refresh icons."
