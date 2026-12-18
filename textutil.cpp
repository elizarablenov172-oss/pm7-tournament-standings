#include "textutil.h"

namespace {

constexpr std::size_t MAX_INT_DIGITS = 9;   // 9 цифр гарантированно помещаются в int

// Декодирование одного символа UTF-8, начиная с позиции pos; pos сдвигается на следующий символ.
char32_t decodeUtf8(const std::string& text, std::size_t& pos) {
    const unsigned char first = static_cast<unsigned char>(text[pos]);
    int extra = 0;
    char32_t code = first;
    if (first >= 0xF0) { extra = 3; code = first & 0x07; }
    else if (first >= 0xE0) { extra = 2; code = first & 0x0F; }
    else if (first >= 0xC0) { extra = 1; code = first & 0x1F; }
    ++pos;
    for (int i = 0; i < extra && pos < text.size(); ++i, ++pos) {
        code = (code << 6) | (static_cast<unsigned char>(text[pos]) & 0x3F);
    }
    return code;
}

void appendUtf8(std::string& out, char32_t code) {
    if (code < 0x80) {
        out += static_cast<char>(code);
    } else if (code < 0x800) {
        out += static_cast<char>(0xC0 | (code >> 6));
        out += static_cast<char>(0x80 | (code & 0x3F));
    } else if (code < 0x10000) {
        out += static_cast<char>(0xE0 | (code >> 12));
        out += static_cast<char>(0x80 | ((code >> 6) & 0x3F));
        out += static_cast<char>(0x80 | (code & 0x3F));
    } else {
        out += static_cast<char>(0xF0 | (code >> 18));
        out += static_cast<char>(0x80 | ((code >> 12) & 0x3F));
        out += static_cast<char>(0x80 | ((code >> 6) & 0x3F));
        out += static_cast<char>(0x80 | (code & 0x3F));
    }
}

// Строчная буква для латиницы, кириллицы и казахских букв Ә Ғ Қ Ң Ө Ұ Ү Һ І.
char32_t toLowerChar(char32_t code) {
    if (code >= U'A' && code <= U'Z') return code + 0x20;
    if (code >= 0x0410 && code <= 0x042F) return code + 0x20;   // А-Я
    if (code >= 0x0400 && code <= 0x040F) return code + 0x50;   // Ё, І и др.
    switch (code) {
        case 0x04D8: return 0x04D9;   // Ә
        case 0x0492: return 0x0493;   // Ғ
        case 0x049A: return 0x049B;   // Қ
        case 0x04A2: return 0x04A3;   // Ң
        case 0x04E8: return 0x04E9;   // Ө
        case 0x04B0: return 0x04B1;   // Ұ
        case 0x04AE: return 0x04AF;   // Ү
        case 0x04BA: return 0x04BB;   // Һ
        default: return code;
    }
}

}  // namespace

std::string trim(const std::string& text) {
    const char* spaces = " \t\r\n";
    const std::size_t begin = text.find_first_not_of(spaces);
    if (begin == std::string::npos) return "";
    const std::size_t end = text.find_last_not_of(spaces);
    return text.substr(begin, end - begin + 1);
}

std::string utf8ToLower(const std::string& text) {
    std::string result;
    std::size_t pos = 0;
    while (pos < text.size()) {
        appendUtf8(result, toLowerChar(decodeUtf8(text, pos)));
    }
    return result;
}

std::size_t utf8Length(const std::string& text) {
    std::size_t count = 0;
    for (unsigned char byte : text) {
        if ((byte & 0xC0) != 0x80) ++count;   // байты продолжения символа не считаем
    }
    return count;
}

std::string padRight(const std::string& text, std::size_t width) {
    const std::size_t length = utf8Length(text);
    if (length <= width) return text + std::string(width - length, ' ');
    // обрезаем по символам и ставим «.» в конце, чтобы столбцы таблицы не съезжали
    std::string result;
    std::size_t pos = 0;
    for (std::size_t i = 0; i + 1 < width; ++i) appendUtf8(result, decodeUtf8(text, pos));
    return result + ".";
}

std::string padLeft(const std::string& text, std::size_t width) {
    const std::size_t length = utf8Length(text);
    if (length >= width) return text;
    return std::string(width - length, ' ') + text;
}

bool parseInt(const std::string& text, int& value) {
    const std::string digits = trim(text);
    if (digits.empty() || digits.size() > MAX_INT_DIGITS) return false;
    int result = 0;
    for (char c : digits) {
        if (c < '0' || c > '9') return false;
        result = result * 10 + (c - '0');
    }
    value = result;
    return true;
}
