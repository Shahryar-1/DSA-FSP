# VS Code build, run and debug

Open the inner DSA-FSP-main folder containing main.cpp.

## Build and console

- Ctrl+Shift+B runs TrafficMind: build, now delegating to scripts/Build.ps1.
- Ctrl+Alt+N uses the same script with -Run, builds the complete application and opens the console menu. Selecting a test source does not change the application build.
- TrafficMind: server builds and runs --server. All original console demonstrations remain available.
- All builds retain C++11, -Wall, -Wextra, -Wpedantic, -g and -O0. Application output is build/trafficmind.exe; tests are separate executables.

## Compiler selection

Full-suite and application tasks pass C_Cpp.default.compilerPath from settings.json to Build.ps1. IntelliSense references the same setting. The default is C:/msys64/ucrt64/bin/g++.exe. Independent class-test tasks also use this setting while keeping their minimal source lists.

Terminal builds accept -Compiler or TRAFFICMIND_CXX. If neither is supplied, the script tries the known UCRT64 location then g++ on PATH. Code Runner uses that same script selection. For a custom installation, set both the editor compiler setting and TRAFFICMIND_CXX consistently. The script prepends the selected compiler directory to PATH for compilation and -Run. Direct executable launches also need the corresponding runtime directory on PATH.

Use -OutputDirectory build/clean for a separate clean build without deleting existing output. -Target accepts App, Module1, Module2, Module3, All, and optional Stress. All covers the application and three suites; Stress is separate.

## Debugging

Only TrafficMind: debug (GDB) and TrafficMind: API server (GDB) remain. Both target the workspace build/trafficmind.exe, use the application preLaunchTask and enable debug symbols. The API profile adds --server.

On 2026-11-12, gdb.exe was absent from the configured C:/msys64/ucrt64/bin location and PATH. The profiles therefore require installation of a compatible GDB and adjustment of miDebuggerPath if necessary before F5 can work. No debugger was installed or security policy changed by this task. Interactive F5 was not verified; do not confuse successful compilation with working debugger installation.

## Verification

Existing Module 1/2 independent tasks remain, and full-suite tasks now call the shared script. Run ./tests/TestHttp.ps1 separately with port 8080 free. Optional browser tests use tests/BrowserSmokeServer.cjs and the two local test origins; Node is test infrastructure only.

Current results and environment limits are in [Audit_Fixes_2026-11-12.md](Audit_Fixes_2026-11-12.md). Older verification reports describe earlier runs. The latest C++ suites, real HTTP, browser fetch/CORS, stress regression and console demonstrations all passed. Sandbox-denied socket/script execution was verified through approved unsandboxed runs; no Windows security policy was bypassed.
