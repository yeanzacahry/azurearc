@echo off
setlocal
cd /d "%~dp0"
if not defined BLENDER_EXE set "BLENDER_EXE=blender.exe"
"%BLENDER_EXE%" -b --factory-startup "Art\Shino.blend" --python-exit-code 1 -P "Art\bake_shino.py"
exit /b %errorlevel%