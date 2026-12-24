@echo off
setlocal
cd /d "%~dp0"
where cmake >nul 2>nul
if errorlevel 1 (
    echo Install CMake 4.2 or newer. Visual Studio 2026 needs that CMake.
    echo Also install the Desktop development with C++ workload.
    exit /b 1
)

rem Visual Studio 18 2026 is a CMake 4.2 generator. Fall back to Visual Studio 2022.
cmake -S . -B build -G "Visual Studio 18 2026" -A x64
if not errorlevel 1 goto compile
if exist build rmdir /s /q build
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
if errorlevel 1 (
    echo.
    echo Could not configure the project.
    echo For Visual Studio 2026, install CMake 4.2 or newer from https://cmake.org/download/
    echo Install the Desktop development with C++ workload.
    exit /b 1
)

:compile
cmake --build build --config Release
if errorlevel 1 exit /b 1
ctest --test-dir build -C Release --output-on-failure
if errorlevel 1 exit /b 1
echo.
echo Built: %~dp0build\Release\ObjectLabel.asi
echo Tests: %~dp0build\Release\objectlabel_tests.exe
echo Copy ObjectLabel.asi, ObjectLabel.ini, ObjectLabel.models.txt, ObjectLabel.dict.txt, ObjectLabel.levels.txt, ObjectLabel.hash.txt, ObjectLabel.places.txt, and ObjectLabel.asr.txt into the GTA V folder.
