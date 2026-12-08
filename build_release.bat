@echo off
chcp 65001 > nul
echo ==================================================
echo   ToInet-CPP: Сборка C++ релизов (Portable + One-File)
echo ==================================================
cd /d "%~dp0"
powershell -NoProfile -ExecutionPolicy Bypass -File "build\build_cpp_release.ps1"
if %ERRORLEVEL% NEQ 0 (
    echo.
    echo [ОШИБКА] Сборка завершилась с ошибкой!
    pause
    exit /b %ERRORLEVEL%
)
echo.
echo [ГОТОВО] Файлы в папке build\releases\
pause
