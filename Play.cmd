@echo off
setlocal
cd /d "%~dp0"
if not defined UE_ROOT set "UE_ROOT=%USERPROFILE%\Epic Games\UE_5.9"
if not exist "Binaries\Win64\UnrealEditor-AzureArc.dll" (
 call Build.cmd
 if errorlevel 1 exit /b 1
)
"%UE_ROOT%\Engine\Binaries\Win64\UnrealEditor.exe" "%CD%\AzureArc.uproject" -game -NoSplash -NoLiveCoding -NoP4 -d3d11 -windowed -ResX=1440 -ResY=810
