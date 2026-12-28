@echo off
rem Builds robolang.exe and robolang_tests.exe. Qt and CMake are not needed.
setlocal
cd /d "%~dp0"
set CORE=src/core/Ast.cpp src/core/Compiler.cpp src/core/Diagnostics.cpp src/core/Lexer.cpp src/core/Parser.cpp src/core/SemanticAnalyzer.cpp src/core/Simulator.cpp src/core/SymbolTable.cpp src/core/Token.cpp
if not exist build_console mkdir build_console

where g++ >nul 2>nul
if not errorlevel 1 goto gcc
where cl >nul 2>nul
if not errorlevel 1 goto msvc
echo No C++ compiler was found in PATH.
echo Use the "Qt ... (MinGW)" command prompt, or the Visual Studio "Developer Command Prompt".
pause
exit /b 1

:gcc
g++ -std=c++17 -O2 -Wall -Wextra -static %CORE% src/cli/main.cpp -o build_console/robolang.exe || goto failed
g++ -std=c++17 -O2 -Wall -Wextra -static %CORE% tests/test_main.cpp -o build_console/robolang_tests.exe || goto failed
goto test

:msvc
cl /nologo /std:c++17 /EHsc /O2 /W4 /utf-8 %CORE% src\cli\main.cpp /Fo:build_console\ /Fe:build_console\robolang.exe || goto failed
cl /nologo /std:c++17 /EHsc /O2 /W4 /utf-8 %CORE% tests\test_main.cpp /Fo:build_console\ /Fe:build_console\robolang_tests.exe || goto failed

:test
build_console\robolang_tests.exe || goto failed
echo.
echo Build complete. Try:
echo   build_console\robolang.exe samples\01_valid_basic.robo --all
pause
exit /b 0

:failed
echo.
echo BUILD FAILED. Read the first error message above.
pause
exit /b 1
