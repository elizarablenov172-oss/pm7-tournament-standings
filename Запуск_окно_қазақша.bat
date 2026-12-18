@echo off
chcp 65001 >nul
cd /d "%~dp0"
rem Запуск: оконная версия на казахском. Работа идёт с копией набора data\demo_gui.txt, исходный файл не меняется.
if not exist gui\bin\tournament_gui.exe (echo Сначала соберите окно: gui\Сборка_окно.bat & pause & exit /b 1)
copy /y data\participants.txt data\demo_gui.txt >nul
start "" gui\bin\tournament_gui.exe data\demo_gui.txt --kz
