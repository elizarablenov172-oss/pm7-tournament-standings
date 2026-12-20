@echo off
chcp 65001 >nul
cd /d "%~dp0"
rem Сборка оконной версии (Qt 6, компилятор MinGW из комплекта Qt)
rem Папка Qt: переменная QTDIR, иначе ищется установка Qt 6 (MinGW) в C:\Qt и D:\Qt
if "%QTDIR%"=="" for /d %%d in (C:\Qt\6.* D:\Qt\6.*) do if exist "%%d\mingw_64\bin\Qt6Widgets.dll" set "QTDIR=%%d\mingw_64"
if "%QTMINGW%"=="" for /d %%d in (C:\Qt\Tools\mingw*_64 D:\Qt\Tools\mingw*_64) do if exist "%%d\bin\g++.exe" set "QTMINGW=%%d\bin"
if not exist "%QTDIR%\bin\Qt6Widgets.dll" (echo Не найден Qt 6 для MinGW. Установите его с https://www.qt.io/download-qt-installer или укажите папку в переменной QTDIR. & pause & exit /b 1)
set "PATH=%QTMINGW%;%QTDIR%\bin;%PATH%"
if not exist build mkdir build
if not exist bin mkdir bin
set "INC=-I"%QTDIR%\include" -I"%QTDIR%\include\QtCore" -I"%QTDIR%\include\QtGui" -I"%QTDIR%\include\QtWidgets""
set "OPT=-std=c++17 -O2 -Wall -Wextra -DQT_NO_DEBUG -DNOMINMAX -DUNICODE"
rem Обработка данных - те же файлы, что и в консольной версии
for %%f in (tournament textutil lang) do (
    g++ %OPT% -c ..\%%f.cpp -o build\%%f.o || goto fail
)
for %%f in (neon widgets participant_dialog mainwindow main_gui) do (
    g++ %OPT% %INC% -c %%f.cpp -o build\%%f.o || goto fail
)
g++ -mwindows build\tournament.o build\textutil.o build\lang.o build\neon.o build\widgets.o build\participant_dialog.o build\mainwindow.o build\main_gui.o -o bin\tournament_gui.exe -L"%QTDIR%\lib" -lQt6Widgets -lQt6Gui -lQt6Core -ldwmapi || goto fail
windeployqt --release --no-translations --no-opengl-sw --no-system-d3d-compiler --no-quick-import bin\tournament_gui.exe >nul || goto fail
echo Готово: gui\bin\tournament_gui.exe
if not "%~1"=="nopause" pause
exit /b 0
:fail
echo Ошибка сборки оконной версии.
if not "%~1"=="nopause" pause
exit /b 1
