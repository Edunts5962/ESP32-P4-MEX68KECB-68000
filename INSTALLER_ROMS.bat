@echo off
cd /d "%~dp0"
where py >nul 2>nul
if errorlevel 1 (
  python outils\installer_roms.py --gui
) else (
  py -3 outils\installer_roms.py --gui
)
if errorlevel 1 pause
