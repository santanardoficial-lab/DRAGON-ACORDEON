@echo off
cd /d "%~dp0.."
where cmake >nul 2>&1 || (echo ERROR: falta CMake 4.2 o superior & pause & exit /b 1)
where git >nul 2>&1 || (echo ERROR: falta Git & pause & exit /b 1)
cmake -S . -B build -G "Visual Studio 18 2026" -A x64 || (echo ERROR al configurar: revisa VS 2026 con "Desarrollo para el escritorio con C++" & pause & exit /b 1)
cmake --build build --config Release || (echo ERROR de compilacion & pause & exit /b 1)
echo LISTO: %CD%\build\DragonAcordeon_artefacts\Release\VST3\Dragon Acordeon PRO.vst3
pause
