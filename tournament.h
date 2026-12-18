// Турнирная таблица чемпионата по спортивному программированию.
// Структура записи об участнике и функции обработки набора записей (без ввода-вывода на экран).
#pragma once

#include <string>
#include <vector>

constexpr int TASK_COUNT = 5;            // задачи A, B, C, D, E
constexpr int CONTEST_MINUTES = 300;     // продолжительность тура, мин
constexpr int PENALTY_PER_WRONG = 20;    // штраф за каждую неверную попытку по решённой задаче, мин (правила ICPC)
constexpr int ID_MIN = 1000;             // наименьший регистрационный номер
constexpr int ID_MAX = 9999;             // наибольший регистрационный номер
constexpr int MAX_WRONG_ATTEMPTS = 99;   // наибольшее число неверных попыток по одной задаче
constexpr int NOT_SOLVED = 0;            // значение минуты, если задача не решена
constexpr char FIELD_SEPARATOR = ';';    // разделитель полей в файле данных

// Результат участника по одной задаче.
struct TaskResult {
    int acceptedMinute = NOT_SOLVED;     // минута принятого решения (1-300), 0 - задача не решена
    int wrongAttempts = 0;               // число неверных попыток (0-99)
};

// Запись об участнике чемпионата.
struct Participant {
    int id = 0;                          // регистрационный номер (1000-9999), обязательное
    std::string surname;                 // фамилия, обязательное
    std::string name;                    // имя, обязательное
    std::string institution;             // учебное заведение, необязательное
    TaskResult tasks[TASK_COUNT];        // результаты по задачам A-E
};

// Ошибки проверки записи.
enum class ErrorCode {
    IdOutOfRange,      // номер вне диапазона 1000-9999
    IdDuplicate,       // номер уже занят другим участником
    SurnameEmpty,      // фамилия не заполнена
    NameEmpty,         // имя не заполнено
    MinuteOutOfRange,  // минута решения вне диапазона 0-300
    WrongOutOfRange,   // число неверных попыток вне диапазона 0-99
    SeparatorInText    // в тексте есть символ «;», который разделяет поля в файле
};

struct ValidationError {
    ErrorCode code;
    int task;          // номер задачи (0-4) для ошибок по задаче, иначе -1
};

// Строка турнирной таблицы.
struct Standing {
    int index;         // индекс участника в наборе
    int place;         // место (при равенстве результатов места одинаковые)
    int solved;        // решено задач
    int penalty;       // штрафное время, мин
};

// Итог загрузки файла.
struct LoadResult {
    bool opened = false;              // файл удалось открыть
    int loaded = 0;                   // сколько записей загружено
    std::vector<int> badLines;        // номера строк, которые пропущены из-за ошибок
};

char taskLetter(int task);
bool isSolved(const TaskResult& result);

// Проверка записи. all - набор, в который добавляется или в котором изменяется запись;
// ignoreIndex - индекс изменяемой записи (её номер не считается повтором), -1 при добавлении.
std::vector<ValidationError> validateParticipant(const Participant& participant,
                                                 const std::vector<Participant>& all, int ignoreIndex);

// Показатели одной записи.
int solvedCount(const Participant& participant);
int penaltyMinutes(const Participant& participant);
bool ranksHigher(const Participant& first, const Participant& second);

// Поиск, подсчёт и отбор.
int findById(const std::vector<Participant>& list, int id);
std::vector<int> findBySurnameFragment(const std::vector<Participant>& list, const std::string& fragment);
std::vector<int> selectByInstitution(const std::vector<Participant>& list, const std::string& institution);
std::vector<std::string> listInstitutions(const std::vector<Participant>& list);
int countSolvedAtLeast(const std::vector<Participant>& list, int minSolved);
int findBestIndex(const std::vector<Participant>& list);
std::vector<int> solvedByTask(const std::vector<Participant>& list);

// Итоговый алгоритм: турнирная таблица с местами.
std::vector<Standing> buildStandings(const std::vector<Participant>& list);

int nextFreeId(const std::vector<Participant>& list);

// Файл данных: одна строка - один участник, поля через «;»:
// номер;фамилия;имя;учебное заведение;минута A;попытки A;...;минута E;попытки E
LoadResult loadFromFile(const std::string& path, std::vector<Participant>& list);
bool saveToFile(const std::string& path, const std::vector<Participant>& list);
