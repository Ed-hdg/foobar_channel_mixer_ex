@echo off
setlocal
powershell.exe -NoProfile -ExecutionPolicy RemoteSigned -File "%~dp0setup_neural.ps1" -Manage
set "CMX_RESULT=%ERRORLEVEL%"
if not "%CMX_RESULT%"=="0" echo Management failed. See the messages above.
pause
exit /b %CMX_RESULT%
