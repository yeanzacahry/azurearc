@echo off
setlocal
cd /d "%~dp0"
if not defined BLENDER_EXE set "BLENDER_EXE=blender.exe"
"%BLENDER_EXE%" -b "Art\Sora.blend" --python-exit-code 1 -P "Art\export.py"
exit /b %errorlevel%