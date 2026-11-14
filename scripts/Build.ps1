param(
    [ValidateSet('App','Module1','Module2','Module3','Stress','All')][string]$Target = 'App',
    [string]$Compiler = $env:TRAFFICMIND_CXX,
    [string]$OutputDirectory = 'build',
    [switch]$Run
)
$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path $PSScriptRoot -Parent
Push-Location $projectRoot
try {
    if (-not $Compiler) {
        if (Test-Path -LiteralPath 'C:/msys64/ucrt64/bin/g++.exe') { $Compiler = 'C:/msys64/ucrt64/bin/g++.exe' }
        else {
            $found = Get-Command g++ -CommandType Application -ErrorAction SilentlyContinue | Select-Object -First 1
            if (-not $found) { throw 'No g++ found. Supply -Compiler or set TRAFFICMIND_CXX.' }
            $Compiler = $found.Source
        }
    }
    if (-not (Test-Path -LiteralPath $Compiler -PathType Leaf)) { throw "Compiler not found: $Compiler" }
    $compilerPath = (Resolve-Path -LiteralPath $Compiler).Path
    $env:PATH = (Split-Path $compilerPath -Parent) + ';' + $env:PATH
    New-Item -ItemType Directory -Force -Path $OutputDirectory | Out-Null
    $dsa = @(Get-ChildItem dsa/*.cpp | ForEach-Object FullName)
    $engine = @(Get-ChildItem engine/*.cpp | ForEach-Object FullName)
    $backend = @(Get-ChildItem backend/*.cpp | ForEach-Object FullName)
    $targets = if ($Target -eq 'All') { @('App','Module1','Module2','Module3') } else { @($Target) }
    foreach ($item in $targets) {
        $arguments = @('-std=c++11','-Wall','-Wextra','-Wpedantic','-g','-O0')
        switch ($item) {
            'App' {
                $arguments += @('main.cpp','demo/Demonstrations.cpp','demo/TrafficSimulationDemo.cpp') + $dsa + $engine + $backend + @('-lws2_32','-o','build/trafficmind.exe')
            }
            'Module1' {
                $arguments += @('-DTRAFFICMIND_ALL_TESTS','tests/TestAll.cpp','tests/TestLinkedQueue.cpp','tests/TestPriorityQueue.cpp','tests/TestStack.cpp','tests/TestHashTable.cpp','tests/TestGraph.cpp','tests/TestHelper.cpp') + $dsa + @('-o','build/test_all.exe')
            }
            'Module2' {
                $arguments += @('-DTRAFFICMIND_ENGINE_TESTS','tests/TestEngineAll.cpp','tests/TestVehicle.cpp','tests/TestLane.cpp','tests/TestIntersection.cpp','tests/TestSignalController.cpp','tests/TestEmergencyManager.cpp','tests/TestTrafficEngine.cpp','tests/TestTrafficIntegration.cpp','tests/TestHelper.cpp') + $dsa + $engine + @('-o','build/test_engine_all.exe')
            }
            'Module3' {
                $arguments += @('-DTRAFFICMIND_BACKEND_TESTS','tests/TestBackendAll.cpp','tests/TestTrafficManager.cpp','tests/TestSimulation.cpp','tests/TestAnalytics.cpp','tests/TestSerializer.cpp','tests/TestApiIntegration.cpp','tests/TestHelper.cpp') + $dsa + $engine + $backend + @('-lws2_32','-o','build/test_backend_all.exe')
            }
            'Stress' {
                $arguments += @('tests/TestStress.cpp') + $dsa + $engine + $backend + @('-lws2_32','-o','build/test_stress.exe')
            }
        }
        # The target declarations share one source list; only output paths vary.
        $arguments[$arguments.Count - 1] = Join-Path $OutputDirectory (Split-Path $arguments[-1] -Leaf)
        $output = & $compilerPath @arguments 2>&1
        $exit = $LASTEXITCODE
        $output | Set-Content (Join-Path $OutputDirectory "compile_$item.log")
        $output | Write-Output
        if ($exit -ne 0) { throw "$item compilation failed ($exit)." }
        Write-Output "$item compiled successfully."
    }
    if ($Run) {
        if ($Target -ne 'App' -and $Target -ne 'All') { throw '-Run requires App or All.' }
        & (Join-Path (Resolve-Path $OutputDirectory).Path 'trafficmind.exe') --console
        if ($LASTEXITCODE -ne 0) { throw "Application exited with $LASTEXITCODE." }
    }
} finally { Pop-Location }
