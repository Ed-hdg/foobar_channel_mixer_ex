@echo off
setlocal
powershell.exe -NoProfile -ExecutionPolicy RemoteSigned -File "%~dp0setup_neural.ps1"
set "CMX_RESULT=%ERRORLEVEL%"
if not "%CMX_RESULT%"=="0" echo Setup failed. See the messages above.
pause
exit /b %CMX_RESULT%
