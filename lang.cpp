#include "lang.h"

namespace {
Lang g_lang = Lang::Ru;
}

void setLang(Lang lang) {
    g_lang = lang;
}

Lang currentLang() {
    return g_lang;
}

const char* tr(const Text& text) {
    return g_lang == Lang::Kz ? text.kz : text.ru;
}
