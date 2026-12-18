@echo off
chcp 65001 >nul
cd /d "%~dp0"
if not exist tournament.exe call "%~dp0Сборка.bat" nopause
rem Демонстрация: каждый запуск начинается с исходного учебного набора, чтобы цифры совпадали с отчётом
copy /y "data\participants.txt" "data\demo.txt" >nul
tournament.exe data\demo.txt %*
