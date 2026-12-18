@echo off
chcp 65001 >nul
cd /d "%~dp0"
if not exist tournament.exe call "%~dp0Сборка.bat" nopause
copy /y "data\participants.txt" "data\demo.txt" >nul
tournament.exe data\demo.txt --kz
