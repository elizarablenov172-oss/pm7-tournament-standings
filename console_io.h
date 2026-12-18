// Консоль Windows в кодировке UTF-8: вывод и ввод русских и казахских букв.
#pragma once

#include <string>

void setupConsole(const std::string& titleUtf8);
void setConsoleTitleUtf8(const std::string& titleUtf8);

// Читает строку. С клавиатуры - через ReadConsoleW (иначе казахские буквы теряются),
// из файла или канала (тесты, демонстрация) - обычным getline. false - ввод закончился.
bool readLine(std::string& line);
