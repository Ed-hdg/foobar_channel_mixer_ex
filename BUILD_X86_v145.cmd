@echo off
setlocal
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" goto fail
for /f "usebackq delims=" %%I in (`"%VSWHERE%" -latest -products * -requires Microsoft.Component.MSBuild -find MSBuild\**\Bin\MSBuild.exe`) do set "MSBUILD=%%I"
if not defined MSBUILD goto fail
"%MSBUILD%" "%~dp0SDK\foobar2000\foo_channel_mixer_ex\foo_channel_mixer_ex.sln" /m /p:Configuration=Release /p:Platform=x86 /p:PlatformToolset=v145 /fl /flp:"logfile=%~dp0build.log;verbosity=normal"
if errorlevel 1 goto fail
if not exist "%~dp0SDK\foobar2000\foo_channel_mixer_ex\Release\foo_channel_mixer_ex.dll" goto fail
echo Build successful.
explorer "%~dp0SDK\foobar2000\foo_channel_mixer_ex\Release"
pause
exit /b 0
:fail
echo Build failed. Check Visual Studio C++ workload, ATL, Windows SDK and build.log.
pause
exit /b 1
