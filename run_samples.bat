@echo off
rem Runs every sample program. Run build_console.bat first.
cd /d "%~dp0"
if not exist build_console\robolang.exe (
    echo Run build_console.bat first.
    pause
    exit /b 1
)
for %%f in (samples\*.robo) do (
    echo.
    echo ================ %%f ================
    build_console\robolang.exe "%%f" --run
)
pause
