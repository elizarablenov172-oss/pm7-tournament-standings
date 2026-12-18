// Надписи оконной версии на двух языках (русский и казахский).
// Тексты ошибок совпадают с консольной версией (main.cpp).
#pragma once

#include <QString>

#include "../lang.h"
#include "../tournament.h"

inline QString T(const Text& text) {
    return QString::fromUtf8(tr(text));
}

namespace gt {

inline const Text APP_TITLE{"Турнирная таблица", "Турнирлік кесте"};
inline const Text TITLE{"ТУРНИРНАЯ ТАБЛИЦА", "ТУРНИРЛІК КЕСТЕ"};
inline const Text SUBTITLE{"ЧЕМПИОНАТ ПО СПОРТИВНОМУ ПРОГРАММИРОВАНИЮ // OSKEMEN HUB",
                           "СПОРТТЫҚ БАҒДАРЛАМАЛАУ ЧЕМПИОНАТЫ // OSKEMEN HUB"};
inline const Text STATUS{"ТУР %1 МИН · ЗАДАЧ %2", "ТУР %1 МИН · ЕСЕП %2"};
inline const Text ADD{"+ УЧАСТНИК", "+ ҚАТЫСУШЫ"};
inline const Text OPEN{"Открыть", "Ашу"};
inline const Text SAVE_BTN{"Сохранить", "Сақтау"};
inline const Text OPEN_TIP{"Открыть файл данных (Ctrl+O)", "Деректер файлын ашу (Ctrl+O)"};
inline const Text SAVE_TIP{"Сохранить (Ctrl+S)", "Сақтау (Ctrl+S)"};
inline const Text HELP_TIP{"Как пользоваться программой (F1)", "Бағдарламаны қалай қолдану керек (F1)"};
inline const Text HELP_TITLE{"Как пользоваться программой", "Бағдарламаны қалай қолдану керек"};
inline const Text HELP_TEXT{
    "<b>Табло</b> - итоговая таблица тура. Место считается по числу решённых задач, при равенстве - по меньшему штрафу.<br>"
    "<b>Штраф</b> = минута решения каждой решённой задачи + 20 минут за каждую неверную попытку по ней.<br><br>"
    "<b>Как читать ячейки задач A-E:</b><br>"
    "15 - задача решена на 15-й минуте с первой попытки;<br>"
    "35 <sup>+1</sup> - решена на 35-й минуте, до этого была 1 неверная попытка (+20 мин штрафа);<br>"
    "×2 - не решена, 2 неверные попытки (в штраф не входят);<br>"
    "· - участник задачу не отправлял.<br>"
    "Наведите мышь на ячейку - появится расшифровка словами.<br><br>"
    "<b>+ Участник</b> - добавить запись; двойной щелчок по строке или «Изменить» - исправить; «Удалить» - убрать.<br><br>"
    "<b>Клавиши:</b> Ctrl+N - новый участник, Ctrl+F - поиск, Delete - удалить, Ctrl+S - сохранить, "
    "Ctrl+O - открыть, Ctrl+L - язык, F1 - эта справка.",
    "<b>Табло</b> - турдың қорытынды кестесі. Орын шешілген есептер санымен, тең болса - аз айыппұлмен анықталады.<br>"
    "<b>Айыппұл</b> = әр шешілген есептің шешім минуты + сол есеп бойынша әр қате әрекетке 20 минут.<br><br>"
    "<b>A-E есеп ұяшықтарын қалай оқу керек:</b><br>"
    "15 - есеп 15-минутта бірінші әрекеттен шешілді;<br>"
    "35 <sup>+1</sup> - 35-минутта шешілді, оған дейін 1 қате әрекет болды (+20 мин айыппұл);<br>"
    "×2 - шешілмеді, 2 қате әрекет (айыппұлға кірмейді);<br>"
    "· - қатысушы есепті жібермеген.<br>"
    "Тінтуірді ұяшыққа апарсаңыз, түсіндірмесі сөзбен шығады.<br><br>"
    "<b>+ Қатысушы</b> - жазба қосу; жолды екі рет басу немесе «Өзгерту» - түзету; «Жою» - алып тастау.<br><br>"
    "<b>Пернелер:</b> Ctrl+N - жаңа қатысушы, Ctrl+F - іздеу, Delete - жою, Ctrl+S - сақтау, "
    "Ctrl+O - ашу, Ctrl+L - тіл, F1 - осы анықтама."};
inline const Text OK{"Понятно", "Түсінікті"};

inline const Text HINT_BOARD{"<b>Табло.</b> Место - по числу решённых задач, при равенстве - по меньшему штрафу; "
                             "одинаковый результат - одинаковое место. Наведите мышь на ячейку задачи - появится расшифровка.",
                             "<b>Табло.</b> Орын - шешілген есептер саны бойынша, тең болса - аз айыппұл бойынша; "
                             "нәтиже бірдей болса - орын да бірдей. Тінтуірді есеп ұяшығына апарсаңыз, түсіндірмесі шығады."};
inline const Text HINT_PEOPLE{"<b>Участники.</b> Список по регистрационным номерам. Введите номер и нажмите «Найти»; "
                              "«Изменить» и «Удалить» работают с выбранной строкой.",
                              "<b>Қатысушылар.</b> Тіркеу нөмірлері бойынша тізім. Нөмірді енгізіп, «Табу» басыңыз; "
                              "«Өзгерту» мен «Жою» таңдалған жолмен жұмыс істейді."};
inline const Text HINT_TASKS{"<b>Задачи.</b> Сколько участников решили каждую задачу и кто решил первым. "
                             "Справа - сколько участников решили не меньше выбранного числа задач.",
                             "<b>Есептер.</b> Әр есепті неше қатысушы шешті және кім бірінші шешті. "
                             "Оң жақта - таңдалған саннан кем емес есеп шешкен қатысушылар саны."};
inline const Text LEGEND{"ЯЧЕЙКИ:", "ҰЯШЫҚТАР:"};
inline const Text LEG_SOLVED{"решена на 15-й мин", "15-минутта шешілді"};
inline const Text LEG_PLUS{"решена со 2-й попытки, +20 мин", "2-әрекеттен шешілді, +20 мин"};
inline const Text LEG_NO{"не решена, 2 неверные попытки", "шешілмеді, 2 қате әрекет"};
inline const Text LEG_NONE{"не отправлял", "жібермеген"};

inline const Text TIP_OK{"Задача %1: решена на %2-й минуте с первой попытки.\nШтраф по задаче: %2 мин.",
                         "%1 есебі: %2-минутта бірінші әрекеттен шешілді.\nЕсеп бойынша айыппұл: %2 мин."};
inline const Text TIP_PLUS{"Задача %1: решена на %2-й минуте, неверных попыток до этого: %3.\n"
                           "Штраф по задаче: %2 + 20×%3 = %4 мин.",
                           "%1 есебі: %2-минутта шешілді, оған дейінгі қате әрекеттер: %3.\n"
                           "Есеп бойынша айыппұл: %2 + 20×%3 = %4 мин."};
inline const Text TIP_NO{"Задача %1: не решена, неверных попыток: %2.\nВ штраф не входит - задача не решена.",
                         "%1 есебі: шешілмеді, қате әрекеттер: %2.\nАйыппұлға кірмейді - есеп шешілмеген."};
inline const Text TIP_NONE{"Задача %1: участник решений не отправлял.", "%1 есебі: қатысушы шешім жібермеген."};
inline const Text TIP_PLACE{"Место %1", "%1-орын"};
inline const Text TIP_SOLVED{"Решено задач: %1 из %2", "Шешілген есептер: %2 ішінен %1"};
inline const Text TIP_PENALTY{"Штраф: %1", "Айыппұл: %1"};

inline const Text TAB_BOARD{"ТАБЛО", "ТАБЛО"};
inline const Text TAB_PEOPLE{"УЧАСТНИКИ", "ҚАТЫСУШЫЛАР"};
inline const Text TAB_TASKS{"ЗАДАЧИ", "ЕСЕПТЕР"};
inline const Text SEARCH{"поиск по фамилии", "тегі бойынша іздеу"};
inline const Text FILTER{"ФИЛЬТР", "СҮЗГІ"};
inline const Text ALL{"Все", "Барлығы"};
inline const Text FOUND{"найдено: %1", "табылды: %1"};
inline const Text NOTHING_FOUND{"Совпадений нет.", "Сәйкестік жоқ."};

inline const Text H_PLACE{"#", "#"};
inline const Text H_PARTICIPANT{"УЧАСТНИК", "ҚАТЫСУШЫ"};
inline const Text H_SOLVED{"РЕШЕНО", "ШЕШІЛДІ"};
inline const Text H_PENALTY{"ШТРАФ, МИН", "АЙЫППҰЛ, МИН"};
inline const Text H_ID{"№", "№"};
inline const Text H_SURNAME{"ФАМИЛИЯ", "ТЕГІ"};
inline const Text H_NAME{"ИМЯ", "АТЫ"};
inline const Text H_INSTITUTION{"УЧЕБНОЕ ЗАВЕДЕНИЕ", "ОҚУ ОРНЫ"};
inline const Text NOT_SET{"не указано", "көрсетілмеген"};

inline const Text ID_PLACEHOLDER{"напр. 1004", "мыс. 1004"};
inline const Text FIND{"НАЙТИ", "ТАБУ"};
inline const Text EDIT{"ИЗМЕНИТЬ", "ӨЗГЕРТУ"};
inline const Text REMOVE{"УДАЛИТЬ", "ЖОЮ"};
inline const Text NOT_FOUND{"Участник с таким номером не найден.", "Мұндай нөмірлі қатысушы табылмады."};

inline const Text CARD_WINNER{"ПОБЕДИТЕЛЬ ТУРА // ID %1", "ТУР ЖЕҢІМПАЗЫ // ID %1"};
inline const Text CARD_PLACE{"МЕСТО %1 // ID %2", "%1-ОРЫН // ID %2"};
inline const Text CARD_SOLVED{"РЕШЕНО", "ШЕШІЛДІ"};
inline const Text CARD_PENALTY{"ШТРАФ, МИН", "АЙЫППҰЛ, МИН"};
inline const Text CARD_EMPTY{"СПИСОК ПУСТ", "ТІЗІМ БОС"};
inline const Text CARD_EMPTY_HINT{"Добавьте участника или откройте файл.", "Қатысушы қосыңыз немесе файлды ашыңыз."};

inline const Text BARS{"РЕШАЕМОСТЬ ЗАДАЧ", "ЕСЕПТЕРДІҢ ШЕШІЛУІ"};
inline const Text JOURNAL{"ИТОГИ ТУРА", "ТУР ҚОРЫТЫНДЫСЫ"};
inline const Text J_LOADED{"Загружено участников: %1", "Жүктелген қатысушылар: %1"};
inline const Text J_MISSING{"Файл не найден, список пуст", "Файл табылмады, тізім бос"};
inline const Text J_BAD{"Пропущены строки файла с ошибками: %1", "Файлдың қатесі бар жолдары өткізілді: %1"};
inline const Text J_SHARED{"%1 место делят: %2", "%1-орынды бөліседі: %2"};
inline const Text J_NOBODY{"Никто не решил задачу: %1", "Ешкім шешпеген есеп: %1"};
inline const Text J_FIRST{"Первым решил: %3 (задача %1, %2-я мин)", "Бірінші шешкен: %3 (%1 есебі, %2-минут)"};
inline const Text J_TRIES{"Больше всех ошибок: %1 (задача %2, %3 раза)", "Ең көп қате: %1 (%2 есебі, %3 рет)"};
inline const Text J_NO_INST{"%1: не указано учебное заведение", "%1: оқу орны көрсетілмеген"};
inline const Text J_DIRTY{"Изменения не сохранены - нажмите «Сохранить»", "Өзгерістер сақталмаған - «Сақтау» басыңыз"};
inline const Text AND{" и ", " және "};

inline const Text TASK_SOLVED_BY{"решили %1 из %2 (%3%)", "шешкендер: %1 / %2 (%3%)"};
inline const Text TASK_FIRST{"первое решение: %1-я мин · %2", "алғашқы шешім: %1-минут · %2"};
inline const Text TASK_NOBODY{"никто не решил", "ешкім шешпеген"};
inline const Text COUNT_TITLE{"СКОЛЬКО УЧАСТНИКОВ РЕШИЛИ НЕ МЕНЬШЕ", "НЕШЕ ҚАТЫСУШЫ КЕМІНДЕ"};
inline const Text COUNT_UNIT{"задач", "есеп шешті"};
inline const Text COUNT_OF{"из %1 участников (%2%)", "%1 қатысушыдан (%2%)"};

inline const Text F_RECORDS{"записей: %1 · ошибок в файле: %2", "жазба: %1 · файлдағы қате: %2"};
inline const Text F_FORMULA{"ШТРАФ = МИНУТА + 20 × НЕВЕРНЫЕ · F1 - СПРАВКА", "АЙЫППҰЛ = МИНУТ + 20 × ҚАТЕ · F1 - АНЫҚТАМА"};
inline const Text NO_FILE{"(файл не выбран)", "(файл таңдалмаған)"};

inline const Text D_CAPTION{"// ЗАПИСЬ", "// ЖАЗБА"};
inline const Text D_NEW{"НОВЫЙ УЧАСТНИК", "ЖАҢА ҚАТЫСУШЫ"};
inline const Text D_EDIT{"ИЗМЕНЕНИЕ ДАННЫХ", "ДЕРЕКТЕРДІ ӨЗГЕРТУ"};
inline const Text D_ID{"РЕГИСТРАЦИОННЫЙ НОМЕР", "ТІРКЕУ НӨМІРІ"};
inline const Text D_FREE{"свободный номер: %1", "бос нөмір: %1"};
inline const Text D_SURNAME{"ФАМИЛИЯ *", "ТЕГІ *"};
inline const Text D_NAME{"ИМЯ *", "АТЫ *"};
inline const Text D_INSTITUTION{"УЧЕБНОЕ ЗАВЕДЕНИЕ (МОЖНО НЕ ЗАПОЛНЯТЬ)", "ОҚУ ОРНЫ (ТОЛТЫРМАУҒА БОЛАДЫ)"};
inline const Text D_TASK{"ЗАДАЧА", "ЕСЕП"};
inline const Text D_MINUTE{"МИНУТА (0 - НЕ РЕШЕНА)", "МИНУТ (0 - ШЕШІЛМЕДІ)"};
inline const Text D_WRONG{"НЕВЕРНЫЕ ПОПЫТКИ", "ҚАТЕ ӘРЕКЕТТЕР"};
inline const Text D_RESULT{"РЕЗУЛЬТАТ", "НӘТИЖЕ"};
inline const Text D_SOLVED{"решена на %1-й мин", "%1-минутта шешілді"};
inline const Text D_UNSOLVED{"не решена, штраф 0", "шешілмеді, айыппұл 0"};
inline const Text D_NO_TRIES{"попыток не было", "әрекет болмады"};
inline const Text D_ERRORS{"ЗАПИСЬ НЕ ПРИНЯТА, ОШИБКИ: %1", "ЖАЗБА ҚАБЫЛДАНБАДЫ, ҚАТЕЛЕР: %1"};
inline const Text D_READY{"ЗАПИСЬ ГОТОВА К СОХРАНЕНИЮ", "ЖАЗБА САҚТАУҒА ДАЙЫН"};
inline const Text D_PENALTY{"ШТРАФ", "АЙЫППҰЛ"};
inline const Text D_MIN{"мин", "мин"};
inline const Text CANCEL{"ОТМЕНА", "БАС ТАРТУ"};
inline const Text SAVE{"СОХРАНИТЬ", "САҚТАУ"};

inline const Text YES{"Да", "Иә"};
inline const Text NO{"Нет", "Жоқ"};
inline const Text CANCEL_SMALL{"Отмена", "Бас тарту"};
inline const Text ASK_DELETE{"Удалить участника %1?", "%1 қатысушысын жою керек пе?"};
inline const Text ASK_SAVE{"Сохранить изменения перед выходом?", "Шықпас бұрын өзгерістерді сақтау керек пе?"};
inline const Text ASK_SAVE_OPEN{"Сохранить изменения перед открытием другого файла?",
                                "Басқа файлды ашпас бұрын өзгерістерді сақтау керек пе?"};
inline const Text OPEN_TITLE{"Открыть файл данных", "Деректер файлын ашу"};
inline const Text SAVE_TITLE{"Сохранить файл данных", "Деректер файлын сақтау"};
inline const Text FILE_FILTER{"Текстовые файлы (*.txt);;Все файлы (*)", "Мәтіндік файлдар (*.txt);;Барлық файлдар (*)"};
inline const Text ADDED{"Участник добавлен.", "Қатысушы қосылды."};
inline const Text CHANGED{"Данные участника изменены.", "Қатысушы деректері өзгертілді."};
inline const Text DELETED{"Участник удалён.", "Қатысушы жойылды."};
inline const Text SAVED{"Сохранено в файл: %1", "Файлға сақталды: %1"};
inline const Text SAVE_ERROR{"Не удалось сохранить файл: %1", "Файлды сақтау мүмкін болмады: %1"};

// Ошибки проверки записи - те же, что в консольной версии.
inline const Text E_ID_RANGE{"регистрационный номер должен быть от 1000 до 9999",
                             "тіркеу нөмірі 1000-нан 9999-ға дейін болуы керек"};
inline const Text E_ID_DUPLICATE{"участник с таким номером уже есть", "мұндай нөмірлі қатысушы бар"};
inline const Text E_SURNAME{"фамилия не заполнена", "тегі толтырылмаған"};
inline const Text E_NAME{"имя не заполнено", "аты толтырылмаған"};
inline const Text E_MINUTE{"минута должна быть от 0 до 300", "минут 0-ден 300-ге дейін болуы керек"};
inline const Text E_WRONG{"неверных попыток должно быть от 0 до 99", "қате әрекеттер 0-ден 99-ға дейін болуы керек"};
inline const Text E_SEPARATOR{"в тексте не должно быть символа «;»", "мәтінде «;» таңбасы болмауы керек"};
inline const Text E_TASK{"Задача %1: %2", "%1 есебі: %2"};

inline QString errorText(const ValidationError& error) {
    const Text* text = &E_ID_RANGE;
    switch (error.code) {
    case ErrorCode::IdOutOfRange: text = &E_ID_RANGE; break;
    case ErrorCode::IdDuplicate: text = &E_ID_DUPLICATE; break;
    case ErrorCode::SurnameEmpty: text = &E_SURNAME; break;
    case ErrorCode::NameEmpty: text = &E_NAME; break;
    case ErrorCode::MinuteOutOfRange: text = &E_MINUTE; break;
    case ErrorCode::WrongOutOfRange: text = &E_WRONG; break;
    case ErrorCode::SeparatorInText: text = &E_SEPARATOR; break;
    }
    if (error.task < 0) return T(*text);
    return T(E_TASK).arg(QChar(taskLetter(error.task))).arg(T(*text));
}

}  // namespace gt
