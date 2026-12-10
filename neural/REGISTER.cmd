@echo off
setlocal
cd /d "%~dp0"
if not exist ".venv\Scripts\python.exe" goto fail
".venv\Scripts\python.exe" register_neural_worker.py "%CD%"
if errorlevel 1 goto fail
echo Registered. Restart foobar2000 if open.
pause
exit /b 0
:fail
echo Registration failed. Run INSTALL.cmd first.
pause
exit /b 1
