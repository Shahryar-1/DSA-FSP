param([switch]$Test, [switch]$Scenarios, [string]$Compiler = '')
$ErrorActionPreference = 'Stop'
Push-Location $PSScriptRoot
try {
    if (-not $Compiler) {
        if (Test-Path 'C:/msys64/ucrt64/bin/g++.exe') { $Compiler = 'C:/msys64/ucrt64/bin/g++.exe' }
        else { $Compiler = (Get-Command g++ -ErrorAction Stop).Source }
    }
    $compilerPath = (Get-Command $Compiler -ErrorAction Stop).Source
    $env:PATH = (Split-Path $compilerPath -Parent) + ';' + $env:PATH
    New-Item -ItemType Directory -Force build | Out-Null
    New-Item -ItemType Directory -Force output | Out-Null
    $sources = @(Get-ChildItem dsa/*.cpp, sim/*.cpp | ForEach-Object FullName)
    $arguments = @('-std=c++11', '-Wall', '-Wextra', '-Wpedantic')
    if ($Test) {
        $arguments += '-DTRAFFICMIND_ALL_TESTS'
        $sources += @(Get-ChildItem tests/*.cpp | ForEach-Object FullName)
        $output = 'build/trafficmind-tests.exe'
    } else {
        $sources += @('main.cpp', 'demo/Demonstrations.cpp')
        $output = 'build/trafficmind.exe'
    }
    & $compilerPath @arguments @sources -o $output
    if ($LASTEXITCODE -ne 0) { throw 'Compilation failed.' }
    if ($Scenarios -and -not $Test) { & (Join-Path $PSScriptRoot $output) --scenarios }
    else { & (Join-Path $PSScriptRoot $output) }
    if ($LASTEXITCODE -ne 0) { throw 'Program or tests failed.' }
} finally { Pop-Location }
