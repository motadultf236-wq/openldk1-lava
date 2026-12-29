$ErrorActionPreference = "Stop"
$extensions = @(".lava", ".lavc", ".lav")
$progIds = @("LAVA.Source", "LAVA.CompiledClass", "LAVA.Program")
foreach ($key in $extensions) {
    Remove-Item -Path "HKCU:\Software\Classes\$key" -Recurse -Force -ErrorAction SilentlyContinue
}
foreach ($key in $progIds) {
    Remove-Item -Path "HKCU:\Software\Classes\$key" -Recurse -Force -ErrorAction SilentlyContinue
}
Write-Host "LAVA file associations removed for this Windows user." -ForegroundColor Yellow
