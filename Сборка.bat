@echo off
chcp 65001 >nul
cd /d "%~dp0"
rem Сборка программы и тестов компилятором g++ (MinGW-w64), стандарт C++17
where g++ >nul 2>nul || (echo Не найден компилятор g++. Установите MinGW-w64 и добавьте папку bin в PATH. & pause & exit /b 1)
g++ -std=c++17 -Wall -Wextra -O2 -static tournament.cpp textutil.cpp lang.cpp console_io.cpp main.cpp -o tournament.exe || (echo Ошибка сборки программы. & pause & exit /b 1)
g++ -std=c++17 -Wall -Wextra -O2 -static tournament.cpp textutil.cpp lang.cpp console_io.cpp tests.cpp -o tests.exe || (echo Ошибка сборки тестов. & pause & exit /b 1)
echo Сборка завершена: tournament.exe, tests.exe
if not "%~1"=="nopause" pause
