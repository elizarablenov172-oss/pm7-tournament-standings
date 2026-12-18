// Свои элементы окна, которые рисуются кодом: фон, заголовок со «сбоем», неоновая кнопка,
// карточка участника, полосы решаемости задач и ячейки таблицы.
#pragma once

#include <QPushButton>
#include <QStyledItemDelegate>
#include <QWidget>

#include <vector>

// Фон окна: тёмный, с сеткой и полосами.
class Backdrop : public QWidget {
public:
    using QWidget::QWidget;
protected:
    void paintEvent(QPaintEvent* event) override;
};

// Заголовок с розово-голубым сдвигом букв.
class GlitchLabel : public QWidget {
public:
    explicit GlitchLabel(QWidget* parent = nullptr);
    void setText(const QString& text);
    QSize sizeHint() const override;
protected:
    void paintEvent(QPaintEvent* event) override;
private:
    QString text_;
};

// Главная кнопка: градиент со срезанными углами и свечением.
class NeonButton : public QPushButton {
public:
    explicit NeonButton(QWidget* parent = nullptr);
    QSize sizeHint() const override;
protected:
    void paintEvent(QPaintEvent* event) override;
};

// Мигающий курсор в строке поиска.
class BlinkCursor : public QWidget {
public:
    explicit BlinkCursor(QWidget* parent = nullptr);
protected:
    void paintEvent(QPaintEvent* event) override;
private:
    bool visible_ = true;
};

// Данные карточки участника.
struct CardData {
    bool empty = true;
    bool winner = false;
    QString caption;       // «ПОБЕДИТЕЛЬ ТУРА // ID 1004»
    QString initials;
    QString surname;
    QString name;
    QString institution;
    bool institutionMissing = false;
    int solved = 0;
    int taskCount = 0;
    int penalty = 0;
    QString solvedCaption;
    QString penaltyCaption;
    QString formula;       // «Σ = 7 + 28 + 64 + 131 = 230»
    QString emptyTitle;
    QString emptyHint;
};

class ParticipantCard : public QWidget {
public:
    explicit ParticipantCard(QWidget* parent = nullptr);
    void setData(const CardData& data);
protected:
    void paintEvent(QPaintEvent* event) override;
private:
    CardData data_;
};

// Одна строка статистики задачи.
struct TaskBarData {
    QChar letter;
    int solved = 0;
    QString note;          // подробная подпись (только на вкладке «Задачи»)
};

class TaskBars : public QWidget {
public:
    TaskBars(bool detailed, QWidget* parent = nullptr);
    void setData(const QString& title, const std::vector<TaskBarData>& rows, int total, const QString& percentText);
    QSize sizeHint() const override;
protected:
    void paintEvent(QPaintEvent* event) override;
private:
    bool detailed_;
    QString title_;
    QString percentText_;   // шаблон «решили %1 из %2 (%3%)»
    std::vector<TaskBarData> rows_;
    int total_ = 0;
};

// Роли данных ячейки таблицы.
enum CellRole {
    KindRole = Qt::UserRole + 1,   // вид ячейки (CellKind)
    ValueARole,                    // минута решения / место
    ValueBRole,                    // число неверных попыток
    AccentRole,                    // цвет акцента строки (места 1-3)
    SubRole,                       // подпись под именем (учебное заведение)
    SubColorRole,
    IndexRole                      // индекс участника в наборе
};

enum CellKind { KindPlace = 1, KindName, KindTask, KindNumber, KindText, KindMono };

class CellDelegate : public QStyledItemDelegate {
public:
    using QStyledItemDelegate::QStyledItemDelegate;
    void paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const override;
};
