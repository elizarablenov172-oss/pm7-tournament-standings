#include "tournament.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <sstream>

#include "textutil.h"

namespace {

constexpr int FIELDS_PER_RECORD = 4 + 2 * TASK_COUNT;   // номер, фамилия, имя, заведение + 2 числа на задачу

bool hasSeparator(const std::string& text) {
    return text.find(FIELD_SEPARATOR) != std::string::npos;
}

std::vector<std::string> splitLine(const std::string& line) {
    std::vector<std::string> fields;
    std::string field;
    std::istringstream stream(line);
    while (std::getline(stream, field, FIELD_SEPARATOR)) fields.push_back(trim(field));
    if (!line.empty() && line.back() == FIELD_SEPARATOR) fields.push_back("");
    return fields;
}

bool parseRecord(const std::string& line, Participant& participant) {
    const std::vector<std::string> fields = splitLine(line);
    if (static_cast<int>(fields.size()) != FIELDS_PER_RECORD) return false;
    Participant result;
    if (!parseInt(fields[0], result.id)) return false;
    result.surname = fields[1];
    result.name = fields[2];
    result.institution = fields[3];
    for (int task = 0; task < TASK_COUNT; ++task) {
        if (!parseInt(fields[4 + 2 * task], result.tasks[task].acceptedMinute)) return false;
        if (!parseInt(fields[5 + 2 * task], result.tasks[task].wrongAttempts)) return false;
    }
    participant = result;
    return true;
}

}  // namespace

char taskLetter(int task) {
    return static_cast<char>('A' + task);
}

bool isSolved(const TaskResult& result) {
    return result.acceptedMinute != NOT_SOLVED;
}

std::vector<ValidationError> validateParticipant(const Participant& participant,
                                                 const std::vector<Participant>& all, int ignoreIndex) {
    std::vector<ValidationError> errors;
    if (participant.id < ID_MIN || participant.id > ID_MAX) {
        errors.push_back({ErrorCode::IdOutOfRange, -1});
    } else {
        const int found = findById(all, participant.id);
        if (found != -1 && found != ignoreIndex) errors.push_back({ErrorCode::IdDuplicate, -1});
    }
    if (trim(participant.surname).empty()) errors.push_back({ErrorCode::SurnameEmpty, -1});
    if (trim(participant.name).empty()) errors.push_back({ErrorCode::NameEmpty, -1});
    if (hasSeparator(participant.surname) || hasSeparator(participant.name) ||
        hasSeparator(participant.institution)) {
        errors.push_back({ErrorCode::SeparatorInText, -1});
    }
    for (int task = 0; task < TASK_COUNT; ++task) {
        const TaskResult& result = participant.tasks[task];
        if (result.acceptedMinute < 0 || result.acceptedMinute > CONTEST_MINUTES) {
            errors.push_back({ErrorCode::MinuteOutOfRange, task});
        }
        if (result.wrongAttempts < 0 || result.wrongAttempts > MAX_WRONG_ATTEMPTS) {
            errors.push_back({ErrorCode::WrongOutOfRange, task});
        }
    }
    return errors;
}

int solvedCount(const Participant& participant) {
    int count = 0;
    for (int task = 0; task < TASK_COUNT; ++task) {
        if (isSolved(participant.tasks[task])) ++count;
    }
    return count;
}

// Формула (1): штраф = сумма по решённым задачам (минута принятия + 20 x неверные попытки).
// Неверные попытки по нерешённой задаче штраф не увеличивают.
int penaltyMinutes(const Participant& participant) {
    int penalty = 0;
    for (int task = 0; task < TASK_COUNT; ++task) {
        const TaskResult& result = participant.tasks[task];
        if (isSolved(result)) {
            penalty += result.acceptedMinute + PENALTY_PER_WRONG * result.wrongAttempts;
        }
    }
    return penalty;
}

// Выше тот, кто решил больше задач; при равном числе задач - у кого меньше штраф.
bool ranksHigher(const Participant& first, const Participant& second) {
    const int solvedFirst = solvedCount(first);
    const int solvedSecond = solvedCount(second);
    if (solvedFirst != solvedSecond) return solvedFirst > solvedSecond;
    return penaltyMinutes(first) < penaltyMinutes(second);
}

int findById(const std::vector<Participant>& list, int id) {
    for (std::size_t i = 0; i < list.size(); ++i) {
        if (list[i].id == id) return static_cast<int>(i);
    }
    return -1;
}

std::vector<int> findBySurnameFragment(const std::vector<Participant>& list, const std::string& fragment) {
    std::vector<int> found;
    const std::string needle = utf8ToLower(trim(fragment));
    if (needle.empty()) return found;
    for (std::size_t i = 0; i < list.size(); ++i) {
        if (utf8ToLower(list[i].surname).find(needle) != std::string::npos) {
            found.push_back(static_cast<int>(i));
        }
    }
    return found;
}

