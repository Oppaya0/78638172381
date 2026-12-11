@echo off
cd /d "%~dp0"
python -c "import pystray, PIL" >nul 2>&1
if errorlevel 1 (
    python -m pip install --quiet --disable-pip-version-check pystray pillow >nul 2>&1
)
start "" pythonw "%~dp0scripts\watch_sync.py" --tray --interval 3600
