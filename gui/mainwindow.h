// Главное окно оконной версии. Вся обработка данных - функции из tournament.h,
// те же, что использует консольная версия и проверяют тесты.
#pragma once

#include <QMainWindow>

#include <string>
#include <vector>

#include "../lang.h"
#include "../tournament.h"

class QButtonGroup;
class QFrame;
class QHBoxLayout;
class QLabel;
class QLineEdit;
class QPushButton;
class QSpinBox;
class QStackedWidget;
class QTableWidget;
class GlitchLabel;
class NeonButton;
class ParticipantCard;
class TaskBars;

class MainWindow : public QMainWindow {
public:
    explicit MainWindow(const QString& path, QWidget* parent = nullptr);

protected:
    void closeEvent(QCloseEvent* event) override;

private:
    QWidget* buildHeader();
    QWidget* buildBoardPage();
    QWidget* buildPeoplePage();
    QWidget* buildTasksPage();
    QWidget* buildAside();
    QWidget* buildFooter();
    QTableWidget* makeTable(int columns);

    void retranslate();
    void refreshAll();
    void refreshBoard();
    void refreshPeople();
    void refreshTasks();
    void refreshCard();
    void refreshJournal();
    void refreshFooter();
    void rebuildChips();

    void loadFile(const QString& path);
    bool saveFile();
    void openFile();
    void addParticipant();
    void editSelected();
    void deleteSelected();
    void findByNumber();
    void setLanguage(Lang lang);
    void selectParticipant(int index);
    void showTab(int tab);
    void showHelp();
    void markDirty(const QString& action);
    int ask(const QString& text, bool withCancel);   // 1 - да, 0 - нет, -1 - отмена

    std::vector<Participant> list_;
    QString path_;
    LoadResult load_;
    bool dirty_ = false;
    int selected_ = -1;              // индекс выбранного участника в list_
    std::string institution_;        // фильтр по учебному заведению ("" - все)
    QString lastAction_;

    // шапка
    GlitchLabel* title_;
    QLabel* subtitle_;
    QLabel* status_;
    QPushButton* ruButton_;
    QPushButton* kzButton_;
    QPushButton* openButton_;
    QPushButton* saveButton_;
    QPushButton* helpButton_;
    NeonButton* addButton_;
    QPushButton* tabs_[3];
    QStackedWidget* pages_;
    QLabel* hint_;

    // табло
    QLineEdit* search_;
    QLabel* filterLabel_;
    QLabel* foundLabel_;
    QHBoxLayout* chipsLayout_;
    QButtonGroup* chips_;
    QTableWidget* board_;
    QLabel* legendTitle_;
    QLabel* legendTexts_[4];

    // участники
    QLineEdit* idSearch_;
    QPushButton* findButton_;
    QLabel* findMessage_;
    QPushButton* peopleEdit_;
    QPushButton* peopleRemove_;
    QTableWidget* people_;

    // задачи
    TaskBars* taskDetails_;
    QLabel* countTitle_;
    QSpinBox* countK_;
    QLabel* countValue_;
    QLabel* countOf_;
    QLabel* countUnit_;
    QLabel* countNames_;

    // правая панель
    ParticipantCard* card_;
    QPushButton* editButton_;
    QPushButton* removeButton_;
    TaskBars* bars_;
    QLabel* journalTitle_;
    QLabel* journal_;

    // нижняя строка
    QLabel* fileLabel_;
    QLabel* recordsLabel_;
    QLabel* formulaLabel_;
};
