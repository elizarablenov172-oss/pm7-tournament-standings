// Работа с текстом в кодировке UTF-8: русские и казахские буквы занимают по 2 байта,
// поэтому длину строки и регистр букв считаем по символам, а не по байтам.
#pragma once

#include <cstddef>
#include <string>

std::string trim(const std::string& text);
std::string utf8ToLower(const std::string& text);
std::size_t utf8Length(const std::string& text);
std::string padRight(const std::string& text, std::size_t width);   // дополнить пробелами справа (или обрезать)
std::string padLeft(const std::string& text, std::size_t width);    // дополнить пробелами слева
bool parseInt(const std::string& text, int& value);                 // только цифры, без знака
