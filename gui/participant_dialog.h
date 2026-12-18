// Окно добавления и изменения участника. Запись проверяется при каждом изменении поля
// той же функцией validateParticipant, что и в консольной версии; пока есть ошибки,
// кнопка «Сохранить» недоступна.
#pragma once

#include <QDialog>

#include <functional>
#include <vector>

#include "../tournament.h"

class QFrame;
class QLabel;
class QLineEdit;
class QPushButton;
class GlitchLabel;
class NeonButton;

class ParticipantDialog : public QDialog {
public:
    // editIndex - индекс изменяемой записи в all, -1 - новая запись.
    // onLanguage вызывается, когда язык переключили прямо в этом окне.
    ParticipantDialog(const std::vector<Participant>& all, int editIndex, std::function<void()> onLanguage,
                      QWidget* parent = nullptr);
    Participant participant() const;

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    void retranslate();
    void revalidate();
    Participant collect() const;
    QLabel* caption(QWidget* parent);

    const std::vector<Participant>& all_;
    int editIndex_;
    std::function<void()> onLanguage_;

    QLabel* captionLabel_;
    GlitchLabel* title_;
    QPushButton* ruButton_;
    QPushButton* kzButton_;
    QLabel* idLabel_;
    QLabel* idHint_;
    QLabel* surnameLabel_;
    QLabel* surnameHint_;
    QLabel* nameLabel_;
    QLabel* institutionLabel_;
    QLineEdit* id_;
    QLineEdit* surname_;
    QLineEdit* name_;
    QLineEdit* institution_;
    QLabel* taskHeader_;
    QLabel* minuteHeader_;
    QLabel* wrongHeader_;
    QLabel* resultHeader_;
    QLineEdit* minutes_[TASK_COUNT];
    QLineEdit* wrongs_[TASK_COUNT];
    QLabel* letters_[TASK_COUNT];
    QLabel* results_[TASK_COUNT];
    QFrame* errorBox_;
    QLabel* errorTitle_;
    QLabel* errorList_;
    QLabel* penaltyTitle_;
    QLabel* penaltyValue_;
    QPushButton* cancel_;
    NeonButton* save_;
    int freeId_;
};
