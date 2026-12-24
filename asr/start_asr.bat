@echo off
setlocal
cd /d "%~dp0"
if not exist ".venv\Scripts\pythonw.exe" (
    echo Run setup.bat first.
    exit /b 1
)
start "ObjectLabel ASR" /min ".venv\Scripts\pythonw.exe" asr_worker.py
echo faster-whisper worker starting on 127.0.0.1:17831
exit /b 0
