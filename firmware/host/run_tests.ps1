# Build and run the TOTP host test with the QMK-bundled MSYS2 gcc.
# Usage:  powershell -ExecutionPolicy Bypass -File firmware/host/run_tests.ps1
# Exit code: 0 = all vectors pass, non-zero = build failure or failing vectors.

$ErrorActionPreference = "Stop"

$gccBin = "C:\QMK_MSYS\mingw64\bin"
if (-not (Test-Path (Join-Path $gccBin "gcc.exe"))) {
    throw "gcc not found in '$gccBin'. Edit `$gccBin in this script to point at a host C compiler."
}
$env:Path = "$gccBin;" + $env:Path

$root = Resolve-Path (Join-Path $PSScriptRoot "..\..")
Push-Location $root
try {
    gcc -std=c11 -Wall -Wextra -O2 -I firmware/components/totp `
        firmware/components/totp/totp.c `
        firmware/host/hmac_sha1_host.c `
        firmware/host/test_totp_vectors.c `
        -o firmware\host\totp_vectors.exe
    if ($LASTEXITCODE -ne 0) { throw "build failed (gcc exit $LASTEXITCODE)" }

    & .\firmware\host\totp_vectors.exe
    Write-Host "run exit: $LASTEXITCODE"
    exit $LASTEXITCODE
}
finally {
    Pop-Location
}
