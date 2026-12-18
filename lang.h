// Язык интерфейса: русский (по умолчанию) или казахский. Каждая надпись хранится на двух языках.
#pragma once

enum class Lang { Ru, Kz };

struct Text {
    const char* ru;
    const char* kz;
};

void setLang(Lang lang);
Lang currentLang();
const char* tr(const Text& text);
