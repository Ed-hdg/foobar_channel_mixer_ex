@echo off
setlocal
powershell.exe -NoProfile -File "%~dp0package_x86.ps1"
if errorlevel 1 exit /b 1
exit /b 0
