param([ValidateSet("reference", "student")][string]$Mode = "reference")
$ErrorActionPreference = "Stop"
Push-Location $PSScriptRoot
try {
    if (-not (Get-Command gcc -ErrorAction SilentlyContinue) -or -not (Get-Command g++ -ErrorAction SilentlyContinue)) {
        throw "This script needs MinGW-w64 gcc and g++ on PATH. For Visual Studio, use the CMake steps in README.md."
    }
    $impl = "reference"
    $buildDir = "build"
    if ($Mode -eq "student") { $impl = "exercises"; $buildDir = "build-student" }
    New-Item -ItemType Directory -Force "$buildDir/bin" | Out-Null
    & gcc -std=c99 -O2 -Wall -Wextra -Wpedantic -Iinclude -c "$impl/pixel_ops.c" -o "$buildDir/pixel_ops.o"
    if ($LASTEXITCODE -ne 0) { throw "C compilation failed" }
    $common = @("-std=c++17", "-O2", "-Wall", "-Wextra", "-Wpedantic", "-Iinclude",
        "src/formats.cpp", "src/camera.cpp", "src/io.cpp", "$impl/demosaic.cpp", "$impl/pack420.cpp", "$buildDir/pixel_ops.o")
    & g++ @common src/main.cpp -pthread -o "$buildDir/bin/image_lab.exe"
    if ($LASTEXITCODE -ne 0) { throw "C++ application compilation failed" }
    & g++ @common tests/test_lab.cpp -o "$buildDir/bin/lab_tests.exe"
    if ($LASTEXITCODE -ne 0) { throw "C++ test compilation failed" }
    Write-Host "Built $Mode in $buildDir/bin"
} finally {
    Pop-Location
}
