#include "console_io.h"

#include <windows.h>

#include <iostream>

namespace {

constexpr DWORD READ_CHUNK = 256;   // сколько символов читать с клавиатуры за один вызов

std::wstring toWide(const std::string& text) {
    if (text.empty()) return L"";
    const int size = MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), nullptr, 0);
    std::wstring result(static_cast<std::size_t>(size), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), result.data(), size);
    return result;
}

std::string toUtf8(const std::wstring& text) {
    if (text.empty()) return "";
    const int size = WideCharToMultiByte(CP_UTF8, 0, text.data(), static_cast<int>(text.size()),
                                         nullptr, 0, nullptr, nullptr);
    std::string result(static_cast<std::size_t>(size), '\0');
    WideCharToMultiByte(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), result.data(), size,
                        nullptr, nullptr);
    return result;
}

bool isConsoleInput() {
    DWORD mode = 0;
    return GetConsoleMode(GetStdHandle(STD_INPUT_HANDLE), &mode) != 0;
}

}  // namespace

void setupConsole(const std::string& titleUtf8) {
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
    setConsoleTitleUtf8(titleUtf8);
}

void setConsoleTitleUtf8(const std::string& titleUtf8) {
    SetConsoleTitleW(toWide(titleUtf8).c_str());
}

bool readLine(std::string& line) {
    std::cout.flush();
    if (!isConsoleInput()) {
        if (!std::getline(std::cin, line)) return false;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        return true;
    }
    HANDLE input = GetStdHandle(STD_INPUT_HANDLE);
    std::wstring wide;
    wchar_t buffer[READ_CHUNK];
    while (true) {
        DWORD read = 0;
        if (!ReadConsoleW(input, buffer, READ_CHUNK, &read, nullptr) || read == 0) {
            if (wide.empty()) return false;
            break;
        }
        wide.append(buffer, read);
        if (wide.find(L'\n') != std::wstring::npos) break;
    }
    const std::size_t end = wide.find_first_of(L"\r\n");
    if (end != std::wstring::npos) wide.erase(end);
    line = toUtf8(wide);
    return true;
}
