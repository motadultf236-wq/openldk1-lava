$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
& (Join-Path $PSScriptRoot "build.ps1")
if ($LASTEXITCODE -ne 0) { throw "Build failed." }

$example = Join-Path $root "examples\HelloLava.lava"
$lavac = Join-Path $root "bin\lavac.exe"
$lava = Join-Path $root "bin\lava.exe"
$lav = Join-Path $root "bin\lav.exe"

Push-Location (Split-Path $example -Parent)
try {
    & $lavac $example
    if ($LASTEXITCODE -ne 0) { throw "lavac failed." }
    & $lava (Join-Path (Split-Path $example -Parent) "HelloLava.lavc")
    if ($LASTEXITCODE -ne 0) { throw "lava packager failed." }
    & $lav -run (Join-Path (Split-Path $example -Parent) "HelloLava.lav")
    if ($LASTEXITCODE -ne 0) { throw "lav runtime failed." }
}
finally { Pop-Location }
