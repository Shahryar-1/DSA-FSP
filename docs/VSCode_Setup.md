# VS Code build, run and debug (Windows PowerShell)

Open the entire Traffic-Mind folder in VS Code. The existing C/C++ and Code Runner extensions are used; there is no new build-system dependency.

## Build and run

1. Save all files (Ctrl+K, S).
2. Ctrl+Shift+B runs TrafficMind: build. It creates build/ if necessary and compiles all 14 application sources with UCRT64 g++, C++11, -g, -O0 and compiler warnings.
3. Terminal > Run Task > TrafficMind: build and run opens the interactive menu after a successful build. Enter choices in its terminal.
4. Options 1..6 preserve the Module 1 demonstrations. Option 7 runs the three Module 2 scenarios. Option 0 exits.
5. Terminal > Run Task > TrafficMind: build and run all demos runs the application with --all. For Module 2 alone, run ./build/trafficmind.exe --simulation after building.

The executable remains build/trafficmind.exe. Application sources are main.cpp, both demo implementation files, all five dsa implementation files, and the six engine implementation files. No tests are linked into the application. Task source paths were checked against the actual workspace.

The six Module 1 demonstration functions are declared in demo/Demonstrations.h and defined in demo/Demonstrations.cpp, with exactly matching signatures. main.cpp alone cannot link them; the build task supplies all implementations.

## Code Runner: Ctrl+Alt+N

C++ workspace settings now compile the complete application even if a DSA, engine or test source file is active. They ignore selected fragments, save edited files and run in the integrated terminal so cin works. This shortcut deliberately runs the application, not standalone tests.

Close old terminals and create a new terminal after changing settings. The default workspace profile is TrafficMind PowerShell. If settings have not refreshed, use Ctrl+Shift+P > Developer: Reload Window, then press Ctrl+Alt+N from a C++ tab. A custom keyboard binding can override Code Runner's shortcut; check Run Code (code-runner.run) in Keyboard Shortcuts if necessary.

## Debug: F5

GDB 17.2 was found at C:/msys64/ucrt64/bin/gdb.exe. The TrafficMind: debug (GDB) profile is first in launch.json; other user-created profiles are retained. It builds the complete application first and targets build/trafficmind.exe. IntelliSense uses the same UCRT64 compiler and C++11.

1. Set a breakpoint with F9, for example in TrafficEngine::stepSimulation or demonstrateTrafficSimulation.
2. Select TrafficMind: debug (GDB) in Run and Debug.
3. Press F5, then choose option 7 in the program terminal.
4. Use F10 to step over, F11 to step into, F5 to continue and Shift+F5 to stop.
5. To run the simulation scenarios directly under the debugger, change the profile's args from [] to ["--simulation"].

Use this named profile rather than an extension action that builds only the active file. GDB version availability was verified; F5 execution cannot be certified while the operating system blocks the application executable.

## Independent tests

Terminal > Run Task offers:

- TrafficMind: test vehicle
- TrafficMind: test lane
- TrafficMind: test signal
- TrafficMind: test emergency
- TrafficMind: test intersection
- TrafficMind: test engine
- TrafficMind: test integration
- TrafficMind: test Module 1
- TrafficMind: test Module 2

Each run task depends on its own separate build and does not run after a compilation failure. Tests do not contribute additional main functions to the application. Exact PowerShell compiler commands and the meanings of the suite macros are in Module2_TrafficEngine_Explanation.md. Existing Module 1 commands remain in README.md.

## Verification and operating-system restriction

The configured application build and all test builds succeeded without warnings or linker errors. The integration executable ran 18 checks successfully in this session. Other generated executables, including the application, were blocked by Windows Application Control with "An Application Control policy has blocked this file".

This is separate from compiler/linker configuration. No security policy was changed or bypassed. Actual application and F5 operation remain unverified until the applicable machine policy permits execution. See Module2_Verification.md for the full current build/runtime matrix and captured evidence.