std::vector<int> selectByInstitution(const std::vector<Participant>& list, const std::string& institution) {
    std::vector<int> selected;
    const std::string wanted = utf8ToLower(trim(institution));
    for (std::size_t i = 0; i < list.size(); ++i) {
        if (utf8ToLower(trim(list[i].institution)) == wanted) selected.push_back(static_cast<int>(i));
    }
    return selected;
}

std::vector<std::string> listInstitutions(const std::vector<Participant>& list) {
    std::vector<std::string> names;
    for (const Participant& participant : list) {
        const std::string name = trim(participant.institution);
        if (name.empty()) continue;
        bool known = false;
        for (const std::string& existing : names) {
            if (utf8ToLower(existing) == utf8ToLower(name)) { known = true; break; }
        }
        if (!known) names.push_back(name);
    }
    return names;
}

int countSolvedAtLeast(const std::vector<Participant>& list, int minSolved) {
    int count = 0;
    for (const Participant& participant : list) {
        if (solvedCount(participant) >= minSolved) ++count;
    }
    return count;
}

// Поиск лучшего результата: первый элемент считаем лучшим и сравниваем с ним остальные.
int findBestIndex(const std::vector<Participant>& list) {
    if (list.empty()) return -1;
    int best = 0;
    for (std::size_t i = 1; i < list.size(); ++i) {
        if (ranksHigher(list[i], list[best])) best = static_cast<int>(i);
    }
    return best;
}

std::vector<int> solvedByTask(const std::vector<Participant>& list) {
    std::vector<int> counts(TASK_COUNT, 0);
    for (const Participant& participant : list) {
        for (int task = 0; task < TASK_COUNT; ++task) {
            if (isSolved(participant.tasks[task])) ++counts[task];
        }
    }
    return counts;
}

std::vector<Standing> buildStandings(const std::vector<Participant>& list) {
    std::vector<Standing> table;
    for (std::size_t i = 0; i < list.size(); ++i) {
        table.push_back({static_cast<int>(i), 0, solvedCount(list[i]), penaltyMinutes(list[i])});
    }
    // при равных результатах сохраняем порядок по регистрационному номеру
    std::stable_sort(table.begin(), table.end(), [&list](const Standing& a, const Standing& b) {
        if (a.solved != b.solved) return a.solved > b.solved;
        if (a.penalty != b.penalty) return a.penalty < b.penalty;
        return list[a.index].id < list[b.index].id;
    });
    for (std::size_t pos = 0; pos < table.size(); ++pos) {
        const bool sameAsPrevious = pos > 0 && table[pos].solved == table[pos - 1].solved &&
                                    table[pos].penalty == table[pos - 1].penalty;
        table[pos].place = sameAsPrevious ? table[pos - 1].place : static_cast<int>(pos) + 1;
    }
    return table;
}

int nextFreeId(const std::vector<Participant>& list) {
    int maxId = ID_MIN - 1;
    for (const Participant& participant : list) maxId = std::max(maxId, participant.id);
    if (maxId < ID_MAX) return maxId + 1;
    for (int id = ID_MIN; id <= ID_MAX; ++id) {
        if (findById(list, id) == -1) return id;
    }
    return -1;   // все номера заняты
}

LoadResult loadFromFile(const std::string& path, std::vector<Participant>& list) {
    LoadResult result;
    // Путь хранится в UTF-8; u8path нужен, чтобы в Windows открывались файлы с русскими и казахскими буквами в пути.
    std::ifstream file(std::filesystem::u8path(path), std::ios::binary);
    if (!file) return result;
    result.opened = true;
    std::vector<Participant> loaded;
    std::string line;
    int lineNumber = 0;
    while (std::getline(file, line)) {
        ++lineNumber;
        if (lineNumber == 1 && line.compare(0, 3, "\xEF\xBB\xBF") == 0) line.erase(0, 3);   // метка BOM
        line = trim(line);
        if (line.empty() || line[0] == '#') continue;                                       // пустые строки и комментарии
        Participant participant;
        if (!parseRecord(line, participant) || !validateParticipant(participant, loaded, -1).empty()) {
            result.badLines.push_back(lineNumber);
            continue;
        }
        loaded.push_back(participant);
    }
    list = loaded;
    result.loaded = static_cast<int>(loaded.size());
    return result;
}

bool saveToFile(const std::string& path, const std::vector<Participant>& list) {
    std::ofstream file(std::filesystem::u8path(path), std::ios::binary);
    if (!file) return false;
    file << "# номер;фамилия;имя;учебное заведение;A мин;A попыток;B мин;B попыток;"
            "C мин;C попыток;D мин;D попыток;E мин;E попыток\n";
    for (const Participant& participant : list) {
        file << participant.id << FIELD_SEPARATOR << participant.surname << FIELD_SEPARATOR << participant.name
             << FIELD_SEPARATOR << participant.institution;
        for (int task = 0; task < TASK_COUNT; ++task) {
            file << FIELD_SEPARATOR << participant.tasks[task].acceptedMinute << FIELD_SEPARATOR
                 << participant.tasks[task].wrongAttempts;
        }
        file << '\n';
    }
    return static_cast<bool>(file);
}
