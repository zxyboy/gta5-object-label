@echo off
setlocal
cd /d "%~dp0"
where cmake >nul 2>nul
if errorlevel 1 (
    echo Install CMake and Visual Studio 2022, including the Desktop development with C++ workload.
    exit /b 1
)
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
if errorlevel 1 exit /b 1
cmake --build build --config Release
if errorlevel 1 exit /b 1
ctest --test-dir build -C Release --output-on-failure
if errorlevel 1 exit /b 1
echo.
echo Built: %~dp0build\Release\ObjectLabel.asi
echo Tests: %~dp0build\Release\objectlabel_tests.exe
echo Copy ObjectLabel.asi, ObjectLabel.ini, and ObjectLabel.models.txt into the GTA V folder.
