@echo off
set "SRC=%~dp0..\build\DragonAcordeon_artefacts\Release\VST3\Dragon Acordeon PRO.vst3"
set "DST=%CommonProgramFiles%\VST3\Dragon Acordeon PRO.vst3"
if not exist "%SRC%\Contents\x86_64-win\*.vst3" (echo ERROR: primero compila con build.bat & pause & exit /b 1)
xcopy "%SRC%" "%DST%" /E /I /Y || (echo ERROR: ejecuta como administrador & pause & exit /b 1)
echo Instalado en %DST%
pause
