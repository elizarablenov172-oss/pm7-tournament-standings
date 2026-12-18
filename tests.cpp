// Тесты функций обработки (tournament.cpp, textutil.cpp): обычные, пустые, граничные и ошибочные данные.
// Запуск: tests.exe [--kz]. Протокол - в консоль и в файл tests_result.txt (tests_result_kz.txt).
// Код возврата - число непройденных тестов.
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "console_io.h"
#include "lang.h"
#include "textutil.h"
#include "tournament.h"

namespace {

const std::string MAIN_SET = "data/participants.txt";
const std::string EMPTY_SET = "data/set_empty.txt";
const std::string BAD_SET = "data/set_bad.txt";
const std::string MISSING_SET = "data/no_such_file.txt";
const std::string TEMP_FILE = "tests_tmp.txt";
const std::string CYRILLIC_FILE = "тест_қатысушылар.txt";

const Text G_NORMAL{"обычные", "қалыпты"};
const Text G_EMPTY{"пустые", "бос"};
const Text G_BOUNDARY{"граничные", "шекаралық"};
const Text G_ERROR{"ошибочные", "қате"};
const Text T_PASS{"пройден", "өтті"};
const Text T_FAIL{"НЕ ПРОЙДЕН", "ӨТПЕДІ"};
const Text T_HEADER{"№ | Группа | Проверка | Ожидается | Получено | Итог", "№ | Топ | Тексеру | Күтілетін | Нақты | Нәтиже"};
const Text T_TOTAL{"Итого тестов: ", "Барлық тест: "};
const Text T_PASSED{", пройдено: ", ", өтті: "};
const Text T_FAILED{", не пройдено: ", ", өтпеді: "};
const Text T_TITLE{"Тесты: турнирная таблица", "Тесттер: турнирлік кесте"};
const Text W_NOT_FOUND{"не найден", "табылмады"};

struct Row {
    std::string group, what, expected, actual;
    bool ok;
};

std::vector<Row> g_rows;

void check(const Text& group, const Text& what, const std::string& expected, const std::string& actual) {
    g_rows.push_back({tr(group), tr(what), expected, actual, expected == actual});
}

std::string num(long long value) {
    return std::to_string(value);
}

std::string joinInts(const std::vector<int>& values) {
    std::string text;
    for (std::size_t i = 0; i < values.size(); ++i) text += (i ? "," : "") + std::to_string(values[i]);
    return text;
}

std::string ids(const std::vector<Participant>& list, const std::vector<int>& indices) {
    std::vector<int> result;
    for (int index : indices) result.push_back(list[index].id);
    return result.empty() ? "-" : joinInts(result);
}

std::string errorCodes(const std::vector<ValidationError>& errors) {
    static const char* names[] = {"IdOutOfRange", "IdDuplicate", "SurnameEmpty", "NameEmpty",
                                  "MinuteOutOfRange", "WrongOutOfRange", "SeparatorInText"};
    if (errors.empty()) return "-";
    std::string text;
    for (std::size_t i = 0; i < errors.size(); ++i) {
        text += (i ? "," : "") + std::string(names[static_cast<int>(errors[i].code)]);
        if (errors[i].task >= 0) text += std::string("(") + taskLetter(errors[i].task) + ")";
    }
    return text;
}

Participant makeParticipant(int id, const std::string& surname, int solved, int minute, int wrong) {
    Participant participant;
    participant.id = id;
    participant.surname = surname;
    participant.name = "Тест";
    for (int task = 0; task < solved && task < TASK_COUNT; ++task) {
        participant.tasks[task].acceptedMinute = minute;
        participant.tasks[task].wrongAttempts = wrong;
    }
    return participant;
}

std::string idOf(const std::vector<Participant>& list, int index) {
    return index < 0 ? tr(W_NOT_FOUND) : num(list[index].id) + " " + list[index].surname;
}

// ------------------------------------------------------------------ обычные данные
void testNormal() {
    std::vector<Participant> list;
    const LoadResult load = loadFromFile(MAIN_SET, list);
    check(G_NORMAL, {"Загрузка основного набора: записей / строк с ошибками", "Негізгі жиынды жүктеу: жазбалар / қате жолдар"},
          "14 / 0", num(load.loaded) + " / " + num(static_cast<long long>(load.badLines.size())));
    if (list.size() < 14) return;

    const Participant& first = list[findById(list, 1001)];
    check(G_NORMAL, {"1001: решено задач", "1001: шешілген есептер"}, "4", num(solvedCount(first)));
    check(G_NORMAL, {"1001: штраф 12 + (35 + 20x1) + 78 + (150 + 20x2)", "1001: айыппұл 12 + (35 + 20x1) + 78 + (150 + 20x2)"},
          "335", num(penaltyMinutes(first)));
    check(G_NORMAL, {"1011: неверные попытки по нерешённой задаче не дают штрафа",
                     "1011: шешілмеген есептегі қате әрекеттер айыппұл қоспайды"},
          "0 / 0", num(solvedCount(list[findById(list, 1011)])) + " / " + num(penaltyMinutes(list[findById(list, 1011)])));
    check(G_NORMAL, {"Поиск по номеру 1007 (совпадение есть)", "1007 нөмірі бойынша іздеу (сәйкестік бар)"},
          "1007 Петрова", idOf(list, findById(list, 1007)));
    check(G_NORMAL, {"Поиск по номеру 1500 (совпадения нет)", "1500 нөмірі бойынша іздеу (сәйкестік жоқ)"},
          tr(W_NOT_FOUND), idOf(list, findById(list, 1500)));
    check(G_NORMAL, {"Поиск по части фамилии «ова»", "Тегінің бөлігі бойынша іздеу: «ова»"},
          "1002,1005,1007,1011,1013", ids(list, findBySurnameFragment(list, "ова")));
    check(G_NORMAL, {"Поиск без учёта регистра: «ҚАСЫМ»", "Әріп регистрін ескермей іздеу: «ҚАСЫМ»"},
          "1005", ids(list, findBySurnameFragment(list, "ҚАСЫМ")));
    check(G_NORMAL, {"Поиск по казахским буквам: «әбді»", "Қазақ әріптері бойынша іздеу: «әбді»"},
          "1011", ids(list, findBySurnameFragment(list, "әбді")));
    check(G_NORMAL, {"Отбор по учебному заведению «it-колледж»", "«it-колледж» оқу орны бойынша іріктеу"},
          "1001,1004,1009,1011", ids(list, selectByInstitution(list, "it-колледж")));
    check(G_NORMAL, {"Отбор по учебному заведению «Мектеп-лицей №7»", "«Мектеп-лицей №7» оқу орны бойынша іріктеу"},
          "1002,1008,1014", ids(list, selectByInstitution(list, "Мектеп-лицей №7")));
    check(G_NORMAL, {"Решили не меньше 3 задач", "Кемінде 3 есеп шешкендер"}, "6", num(countSolvedAtLeast(list, 3)));
    check(G_NORMAL, {"Решили не меньше 4 задач", "Кемінде 4 есеп шешкендер"}, "3", num(countSolvedAtLeast(list, 4)));
    check(G_NORMAL, {"Лучший результат (победитель)", "Ең жақсы нәтиже (жеңімпаз)"},
          "1004 Төлеубаев", idOf(list, findBestIndex(list)));

    const std::vector<Standing> table = buildStandings(list);
    std::vector<int> topThree;
    for (int i = 0; i < 3; ++i) topThree.push_back(list[table[i].index].id);
    check(G_NORMAL, {"Турнирная таблица: места 1-3", "Турнирлік кесте: 1-3 орындар"}, "1004,1010,1001", joinInts(topThree));
    std::vector<int> places;
    for (const Standing& row : table) places.push_back(row.place);
    check(G_NORMAL, {"Места по порядку (равные результаты - одно место)", "Орындар ретімен (тең нәтиже - бір орын)"},
          "1,2,3,4,5,6,7,8,8,10,11,12,13,14", joinInts(places));
    check(G_NORMAL, {"Сколько решили каждую задачу A-E", "Әр есепті шешкендер саны A-E"},
          "13,10,6,3,0", joinInts(solvedByTask(list)));
    check(G_NORMAL, {"Следующий свободный номер", "Келесі бос нөмір"}, "1015", num(nextFreeId(list)));

    const bool saved = saveToFile(TEMP_FILE, list);
    std::vector<Participant> again;
    const LoadResult reload = loadFromFile(TEMP_FILE, again);
    const int index = findById(again, 1011);
    check(G_NORMAL, {"Сохранение и повторная загрузка (казахские буквы)", "Сақтау және қайта жүктеу (қазақ әріптері)"},
          "1 / 14 / Әбдіхалықова Мөлдір",
          num(saved) + " / " + num(reload.loaded) + " / " + (index < 0 ? "-" : again[index].surname + " " + again[index].name));
    std::remove(TEMP_FILE.c_str());

    // Имя файла с русскими и казахскими буквами: так бывает, когда файл выбирают в окне «Открыть».
    const bool savedCyrillic = saveToFile(CYRILLIC_FILE, list);
    const bool rightName = std::filesystem::exists(std::filesystem::u8path(CYRILLIC_FILE));
    std::vector<Participant> fromCyrillic;
    const LoadResult cyrillic = loadFromFile(CYRILLIC_FILE, fromCyrillic);
    check(G_NORMAL, {"Файл с русскими и казахскими буквами в имени: сохранён / есть под этим именем / загружено",
                     "Атауында орыс және қазақ әріптері бар файл: сақталды / осы атпен бар / жүктелді"},
          "1 / 1 / 14", num(savedCyrillic) + " / " + num(rightName) + " / " + num(cyrillic.loaded));
    std::error_code ignored;
    std::filesystem::remove(std::filesystem::u8path(CYRILLIC_FILE), ignored);
    std::remove(CYRILLIC_FILE.c_str());   // файл с искажённым именем, если сохранение его создало
}

// ------------------------------------------------------------------ пустые данные
void testEmpty() {
    std::vector<Participant> list;
    const LoadResult load = loadFromFile(EMPTY_SET, list);
    check(G_EMPTY, {"Загрузка пустого набора: открыт / записей", "Бос жиынды жүктеу: ашылды / жазбалар"},
          "1 / 0", num(load.opened) + " / " + num(load.loaded));
    check(G_EMPTY, {"Лучший результат в пустом наборе", "Бос жиындағы ең жақсы нәтиже"}, "-1", num(findBestIndex(list)));
    check(G_EMPTY, {"Подсчёт в пустом наборе (K = 0)", "Бос жиында санау (K = 0)"}, "0", num(countSolvedAtLeast(list, 0)));
    check(G_EMPTY, {"Турнирная таблица пустого набора: строк", "Бос жиынның турнирлік кестесі: жолдар"},
          "0", num(static_cast<long long>(buildStandings(list).size())));
    check(G_EMPTY, {"Статистика задач пустого набора", "Бос жиынның есептер статистикасы"},
          "0,0,0,0,0", joinInts(solvedByTask(list)));
    check(G_EMPTY, {"Первый свободный номер в пустом наборе", "Бос жиындағы бірінші бос нөмір"}, "1000", num(nextFreeId(list)));

    std::vector<Participant> full;
    loadFromFile(MAIN_SET, full);
    check(G_EMPTY, {"Поиск по пустой строке", "Бос жол бойынша іздеу"},
          "-", ids(full, findBySurnameFragment(full, "   ")));
    std::vector<Participant> missing;
    check(G_EMPTY, {"Файл не существует: открыт", "Файл жоқ: ашылды"}, "0", num(loadFromFile(MISSING_SET, missing).opened));
}

// ------------------------------------------------------------------ граничные данные
void testBoundary() {
    const std::vector<Participant> none;
    Participant participant = makeParticipant(ID_MIN, "Шекара", 0, 0, 0);
    check(G_BOUNDARY, {"Номер 1000 (наименьший)", "1000 нөмірі (ең кіші)"}, "-", errorCodes(validateParticipant(participant, none, -1)));
    participant.id = ID_MAX;
    check(G_BOUNDARY, {"Номер 9999 (наибольший)", "9999 нөмірі (ең үлкен)"}, "-", errorCodes(validateParticipant(participant, none, -1)));
    participant.id = ID_MIN - 1;
    check(G_BOUNDARY, {"Номер 999 (меньше допустимого)", "999 нөмірі (рұқсаттан кіші)"},
          "IdOutOfRange", errorCodes(validateParticipant(participant, none, -1)));
    participant.id = ID_MAX + 1;
    check(G_BOUNDARY, {"Номер 10000 (больше допустимого)", "10000 нөмірі (рұқсаттан үлкен)"},
          "IdOutOfRange", errorCodes(validateParticipant(participant, none, -1)));

    Participant maximum = makeParticipant(1500, "Максимум", TASK_COUNT, CONTEST_MINUTES, MAX_WRONG_ATTEMPTS);
    check(G_BOUNDARY, {"Минута 300 и 99 попыток по всем задачам - запись верна", "Барлық есепте 300-минут және 99 әрекет - жазба дұрыс"},
          "-", errorCodes(validateParticipant(maximum, none, -1)));
    check(G_BOUNDARY, {"Наибольший штраф: 5 x (300 + 20 x 99)", "Ең үлкен айыппұл: 5 x (300 + 20 x 99)"},
          "5 / 11400", num(solvedCount(maximum)) + " / " + num(penaltyMinutes(maximum)));
    maximum.tasks[0].acceptedMinute = CONTEST_MINUTES + 1;
    maximum.tasks[1].wrongAttempts = MAX_WRONG_ATTEMPTS + 1;
    check(G_BOUNDARY, {"Минута 301 по A и 100 попыток по B", "A есебінде 301-минут, B есебінде 100 әрекет"},
          "MinuteOutOfRange(A),WrongOutOfRange(B)", errorCodes(validateParticipant(maximum, none, -1)));
    const Participant minimum = makeParticipant(1501, "Минимум", 1, 1, 0);
    check(G_BOUNDARY, {"Задача решена на 1-й минуте с первой попытки", "Есеп 1-минутта бірінші әрекетпен шешілді"},
          "1 / 1", num(solvedCount(minimum)) + " / " + num(penaltyMinutes(minimum)));

    const std::vector<Participant> tie = {makeParticipant(1100, "Бір", 2, 30, 0), makeParticipant(1101, "Екі", 2, 30, 0),
                                          makeParticipant(1102, "Үш", 2, 40, 0)};
    std::vector<int> places;
    for (const Standing& row : buildStandings(tie)) places.push_back(row.place);
    check(G_BOUNDARY, {"Равные результаты: места 1, 1, затем 3", "Тең нәтижелер: 1, 1 орын, содан кейін 3"},
          "1,1,3", joinInts(places));
    check(G_BOUNDARY, {"Задач поровну - выше тот, у кого меньше штраф", "Есеп саны тең - айыппұлы азы жоғары"},
          "1", num(ranksHigher(makeParticipant(1200, "А", 3, 50, 0), makeParticipant(1201, "Б", 3, 40, 1))));
    check(G_BOUNDARY, {"Больше задач - выше, даже при большем штрафе", "Есеп көп - айыппұлы көп болса да жоғары"},
          "1", num(ranksHigher(makeParticipant(1202, "В", 3, 290, 9), makeParticipant(1203, "Г", 2, 1, 0))));

    std::vector<Participant> withMaxId = {makeParticipant(ID_MIN, "А", 0, 0, 0), makeParticipant(ID_MAX, "Б", 0, 0, 0)};
    check(G_BOUNDARY, {"Номер 9999 занят - ищется свободный с начала", "9999 нөмірі бос емес - бос нөмір басынан ізделеді"},
          "1001", num(nextFreeId(withMaxId)));
}

// ------------------------------------------------------------------ ошибочные данные
void testErrors() {
    std::vector<Participant> list;
    loadFromFile(MAIN_SET, list);
    Participant participant = makeParticipant(1500, "", 0, 0, 0);
    participant.name = "   ";
    check(G_ERROR, {"Пустая фамилия и имя из пробелов", "Бос тегі және бос орындардан тұратын аты"},
          "SurnameEmpty,NameEmpty", errorCodes(validateParticipant(participant, list, -1)));
    participant = makeParticipant(1001, "Қайталау", 0, 0, 0);
    check(G_ERROR, {"Добавление с занятым номером 1001", "Бос емес 1001 нөмірімен қосу"},
          "IdDuplicate", errorCodes(validateParticipant(participant, list, -1)));
    check(G_ERROR, {"Изменение записи 1001 со своим же номером", "1001 жазбасын өз нөмірімен өзгерту"},
          "-", errorCodes(validateParticipant(participant, list, findById(list, 1001))));
    participant = makeParticipant(1500, "Нүкте;үтір", 0, 0, 0);
    check(G_ERROR, {"Символ «;» в фамилии", "Тегінде «;» таңбасы"},
          "SeparatorInText", errorCodes(validateParticipant(participant, list, -1)));
    participant = makeParticipant(1500, "Теріс", 1, -5, 0);
    check(G_ERROR, {"Отрицательная минута по задаче A", "A есебінде теріс минут"},
          "MinuteOutOfRange(A)", errorCodes(validateParticipant(participant, list, -1)));

    std::vector<Participant> bad;
    const LoadResult load = loadFromFile(BAD_SET, bad);
    check(G_ERROR, {"Набор с ошибками: загружено / пропущены строки", "Қатесі бар жиын: жүктелді / өткізілген жолдар"},
          "2 / 3,4,5,6,7,8", num(load.loaded) + " / " + joinInts(load.badLines));

    int value = -1;
    const bool letters = parseInt("12a", value);
    const bool empty = parseInt("", value);
    const bool negative = parseInt("-5", value);
    const bool spaces = parseInt(" 42 ", value);
    check(G_ERROR, {"Ввод числа: «12a», «», «-5», « 42 »", "Сан енгізу: «12a», «», «-5», « 42 »"},
          "0,0,0,1 (42)", num(letters) + "," + num(empty) + "," + num(negative) + "," + num(spaces) + " (" + num(value) + ")");
}

}  // namespace

int main(int argc, char* argv[]) {
    bool kazakh = false;
    for (int i = 1; i < argc; ++i) {
        if (std::string(argv[i]) == "--kz") kazakh = true;
    }
    setLang(kazakh ? Lang::Kz : Lang::Ru);
    setupConsole(tr(T_TITLE));

    testNormal();
    testEmpty();
    testBoundary();
    testErrors();

    std::ofstream file(kazakh ? "tests_result_kz.txt" : "tests_result.txt", std::ios::binary);
    int failed = 0;
    std::string text = std::string(tr(T_HEADER)) + "\n";
    for (std::size_t i = 0; i < g_rows.size(); ++i) {
        const Row& row = g_rows[i];
        if (!row.ok) ++failed;
        text += num(static_cast<long long>(i + 1)) + " | " + row.group + " | " + row.what + " | " + row.expected + " | " +
                row.actual + " | " + tr(row.ok ? T_PASS : T_FAIL) + "\n";
    }
    text += std::string(tr(T_TOTAL)) + num(static_cast<long long>(g_rows.size())) + tr(T_PASSED) +
            num(static_cast<long long>(g_rows.size()) - failed) + tr(T_FAILED) + num(failed) + "\n";
    std::cout << text;
    file << text;
    return failed;
}
