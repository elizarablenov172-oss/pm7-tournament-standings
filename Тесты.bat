@echo off
chcp 65001 >nul
cd /d "%~dp0"
if not exist tests.exe call "%~dp0Сборка.bat" nopause
tests.exe %*
echo.
echo Протокол сохранён в tests_result.txt (с ключом --kz - в tests_result_kz.txt)
pause
