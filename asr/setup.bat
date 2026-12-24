@echo off
setlocal EnableExtensions
cd /d "%~dp0"

echo ObjectLabel ASR setup
echo Parakeet TDT 0.6B v2 int8, SenseVoiceSmall int8, fallback faster-whisper small.en
echo.

set "PY="
py -3.14 -c "import sys" >nul 2>nul && set "PY=py -3.14"
if not defined PY py -3.13 -c "import sys" >nul 2>nul && set "PY=py -3.13"
if not defined PY py -3.12 -c "import sys" >nul 2>nul && set "PY=py -3.12"
if not defined PY (
    echo Need Python 3.12, 3.13, or 3.14.
    echo Python 3.15 cannot install onnxruntime, which faster-whisper needs.
    echo Install with: winget install Python.Python.3.14
    exit /b 1
)

echo Using %PY%
%PY% -m venv .venv
if errorlevel 1 exit /b 1

set "VENV_PY=%~dp0.venv\Scripts\python.exe"
"%VENV_PY%" -m pip install --upgrade pip
if errorlevel 1 goto mirror
"%VENV_PY%" -m pip install torch --index-url https://download.pytorch.org/whl/cpu
if errorlevel 1 goto mirror
"%VENV_PY%" -m pip install -r requirements.txt
if errorlevel 1 goto mirror
goto download

:mirror
echo PyPI failed, retrying with Tsinghua mirror...
"%VENV_PY%" -m pip install --upgrade pip -i https://pypi.tuna.tsinghua.edu.cn/simple
if errorlevel 1 exit /b 1
"%VENV_PY%" -m pip install torch --index-url https://download.pytorch.org/whl/cpu
if errorlevel 1 exit /b 1
"%VENV_PY%" -m pip install -r requirements.txt -i https://pypi.tuna.tsinghua.edu.cn/simple
if errorlevel 1 exit /b 1

:download
echo Downloading Parakeet, SenseVoiceSmall, Qwen3-ASR and small.en ...
"%VENV_PY%" asr_worker.py --download
if errorlevel 1 (
    echo Hugging Face failed, retrying with hf-mirror.com ...
    set "HF_ENDPOINT=https://hf-mirror.com"
    "%VENV_PY%" asr_worker.py --download
    if errorlevel 1 exit /b 1
)

> "%~dp0..\ObjectLabel.asr.txt" echo %~dp0
echo.
echo Ready. Worker folder:
echo   %~dp0
echo Path written to ObjectLabel.asr.txt
echo Start the worker with start_asr.bat, or let the game start it.
exit /b 0
