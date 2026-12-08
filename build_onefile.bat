@echo off
chcp 65001 > nul
echo ==================================================
echo   ToInet-CPP: Сборка One-File C++ релиза
echo ==================================================
cd /d "%~dp0"
powershell -NoProfile -ExecutionPolicy Bypass -File "build\build_cpp_release.ps1"
if %ERRORLEVEL% NEQ 0 (
    echo.
    echo [ОШИБКА] Сборка One-File завершилась с ошибкой!
    pause
    exit /b %ERRORLEVEL%
)
echo.
echo [ГОТОВО] Файл в папке build\releases\ToInet-CPP-one_file_amd64.exe
pause
