@echo off
setlocal
cd /d "%~dp0"
if not defined UE_ROOT set "UE_ROOT=%USERPROFILE%\Epic Games\UE_5.9"
if not exist "%UE_ROOT%\Engine\Build\BatchFiles\Build.bat" (
 echo Set UE_ROOT to the installed UE 5.9 directory.
 exit /b 1
)
call "%UE_ROOT%\Engine\Build\BatchFiles\Build.bat" AzureArcEditor Win64 Development -Project="%CD%\AzureArc.uproject" -WaitMutex -NoUBA -MaxParallelActions=4
exit /b %errorlevel%
