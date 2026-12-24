#Requires -Version 7.0
$ErrorActionPreference = 'Stop'
$build = Join-Path $PSScriptRoot 'build-vs2026'
$exe = Join-Path $build 'tools\manager\Release\AnvilManager.exe'

try {
    if (-not (Test-Path -LiteralPath "$build\CMakeCache.txt")) {
        Write-Host 'Configuring Visual Studio 2026 (x64)...'
        cmake -S $PSScriptRoot -B $build -G 'Visual Studio 18 2026' -A x64
        if ($LASTEXITCODE -ne 0) { throw "CMake configuration failed ($LASTEXITCODE)." }
    }

    Write-Host 'Building Anvil Manager (Release)...'
    cmake --build $build --config Release --target anvil_manager --parallel
    if ($LASTEXITCODE -ne 0) { throw "Build failed ($LASTEXITCODE). See the errors above." }
    if (-not (Test-Path -LiteralPath $exe -PathType Leaf)) { throw "Missing output: $exe" }
    Write-Host "Build succeeded. Output: $exe" -ForegroundColor Green
}
catch {
    Write-Host $_.Exception.Message -ForegroundColor Red
    exit 1
}
finally {
    Read-Host 'Press Enter to close' | Out-Null
}
