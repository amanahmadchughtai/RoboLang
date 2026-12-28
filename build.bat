@echo off
rem Builds every RoboLang program. VS Code runs this file (Ctrl+Shift+B).
setlocal
cd /d "%~dp0"
if not defined QT_FOLDER set "QT_FOLDER=C:\Qt\6.12.1\msvc2022_64"

set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" goto nocompiler
set "VSPATH="
for /f "usebackq delims=" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSPATH=%%i"
if not defined VSPATH goto nocompiler
set "CMAKE=%VSPATH%\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
if not exist "%CMAKE%" set "CMAKE=cmake"
if not exist "%QT_FOLDER%\bin\windeployqt.exe" (
    echo Qt was not found in %QT_FOLDER%.
    echo Install the MSVC 2022 64-bit part of Qt, or set QT_FOLDER to its folder.
    exit /b 1
)

"%CMAKE%" -S . -B build_vscode -A x64 "-DCMAKE_PREFIX_PATH=%QT_FOLDER:\=/%" || exit /b 1
"%CMAKE%" --build build_vscode --config Release -- /m /nologo /v:m || exit /b 1
echo.
echo Build complete: build_vscode\Release\robolang_gui.exe
exit /b 0

:nocompiler
echo The Microsoft C++ compiler was not found.
echo Install "Build Tools for Visual Studio 2022" with "Desktop development with C++".
exit /b 1
