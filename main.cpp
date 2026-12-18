// Турнирная таблица чемпионата по спортивному программированию - консольное меню.
// Запуск: tournament.exe [файл данных] [--kz]
//   файл данных по умолчанию - data/participants.txt; --kz - сразу включить казахский язык.
#include <iostream>
#include <set>
#include <string>
#include <vector>

#include "console_io.h"
#include "lang.h"
#include "textutil.h"
#include "tournament.h"

namespace {

const std::string DEFAULT_DATA_FILE = "data/participants.txt";
const std::string KZ_FLAG = "--kz";
constexpr int MAX_MENU_ITEM = 14;

// Ширина столбцов таблиц, символов.
constexpr std::size_t W_PLACE = 6;
constexpr std::size_t W_ID = 6;
constexpr std::size_t W_NAME = 24;
constexpr std::size_t W_INSTITUTION = 24;
constexpr std::size_t W_TASK = 8;
constexpr std::size_t W_SOLVED = 8;
constexpr std::size_t W_PENALTY = 8;
constexpr std::size_t PERCENT = 100;

// ------------------------------------------------------------------ надписи на двух языках
const Text T_TITLE{"Турнирная таблица чемпионата по спортивному программированию",
                   "Спорттық бағдарламалау чемпионатының турнирлік кестесі"};
const Text T_MENU[MAX_MENU_ITEM + 1] = {
    {"Выход", "Шығу"},
    {"Турнирная таблица", "Турнирлік кесте"},
    {"Список участников", "Қатысушылар тізімі"},
    {"Добавить участника", "Қатысушы қосу"},
    {"Изменить участника", "Қатысушыны өзгерту"},
    {"Удалить участника", "Қатысушыны жою"},
    {"Найти по регистрационному номеру", "Тіркеу нөмірі бойынша іздеу"},
    {"Найти по части фамилии", "Тегінің бөлігі бойынша іздеу"},
    {"Отбор по учебному заведению", "Оқу орны бойынша іріктеу"},
    {"Сколько участников решили не меньше K задач", "Кемінде K есеп шешкен қатысушылар саны"},
    {"Победитель (лучший результат)", "Жеңімпаз (ең жақсы нәтиже)"},
    {"Статистика по задачам", "Есептер бойынша статистика"},
    {"Сохранить в файл", "Файлға сақтау"},
    {"Загрузить из файла", "Файлдан жүктеу"},
    {"Тіл: қазақша", "Язык: русский"},
};
const Text T_FILE{"Файл данных", "Деректер файлы"};
const Text T_PARTICIPANTS{"участников", "қатысушы"};
const Text T_UNSAVED{"есть несохранённые изменения", "сақталмаған өзгерістер бар"};
const Text T_CHOOSE{"Выберите пункт меню", "Мәзір тармағын таңдаңыз"};
const Text T_BAD_CHOICE{"Нет такого пункта меню.", "Мәзірде мұндай тармақ жоқ."};
const Text T_ENTER_TO_MENU{"Нажмите Enter, чтобы вернуться в меню", "Мәзірге оралу үшін Enter пернесін басыңыз"};
const Text T_NOT_NUMBER{"Нужно ввести целое число от ", "Бүтін сан енгізу керек: "};
const Text T_TO{" до ", " - "};
const Text T_EMPTY_LIST{"Список участников пуст.", "Қатысушылар тізімі бос."};

const Text H_PLACE{"Место", "Орын"};
const Text H_PARTICIPANT{"Участник", "Қатысушы"};
const Text H_INSTITUTION{"Учеб. заведение", "Оқу орны"};
const Text H_SOLVED{"Решено", "Шешілді"};
const Text H_PENALTY{"Штраф", "Айыппұл"};
const Text T_LEGEND{"+N М - задача решена на М-й минуте после N неверных попыток; -N - не решена, N неверных попыток; "
                    ". - попыток не было. Штраф - в минутах.",
                    "+N М - есеп М-минутта N қате әрекеттен кейін шешілді; -N - шешілмеді, N қате әрекет; "
                    ". - әрекет болмады. Айыппұл - минутпен."};

const Text P_ID{"Регистрационный номер (1000-9999)", "Тіркеу нөмірі (1000-9999)"};
const Text P_ID_AUTO{"Enter - свободный номер ", "Enter - бос нөмір "};
const Text P_SURNAME{"Фамилия", "Тегі"};
const Text P_NAME{"Имя", "Аты"};
const Text P_INSTITUTION{"Учебное заведение (можно не заполнять)", "Оқу орны (толтырмауға болады)"};
const Text P_KEEP{"Enter - оставить", "Enter - қалдыру"};
const Text P_TASK{"Задача ", ""};
const Text P_TASK_SUFFIX{"", " есебі"};
const Text P_MINUTE{"минута принятого решения (0 - не решена)", "шешім қабылданған минут (0 - шешілмеді)"};
const Text P_WRONG{"неверных попыток", "қате әрекеттер саны"};
const Text P_FRAGMENT{"Часть фамилии", "Тегінің бөлігі"};
const Text P_K{"Минимальное число решённых задач K", "Шешілген есептердің ең аз саны K"};
const Text P_INSTITUTION_CHOICE{"Номер или название учебного заведения", "Оқу орнының нөмірі немесе атауы"};
const Text P_CONFIRM_DELETE{"Удалить этого участника? (1 - да, 0 - нет)", "Осы қатысушыны жою керек пе? (1 - иә, 0 - жоқ)"};
const Text P_SAVE_ON_EXIT{"Сохранить изменения перед выходом? (1 - да, 0 - нет)",
                          "Шықпас бұрын өзгерістерді сақтау керек пе? (1 - иә, 0 - жоқ)"};
const Text P_LOAD_PATH{"Путь к файлу (Enter - ", "Файл жолы (Enter - "};

const Text E_ID_RANGE{"регистрационный номер должен быть от 1000 до 9999",
                      "тіркеу нөмірі 1000-нан 9999-ға дейін болуы керек"};
const Text E_ID_DUPLICATE{"участник с таким номером уже есть", "мұндай нөмірлі қатысушы бар"};
const Text E_SURNAME{"фамилия не заполнена", "тегі толтырылмаған"};
const Text E_NAME{"имя не заполнено", "аты толтырылмаған"};
const Text E_MINUTE{"минута должна быть от 0 до 300", "минут 0-ден 300-ге дейін болуы керек"};
const Text E_WRONG{"неверных попыток должно быть от 0 до 99", "қате әрекеттер 0-ден 99-ға дейін болуы керек"};
const Text E_SEPARATOR{"в тексте не должно быть символа «;»", "мәтінде «;» таңбасы болмауы керек"};
const Text E_HEADER{"Запись не принята, ошибки:", "Жазба қабылданбады, қателер:"};
const Text E_NO_FREE_ID{"Свободных номеров нет.", "Бос нөмір жоқ."};

const Text M_ADDED{"Участник добавлен.", "Қатысушы қосылды."};
const Text M_CHANGED{"Данные участника изменены.", "Қатысушы деректері өзгертілді."};
const Text M_DELETED{"Участник удалён.", "Қатысушы жойылды."};
const Text M_CANCELLED{"Отменено.", "Бас тартылды."};
const Text M_NOT_FOUND{"Участник с таким номером не найден.", "Мұндай нөмірлі қатысушы табылмады."};
const Text M_FRAGMENT_EMPTY{"Часть фамилии не введена.", "Тегінің бөлігі енгізілмеді."};
const Text M_FOUND{"Найдено участников: ", "Табылған қатысушылар: "};
const Text M_NOTHING_FOUND{"Совпадений нет.", "Сәйкестік жоқ."};
const Text M_NO_INSTITUTIONS{"Учебные заведения не указаны ни у одного участника.",
                             "Бірде-бір қатысушының оқу орны көрсетілмеген."};
const Text M_INSTITUTIONS{"Учебные заведения:", "Оқу орындары:"};
const Text M_SELECTED{"Участников из этого учебного заведения: ", "Осы оқу орнының қатысушылары: "};
const Text M_COUNT{"Решили не меньше K задач (K = ", "Кемінде K есеп шешкендер (K = "};
const Text M_COUNT_TAIL{"): ", "): "};
const Text M_OF{" из ", " / "};
const Text M_BEST{"Лучший результат:", "Ең жақсы нәтиже:"};
const Text M_SHARED{"Первое место делят участников: ", "Бірінші орынды бөлісетін қатысушылар: "};
const Text M_TASK_STAT{"решили ", "шешкендер: "};
const Text M_NOBODY{"Не решил никто: ", "Ешкім шешпеген есептер: "};
const Text M_ALL_SOLVED_BY_SOMEONE{"Каждую задачу решил хотя бы один участник.",
                                   "Әр есепті кемінде бір қатысушы шешті."};
const Text M_SAVED{"Сохранено в файл: ", "Файлға сақталды: "};
const Text M_SAVE_ERROR{"Не удалось сохранить файл: ", "Файлды сақтау мүмкін болмады: "};
const Text M_LOADED{"Загружено участников: ", "Жүктелген қатысушылар: "};
const Text M_FILE_MISSING{"Файл не найден, список пуст: ", "Файл табылмады, тізім бос: "};
const Text M_BAD_LINES{"Пропущены строки с ошибками: ", "Қатесі бар жолдар өткізіліп жіберілді: "};

const Text C_ID{"Регистрационный номер: ", "Тіркеу нөмірі: "};
const Text C_PARTICIPANT{"Участник: ", "Қатысушы: "};
const Text C_INSTITUTION{"Учебное заведение: ", "Оқу орны: "};
const Text C_NOT_SET{"не указано", "көрсетілмеген"};
const Text C_SOLVED_AT{"решена на минуте ", "шешілген минуты: "};
const Text C_WRONG{", неверных попыток: ", ", қате әрекеттер: "};
const Text C_NOT_SOLVED{"не решена", "шешілмеді"};
const Text C_SOLVED{"Решено задач: ", "Шешілген есептер: "};
const Text C_PENALTY{"Штраф = ", "Айыппұл = "};
const Text C_MIN{" мин", " мин"};

struct InputEnded {};   // ввод закончился (конец файла при демонстрации из файла)

struct App {
    std::vector<Participant> list;
    std::string path;
    bool changed = false;
};

// ------------------------------------------------------------------ ввод
std::string askLine(const std::string& prompt) {
    std::cout << prompt << ": ";
    std::string line;
    if (!readLine(line)) throw InputEnded{};
    return trim(line);
}

// Целое число в диапазоне; пустой ввод допускается, если задано значение по умолчанию.
int askInt(const std::string& prompt, int minValue, int maxValue, bool hasDefault = false, int defaultValue = 0) {
    while (true) {
        const std::string answer = askLine(prompt);
        if (answer.empty() && hasDefault) return defaultValue;
        int value = 0;
        if (parseInt(answer, value) && value >= minValue && value <= maxValue) return value;
        std::cout << tr(T_NOT_NUMBER) << minValue << tr(T_TO) << maxValue << ".\n";
    }
}

std::string withDefault(const std::string& label, const std::string& current) {
    return label + " [" + current + "; " + tr(P_KEEP) + "]";
}

std::string taskPrompt(int task, const Text& what) {
    return std::string(tr(P_TASK)) + taskLetter(task) + tr(P_TASK_SUFFIX) + ": " + tr(what);
}

void waitEnter() {
    askLine(tr(T_ENTER_TO_MENU));
}

// ------------------------------------------------------------------ вывод
std::string errorText(const ValidationError& error) {
    std::string prefix;
    if (error.task >= 0) prefix = std::string(tr(P_TASK)) + taskLetter(error.task) + tr(P_TASK_SUFFIX) + ": ";
    switch (error.code) {
        case ErrorCode::IdOutOfRange: return prefix + tr(E_ID_RANGE);
        case ErrorCode::IdDuplicate: return prefix + tr(E_ID_DUPLICATE);
        case ErrorCode::SurnameEmpty: return prefix + tr(E_SURNAME);
        case ErrorCode::NameEmpty: return prefix + tr(E_NAME);
        case ErrorCode::MinuteOutOfRange: return prefix + tr(E_MINUTE);
        case ErrorCode::WrongOutOfRange: return prefix + tr(E_WRONG);
        case ErrorCode::SeparatorInText: return prefix + tr(E_SEPARATOR);
    }
    return prefix;
}

std::string fullName(const Participant& participant) {
    return participant.surname + " " + participant.name;
}

std::string taskCell(const TaskResult& result) {
    if (isSolved(result)) {
        return "+" + (result.wrongAttempts > 0 ? std::to_string(result.wrongAttempts) : std::string()) + " " +
               std::to_string(result.acceptedMinute);
    }
    if (result.wrongAttempts > 0) return "-" + std::to_string(result.wrongAttempts);
    return ".";
}

void printRule(bool withPlace) {
    const std::size_t width = (withPlace ? W_PLACE : 0) + W_ID + W_NAME + W_INSTITUTION + W_TASK * TASK_COUNT +
                              W_SOLVED + W_PENALTY;
    std::cout << std::string(width, '-') << '\n';
}

void printHeader(bool withPlace) {
    printRule(withPlace);
    if (withPlace) std::cout << padRight(tr(H_PLACE), W_PLACE - 1) << ' ';
    std::cout << padRight("№", W_ID) << padRight(tr(H_PARTICIPANT), W_NAME) << padRight(tr(H_INSTITUTION), W_INSTITUTION);
    for (int task = 0; task < TASK_COUNT; ++task) std::cout << padRight(std::string(1, taskLetter(task)), W_TASK);
    std::cout << padLeft(tr(H_SOLVED), W_SOLVED - 1) << ' ' << padLeft(tr(H_PENALTY), W_PENALTY) << '\n';
    printRule(withPlace);
}

void printRow(const Participant& participant, int place) {
    if (place > 0) std::cout << padRight(std::to_string(place), W_PLACE - 1) << ' ';
    std::cout << padRight(std::to_string(participant.id), W_ID) << padRight(fullName(participant), W_NAME - 1) << ' '
              << padRight(participant.institution, W_INSTITUTION - 1) << ' ';
    for (int task = 0; task < TASK_COUNT; ++task) std::cout << padRight(taskCell(participant.tasks[task]), W_TASK);
    std::cout << padLeft(std::to_string(solvedCount(participant)), W_SOLVED - 1) << ' '
              << padLeft(std::to_string(penaltyMinutes(participant)), W_PENALTY) << '\n';
}

void printLegend(bool withPlace) {
    printRule(withPlace);
    std::cout << tr(T_LEGEND) << '\n';
}

// Просмотр записей по списку индексов (цикл for по набору).
void printRows(const std::vector<Participant>& list, const std::vector<int>& indices) {
    printHeader(false);
    for (int index : indices) printRow(list[index], 0);
    printLegend(false);
}

void printStandingRows(const std::vector<Participant>& list, const std::vector<Standing>& rows) {
    printHeader(true);
    for (const Standing& row : rows) printRow(list[row.index], row.place);
    printLegend(true);
}

// Карточка участника с расчётом штрафа по формуле (1).
void printCard(const Participant& participant) {
    std::cout << tr(C_ID) << participant.id << '\n'
              << tr(C_PARTICIPANT) << fullName(participant) << '\n'
              << tr(C_INSTITUTION) << (participant.institution.empty() ? tr(C_NOT_SET) : participant.institution) << '\n';
    std::string formula;
    for (int task = 0; task < TASK_COUNT; ++task) {
        const TaskResult& result = participant.tasks[task];
        std::cout << "  " << tr(P_TASK) << taskLetter(task) << tr(P_TASK_SUFFIX) << ": ";
        if (isSolved(result)) {
            std::cout << tr(C_SOLVED_AT) << result.acceptedMinute;
            formula += (formula.empty() ? "" : " + ");
            formula += result.wrongAttempts > 0
                           ? "(" + std::to_string(result.acceptedMinute) + " + " + std::to_string(PENALTY_PER_WRONG) +
                                 " x " + std::to_string(result.wrongAttempts) + ")"
                           : std::to_string(result.acceptedMinute);
        } else {
            std::cout << tr(C_NOT_SOLVED);
        }
        std::cout << tr(C_WRONG) << result.wrongAttempts << '\n';
    }
    std::cout << tr(C_SOLVED) << solvedCount(participant) << '\n'
              << tr(C_PENALTY) << (formula.empty() ? "0" : formula + " = " + std::to_string(penaltyMinutes(participant)))
              << tr(C_MIN) << '\n';
}

void printErrors(const std::vector<ValidationError>& errors) {
    std::cout << tr(E_HEADER) << '\n';
    for (const ValidationError& error : errors) std::cout << "  - " << errorText(error) << '\n';
}

bool listIsEmpty(const App& app) {
    if (!app.list.empty()) return false;
    std::cout << tr(T_EMPTY_LIST) << '\n';
    return true;
}

// ------------------------------------------------------------------ ввод записи
// При изменении (editing) в подсказке показывается текущее значение, Enter оставляет его.
void inputParticipant(Participant& participant, bool editing, int suggestedId) {
    if (!editing) {
        const std::string prompt = std::string(tr(P_ID)) + " [" + tr(P_ID_AUTO) + std::to_string(suggestedId) + "]";
        participant.id = askInt(prompt, 0, ID_MAX * 10, true, suggestedId);
    }
    std::string answer = askLine(editing ? withDefault(tr(P_SURNAME), participant.surname) : tr(P_SURNAME));
    if (!editing || !answer.empty()) participant.surname = answer;
    answer = askLine(editing ? withDefault(tr(P_NAME), participant.name) : tr(P_NAME));
    if (!editing || !answer.empty()) participant.name = answer;
    answer = askLine(editing ? withDefault(tr(P_INSTITUTION), participant.institution) : tr(P_INSTITUTION));
    if (!editing || !answer.empty()) participant.institution = answer;
    for (int task = 0; task < TASK_COUNT; ++task) {
        TaskResult& result = participant.tasks[task];
        if (editing) {
            result.acceptedMinute = askInt(withDefault(taskPrompt(task, P_MINUTE), std::to_string(result.acceptedMinute)),
                                           0, CONTEST_MINUTES * 10, true, result.acceptedMinute);
            result.wrongAttempts = askInt(withDefault(taskPrompt(task, P_WRONG), std::to_string(result.wrongAttempts)),
                                          0, MAX_WRONG_ATTEMPTS * 10, true, result.wrongAttempts);
        } else {
            result.acceptedMinute = askInt(taskPrompt(task, P_MINUTE), 0, CONTEST_MINUTES * 10);
            result.wrongAttempts = askInt(taskPrompt(task, P_WRONG), 0, MAX_WRONG_ATTEMPTS * 10);
        }
    }
}

int askExistingIndex(const App& app) {
    const int id = askInt(tr(P_ID), 0, ID_MAX * 10);
    const int index = findById(app.list, id);
    if (index == -1) std::cout << tr(M_NOT_FOUND) << '\n';
    return index;
}

// ------------------------------------------------------------------ пункты меню
void showStandings(const App& app) {
    if (listIsEmpty(app)) return;
    printStandingRows(app.list, buildStandings(app.list));
}

void showList(const App& app) {
    if (listIsEmpty(app)) return;
    std::vector<int> all;
    for (std::size_t i = 0; i < app.list.size(); ++i) all.push_back(static_cast<int>(i));
    printRows(app.list, all);
}

void addParticipant(App& app) {
    const int suggestedId = nextFreeId(app.list);
    if (suggestedId == -1) {
        std::cout << tr(E_NO_FREE_ID) << '\n';
        return;
    }
    Participant participant;
    inputParticipant(participant, false, suggestedId);
    const std::vector<ValidationError> errors = validateParticipant(participant, app.list, -1);
    if (!errors.empty()) {
        printErrors(errors);
        return;
    }
    app.list.push_back(participant);
    app.changed = true;
    std::cout << tr(M_ADDED) << '\n';
    printCard(participant);
}

void editParticipant(App& app) {
    if (listIsEmpty(app)) return;
    const int index = askExistingIndex(app);
    if (index == -1) return;
    printCard(app.list[index]);
    Participant edited = app.list[index];
    inputParticipant(edited, true, edited.id);
    const std::vector<ValidationError> errors = validateParticipant(edited, app.list, index);
    if (!errors.empty()) {
        printErrors(errors);
        return;
    }
    app.list[index] = edited;
    app.changed = true;
    std::cout << tr(M_CHANGED) << '\n';
    printCard(edited);
}

void deleteParticipant(App& app) {
    if (listIsEmpty(app)) return;
    const int index = askExistingIndex(app);
    if (index == -1) return;
    printCard(app.list[index]);
    if (askInt(tr(P_CONFIRM_DELETE), 0, 1) == 1) {
        app.list.erase(app.list.begin() + index);
        app.changed = true;
        std::cout << tr(M_DELETED) << '\n';
    } else {
        std::cout << tr(M_CANCELLED) << '\n';
    }
}

void searchById(const App& app) {
    if (listIsEmpty(app)) return;
    const int index = askExistingIndex(app);
    if (index != -1) printCard(app.list[index]);
}

void searchBySurname(const App& app) {
    if (listIsEmpty(app)) return;
    const std::string fragment = askLine(tr(P_FRAGMENT));
    if (fragment.empty()) {
        std::cout << tr(M_FRAGMENT_EMPTY) << '\n';
        return;
    }
    const std::vector<int> found = findBySurnameFragment(app.list, fragment);
    if (found.empty()) {
        std::cout << tr(M_NOTHING_FOUND) << '\n';
        return;
    }
    std::cout << tr(M_FOUND) << found.size() << '\n';
    printRows(app.list, found);
}

void selectInstitution(const App& app) {
    if (listIsEmpty(app)) return;
    const std::vector<std::string> names = listInstitutions(app.list);
    if (names.empty()) {
        std::cout << tr(M_NO_INSTITUTIONS) << '\n';
        return;
    }
    std::cout << tr(M_INSTITUTIONS) << '\n';
    for (std::size_t i = 0; i < names.size(); ++i) std::cout << "  " << i + 1 << ". " << names[i] << '\n';
    std::string wanted = askLine(tr(P_INSTITUTION_CHOICE));
    int number = 0;
    if (parseInt(wanted, number) && number >= 1 && number <= static_cast<int>(names.size())) wanted = names[number - 1];
    const std::vector<int> selected = selectByInstitution(app.list, wanted);
    std::cout << tr(M_SELECTED) << selected.size() << '\n';
    if (selected.empty()) return;
    // выводим отобранных участников в порядке турнирной таблицы, с их местами
    const std::set<int> chosen(selected.begin(), selected.end());
    std::vector<Standing> rows;
    for (const Standing& row : buildStandings(app.list)) {
        if (chosen.count(row.index) > 0) rows.push_back(row);
    }
    printStandingRows(app.list, rows);
}

void countAtLeast(const App& app) {
    if (listIsEmpty(app)) return;
    const int k = askInt(tr(P_K), 0, TASK_COUNT);
    const int count = countSolvedAtLeast(app.list, k);
    std::cout << tr(M_COUNT) << k << tr(M_COUNT_TAIL) << count << tr(M_OF) << app.list.size() << '\n';
}

void showBest(const App& app) {
    if (listIsEmpty(app)) return;
    const int best = findBestIndex(app.list);
    std::cout << tr(M_BEST) << '\n';
    printCard(app.list[best]);
    int shared = 0;
    for (const Standing& row : buildStandings(app.list)) {
        if (row.place == 1) ++shared;
    }
    if (shared > 1) std::cout << tr(M_SHARED) << shared << '\n';
}

void showTaskStats(const App& app) {
    if (listIsEmpty(app)) return;
    const std::vector<int> counts = solvedByTask(app.list);
    std::string nobody;
    for (int task = 0; task < TASK_COUNT; ++task) {
        // округление до целого процента: 13 из 14 - это 93 %, а не 92 %
        const std::size_t percent =
            (static_cast<std::size_t>(counts[task]) * PERCENT + app.list.size() / 2) / app.list.size();
        std::cout << "  " << tr(P_TASK) << taskLetter(task) << tr(P_TASK_SUFFIX) << ": " << tr(M_TASK_STAT)
                  << counts[task] << tr(M_OF) << app.list.size() << " (" << percent << " %)\n";
        if (counts[task] == 0) nobody += (nobody.empty() ? "" : ", ") + std::string(1, taskLetter(task));
    }
    if (nobody.empty()) std::cout << tr(M_ALL_SOLVED_BY_SOMEONE) << '\n';
    else std::cout << tr(M_NOBODY) << nobody << '\n';
}

void saveData(App& app) {
    if (saveToFile(app.path, app.list)) {
        app.changed = false;
        std::cout << tr(M_SAVED) << app.path << '\n';
    } else {
        std::cout << tr(M_SAVE_ERROR) << app.path << '\n';
    }
}

void reportLoad(const LoadResult& result, const std::string& path) {
    if (!result.opened) {
        std::cout << tr(M_FILE_MISSING) << path << '\n';
        return;
    }
    std::cout << tr(M_LOADED) << result.loaded << " (" << path << ")\n";
    if (!result.badLines.empty()) {
        std::cout << tr(M_BAD_LINES);
        for (std::size_t i = 0; i < result.badLines.size(); ++i) std::cout << (i ? ", " : "") << result.badLines[i];
        std::cout << '\n';
    }
}

void loadData(App& app) {
    std::string path = askLine(std::string(tr(P_LOAD_PATH)) + app.path + ")");
    if (path.empty()) path = app.path;
    std::vector<Participant> loaded;
    const LoadResult result = loadFromFile(path, loaded);
    reportLoad(result, path);
    if (!result.opened) return;
    app.list = loaded;
    app.path = path;
    app.changed = false;
}

void toggleLanguage() {
    setLang(currentLang() == Lang::Ru ? Lang::Kz : Lang::Ru);
    setConsoleTitleUtf8(tr(T_TITLE));
}

void printMenu(const App& app) {
    std::cout << "\n=== " << tr(T_TITLE) << " ===\n"
              << tr(T_FILE) << ": " << app.path << " | " << app.list.size() << ' ' << tr(T_PARTICIPANTS)
              << (app.changed ? std::string(" | ") + tr(T_UNSAVED) : "") << '\n';
    for (int item = 1; item <= MAX_MENU_ITEM; ++item) {
        std::cout << padLeft(std::to_string(item), 3) << ". " << tr(T_MENU[item]) << '\n';
    }
    std::cout << padLeft("0", 3) << ". " << tr(T_MENU[0]) << '\n';
}

void runMenu(App& app) {
    while (true) {
        printMenu(app);
        const int choice = askInt(tr(T_CHOOSE), 0, MAX_MENU_ITEM);
        std::cout << '\n';
        switch (choice) {
            case 0:
                if (app.changed && askInt(tr(P_SAVE_ON_EXIT), 0, 1) == 1) saveData(app);
                return;
            case 1: showStandings(app); break;
            case 2: showList(app); break;
            case 3: addParticipant(app); break;
            case 4: editParticipant(app); break;
            case 5: deleteParticipant(app); break;
            case 6: searchById(app); break;
            case 7: searchBySurname(app); break;
            case 8: selectInstitution(app); break;
            case 9: countAtLeast(app); break;
            case 10: showBest(app); break;
            case 11: showTaskStats(app); break;
            case 12: saveData(app); break;
            case 13: loadData(app); break;
            case 14: toggleLanguage(); continue;
            default: std::cout << tr(T_BAD_CHOICE) << '\n'; continue;
        }
        waitEnter();
    }
}

}  // namespace

int main(int argc, char* argv[]) {
    App app;
    app.path = DEFAULT_DATA_FILE;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == KZ_FLAG) setLang(Lang::Kz);
        else app.path = arg;
    }
    setupConsole(tr(T_TITLE));
    reportLoad(loadFromFile(app.path, app.list), app.path);
    try {
        runMenu(app);
    } catch (const InputEnded&) {
        std::cout << '\n';
    }
    return 0;
}
