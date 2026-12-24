@echo off
setlocal EnableExtensions
cd /d "%~dp0"

rem Source folder. Default is this project directory.
set "SOURCE_DIR=%~dp0"

rem Destination folder. Change this if the game is installed elsewhere.
set "DEST_DIR=C:\Users\nolsw\Downloads\Grand Theft Auto V"

rem Files to copy, separated by spaces. Add or remove names here.
set "FILES=ObjectLabel.models.txt ObjectLabel.items.txt"

if not exist "%DEST_DIR%\" (
    echo Destination folder not found:
    echo %DEST_DIR%
    exit /b 1
)

set "FAILED=0"
for %%F in (%FILES%) do (
    if not exist "%SOURCE_DIR%%%F" (
        echo Missing: %%F
        set "FAILED=1"
    ) else (
        copy /Y "%SOURCE_DIR%%%F" "%DEST_DIR%\%%F" >nul
        if errorlevel 1 (
            echo Copy failed: %%F
            set "FAILED=1"
        ) else (
            echo Copied: %%F
        )
    )
)

if "%FAILED%"=="1" exit /b 1
echo Done. Copied to %DEST_DIR%
exit /b 0
