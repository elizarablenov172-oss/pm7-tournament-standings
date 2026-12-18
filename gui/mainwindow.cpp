#include "mainwindow.h"

#include <QAbstractButton>
#include <QButtonGroup>
#include <QCloseEvent>
#include <QDialog>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QShortcut>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QStackedWidget>
#include <QTableWidget>
#include <QVBoxLayout>

#include <algorithm>

#include "../textutil.h"
#include "gui_text.h"
#include "neon.h"
#include "participant_dialog.h"
#include "widgets.h"

using namespace neon;

namespace {

constexpr int WINDOW_WIDTH = 1280;
constexpr int WINDOW_HEIGHT = 800;
constexpr int MIN_WIDTH = 1180;
constexpr int MIN_HEIGHT = 720;
constexpr int ASIDE_WIDTH = 330;
constexpr int ROW_HEIGHT = 36;
constexpr int HELP_WIDTH = 640;           // ширина текста справки
constexpr int DEFAULT_K = 3;              // начальное K на вкладке «Задачи»
constexpr int JOURNAL_LIMIT = 2;          // сколько однотипных фактов показывать в журнале
constexpr int COL_PLACE = 0;
constexpr int COL_NAME = 1;
constexpr int COL_FIRST_TASK = 2;
constexpr int COL_SOLVED = COL_FIRST_TASK + TASK_COUNT;
constexpr int COL_PENALTY = COL_SOLVED + 1;
constexpr int BOARD_COLUMNS = COL_PENALTY + 1;
constexpr int PEOPLE_COLUMNS = 6;

QString qs(const std::string& text) {
    return QString::fromStdString(text);
}

QString css(const QColor& color) {
    return QString("color:%1;").arg(color.name(QColor::HexRgb));
}

int percentOf(int count, int total) {
    return total > 0 ? (count * 100 + total / 2) / total : 0;
}

QColor placeAccent(int place) {
    if (place == 1) return kPink;
    if (place == 2) return kCyan;
    if (place == 3) return kVioletSoft;
    return {};
}

QString placeText(int place) {
    return QString("%1").arg(place, 2, 10, QChar('0'));
}

// Расчёт штрафа с подстановкой чисел: «Σ = 12 + (35 + 20×1) + 78 = 145».
QString penaltyFormula(const Participant& p) {
    QStringList parts;
    for (const TaskResult& result : p.tasks) {
        if (!isSolved(result)) continue;
        if (result.wrongAttempts == 0) {
            parts << QString::number(result.acceptedMinute);
        } else {
            parts << QString::fromUtf8("(%1 + %2×%3)")
                         .arg(result.acceptedMinute)
                         .arg(PENALTY_PER_WRONG)
                         .arg(result.wrongAttempts);
        }
    }
    const QString total = QString::number(penaltyMinutes(p));
    const QString sum = parts.isEmpty() ? QString("0") : parts.join(" + ");
    if (sum == total) return QString::fromUtf8("Σ = %1").arg(total);   // одна задача без штрафных попыток
    return QString::fromUtf8("Σ = %1 = %2").arg(sum, total);
}

// Расшифровка ячейки задачи словами - для всплывающей подсказки.
QString taskTip(int task, const TaskResult& result) {
    const QChar letter(taskLetter(task));
    if (isSolved(result) && result.wrongAttempts == 0) return T(gt::TIP_OK).arg(letter).arg(result.acceptedMinute);
    if (isSolved(result)) {
        return T(gt::TIP_PLUS)
            .arg(letter)
            .arg(result.acceptedMinute)
            .arg(result.wrongAttempts)
            .arg(result.acceptedMinute + PENALTY_PER_WRONG * result.wrongAttempts);
    }
    if (result.wrongAttempts > 0) return T(gt::TIP_NO).arg(letter).arg(result.wrongAttempts);
    return T(gt::TIP_NONE).arg(letter);
}

QTableWidgetItem* cell(CellKind kind, const QString& text = QString()) {
    auto* item = new QTableWidgetItem(text);
    item->setData(KindRole, kind);
    return item;
}

QLabel* monoLabel(QWidget* parent, int size, const QColor& color, qreal spacing = 0) {
    auto* label = new QLabel(parent);
    label->setFont(monoFont(size, false, spacing));
    label->setStyleSheet(css(color));
    return label;
}

}  // namespace

MainWindow::MainWindow(const QString& path, QWidget* parent) : QMainWindow(parent) {
    setWindowIcon(appIcon());
    resize(WINDOW_WIDTH, WINDOW_HEIGHT);
    setMinimumSize(MIN_WIDTH, MIN_HEIGHT);
    setAttribute(Qt::WA_AlwaysShowToolTips);   // расшифровка ячеек видна, даже если окно не в фокусе

    auto* central = new Backdrop(this);
    auto* root = new QVBoxLayout(central);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);
    root->addWidget(buildHeader());

    auto* body = new QHBoxLayout;
    body->setContentsMargins(24, 10, 24, 10);
    body->setSpacing(20);

    auto* left = new QVBoxLayout;
    left->setSpacing(10);
    auto* tabRow = new QHBoxLayout;
    tabRow->setSpacing(22);
    auto* tabGroup = new QButtonGroup(this);
    for (int i = 0; i < 3; ++i) {
        tabs_[i] = new QPushButton(central);
        tabs_[i]->setObjectName("tab");
        tabs_[i]->setCheckable(true);
        tabs_[i]->setFont(displayFont(13, QFont::ExtraBold, 2));
        tabs_[i]->setCursor(Qt::PointingHandCursor);
        tabGroup->addButton(tabs_[i], i);
        tabRow->addWidget(tabs_[i]);
        connect(tabs_[i], &QPushButton::clicked, this, [this, i] { showTab(i); });
    }
    tabRow->addStretch();
    auto* searchBox = new QFrame(central);
    searchBox->setObjectName("searchBox");
    searchBox->setFixedSize(250, 36);
    auto* searchLayout = new QHBoxLayout(searchBox);
    searchLayout->setContentsMargins(10, 0, 10, 0);
    searchLayout->setSpacing(8);
    auto* prompt = monoLabel(searchBox, 13, kPink);
    prompt->setText(">");
    search_ = new QLineEdit(searchBox);
    search_->setObjectName("search");
    search_->setFont(monoFont(12));
    search_->setClearButtonEnabled(true);
    searchLayout->addWidget(prompt);
    searchLayout->addWidget(search_, 1);
    searchLayout->addWidget(new BlinkCursor(searchBox));
    tabRow->addWidget(searchBox, 0, Qt::AlignBottom);
    left->addLayout(tabRow);
    auto* tabLine = new QFrame(central);
    tabLine->setObjectName("tabLine");
    tabLine->setFixedHeight(1);
    left->addWidget(tabLine);
    auto* hintBox = new QFrame(central);
    hintBox->setObjectName("hint");
    auto* hintLayout = new QHBoxLayout(hintBox);
    hintLayout->setContentsMargins(12, 7, 12, 7);
    hintLayout->setSpacing(10);
    auto* hintIcon = new QLabel("i", hintBox);
    hintIcon->setObjectName("hintIcon");
    hintIcon->setAlignment(Qt::AlignCenter);
    hintIcon->setFont(bodyFont(11, QFont::Bold));
    hint_ = new QLabel(hintBox);
    hint_->setFont(bodyFont(12));
    hint_->setStyleSheet(css(kSoft));
    hint_->setWordWrap(true);
    hint_->setTextFormat(Qt::RichText);
    hintLayout->addWidget(hintIcon, 0, Qt::AlignTop);
    hintLayout->addWidget(hint_, 1);
    left->addWidget(hintBox);

    pages_ = new QStackedWidget(central);
    pages_->addWidget(buildBoardPage());
    pages_->addWidget(buildPeoplePage());
    pages_->addWidget(buildTasksPage());
    left->addWidget(pages_, 1);
    connect(pages_, &QStackedWidget::currentChanged, this, [this, searchBox](int page) {
        searchBox->setVisible(page == 0);
        const Text* hints[3] = {&gt::HINT_BOARD, &gt::HINT_PEOPLE, &gt::HINT_TASKS};
        hint_->setText(T(*hints[page]));
    });

    body->addLayout(left, 1);
    body->addWidget(buildAside());
    root->addLayout(body, 1);
    root->addWidget(buildFooter());
    setCentralWidget(central);

    connect(search_, &QLineEdit::textChanged, this, [this] { refreshBoard(); });

    auto shortcut = [this](const QKeySequence& keys, auto action) {
        auto* item = new QShortcut(keys, this);
        connect(item, &QShortcut::activated, this, action);
    };
    shortcut(QKeySequence::Open, [this] { openFile(); });
    shortcut(QKeySequence::Save, [this] { saveFile(); });
    shortcut(QKeySequence::New, [this] { addParticipant(); });
    shortcut(QKeySequence::Find, [this] {
        showTab(0);
        search_->setFocus();
        search_->selectAll();
    });
    shortcut(QKeySequence(Qt::Key_Delete), [this] { deleteSelected(); });
    shortcut(QKeySequence(Qt::Key_F1), [this] { showHelp(); });
    shortcut(QKeySequence(Qt::CTRL | Qt::Key_L), [this] {
        setLanguage(currentLang() == Lang::Ru ? Lang::Kz : Lang::Ru);
    });

    showTab(0);
    loadFile(path);
}

// ---------- построение окна ----------

QWidget* MainWindow::buildHeader() {
    auto* header = new QFrame(this);
    header->setObjectName("header");
    header->setFixedHeight(68);
    auto* layout = new QHBoxLayout(header);
    layout->setContentsMargins(24, 0, 24, 0);
    layout->setSpacing(14);

    auto* logo = new QLabel(header);
    logo->setPixmap(appIcon().pixmap(36, 36));
    layout->addWidget(logo);

    auto* titles = new QVBoxLayout;
    titles->setSpacing(0);
    titles->addStretch();
    title_ = new GlitchLabel(header);
    subtitle_ = monoLabel(header, 10, kMuted, 2);
    titles->addWidget(title_);
    titles->addWidget(subtitle_);
    titles->addStretch();
    layout->addLayout(titles);

    auto* chip = new QFrame(header);
    chip->setObjectName("statusChip");
    auto* chipLayout = new QHBoxLayout(chip);
    chipLayout->setContentsMargins(10, 4, 10, 4);
    status_ = monoLabel(chip, 11, kGreen);
    chipLayout->addWidget(status_);
    layout->addSpacing(6);
    layout->addWidget(chip, 0, Qt::AlignVCenter);
    layout->addStretch();

    auto* langBox = new QFrame(header);
    langBox->setObjectName("langBox");
    auto* langLayout = new QHBoxLayout(langBox);
    langLayout->setContentsMargins(0, 0, 0, 0);
    langLayout->setSpacing(0);
    ruButton_ = new QPushButton("RU", langBox);
    kzButton_ = new QPushButton(QString::fromUtf8("ҚАЗ"), langBox);
    for (QPushButton* button : {ruButton_, kzButton_}) {
        button->setObjectName("lang");
        button->setCheckable(true);
        button->setAutoExclusive(true);
        button->setFont(displayFont(12, QFont::ExtraBold));
        button->setCursor(Qt::PointingHandCursor);
        langLayout->addWidget(button);
    }
    connect(ruButton_, &QPushButton::clicked, this, [this] { setLanguage(Lang::Ru); });
    connect(kzButton_, &QPushButton::clicked, this, [this] { setLanguage(Lang::Kz); });
    layout->addWidget(langBox, 0, Qt::AlignVCenter);

    openButton_ = new QPushButton(header);
    saveButton_ = new QPushButton(header);
    openButton_->setIcon(makeIcon("folder", kSoft));
    saveButton_->setIcon(makeIcon("save", kSoft));
    for (QPushButton* button : {openButton_, saveButton_}) {
        button->setObjectName("iconText");
        button->setIconSize(QSize(18, 18));
        button->setFont(bodyFont(12, QFont::DemiBold));
        button->setCursor(Qt::PointingHandCursor);
        layout->addWidget(button, 0, Qt::AlignVCenter);
    }
    connect(openButton_, &QPushButton::clicked, this, [this] { openFile(); });
    connect(saveButton_, &QPushButton::clicked, this, [this] { saveFile(); });
    helpButton_ = new QPushButton("?", header);
    helpButton_->setObjectName("icon");
    helpButton_->setFont(displayFont(15, QFont::ExtraBold));
    helpButton_->setCursor(Qt::PointingHandCursor);
    connect(helpButton_, &QPushButton::clicked, this, [this] { showHelp(); });

    addButton_ = new NeonButton(header);
    connect(addButton_, &QPushButton::clicked, this, [this] { addParticipant(); });
    layout->addWidget(addButton_, 0, Qt::AlignVCenter);
    layout->addWidget(helpButton_, 0, Qt::AlignVCenter);
    return header;
}

QTableWidget* MainWindow::makeTable(int columns) {
    auto* table = new QTableWidget(0, columns, this);
    table->setItemDelegate(new CellDelegate(table));
    table->setShowGrid(false);
    table->verticalHeader()->hide();
    table->verticalHeader()->setDefaultSectionSize(ROW_HEIGHT);
    table->horizontalHeader()->setFont(monoFont(10, false, 2));
    table->horizontalHeader()->setFixedHeight(24);
    table->horizontalHeader()->setHighlightSections(false);
    table->horizontalHeader()->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setFrameShape(QFrame::NoFrame);
    table->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    table->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    table->setWordWrap(false);
    table->viewport()->setAutoFillBackground(false);
    for (int column = 0; column < columns; ++column) {
        table->setHorizontalHeaderItem(column, new QTableWidgetItem);
    }
    connect(table, &QTableWidget::itemSelectionChanged, this, [this, table] {
        const QList<QTableWidgetItem*> items = table->selectedItems();
        if (items.isEmpty()) return;
        const QTableWidgetItem* first = table->item(items.first()->row(), 0);
        if (first != nullptr) selectParticipant(first->data(IndexRole).toInt());
    });
    connect(table, &QTableWidget::itemActivated, this, [this] { editSelected(); });
    return table;
}

QWidget* MainWindow::buildBoardPage() {
    auto* page = new QWidget(this);
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 10, 0, 0);
    layout->setSpacing(6);

    auto* filterRow = new QHBoxLayout;
    filterRow->setSpacing(6);
    filterLabel_ = monoLabel(page, 10, kDim, 2);
    filterRow->addWidget(filterLabel_);
    filterRow->addSpacing(4);
    chipsLayout_ = new QHBoxLayout;
    chipsLayout_->setSpacing(6);
    filterRow->addLayout(chipsLayout_);
    filterRow->addStretch();
    foundLabel_ = monoLabel(page, 11, kCyan);
    filterRow->addWidget(foundLabel_);
    layout->addLayout(filterRow);

    auto* legendRow = new QHBoxLayout;
    legendRow->setSpacing(6);
    legendTitle_ = monoLabel(page, 10, kDim, 2);
    legendTitle_->setMinimumWidth(0);
    legendRow->addWidget(legendTitle_);
    legendRow->addSpacing(4);
    const char* samples[4] = {"15", "35<sup>+1</sup>", "×2", "·"};
    const char* names[4] = {"legendOk", "legendOk", "legendNo", "legendNone"};
    for (int i = 0; i < 4; ++i) {
        auto* sample = new QLabel(QString::fromUtf8(samples[i]), page);
        sample->setObjectName(names[i]);
        sample->setFont(monoFont(10, true));
        legendTexts_[i] = new QLabel(page);
        legendTexts_[i]->setFont(bodyFont(12));
        legendTexts_[i]->setStyleSheet(css(kSoft));
        legendRow->addWidget(sample);
        legendRow->addWidget(legendTexts_[i]);
        legendRow->addSpacing(10);
    }
    legendRow->addStretch();
    layout->addLayout(legendRow);
    chips_ = new QButtonGroup(this);
    chips_->setExclusive(true);

    board_ = makeTable(BOARD_COLUMNS);
    QHeaderView* header = board_->horizontalHeader();
    header->setSectionResizeMode(QHeaderView::Fixed);
    header->setSectionResizeMode(COL_NAME, QHeaderView::Stretch);
    board_->setColumnWidth(COL_PLACE, 56);
    for (int task = 0; task < TASK_COUNT; ++task) {
        board_->setColumnWidth(COL_FIRST_TASK + task, 74);
        board_->horizontalHeaderItem(COL_FIRST_TASK + task)->setText(QString(QChar(taskLetter(task))));
        board_->horizontalHeaderItem(COL_FIRST_TASK + task)->setTextAlignment(Qt::AlignCenter);
    }
    board_->setColumnWidth(COL_SOLVED, 78);
    board_->setColumnWidth(COL_PENALTY, 124);
    board_->horizontalHeaderItem(COL_SOLVED)->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
    board_->horizontalHeaderItem(COL_PENALTY)->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
    layout->addWidget(board_, 1);
    return page;
}

QWidget* MainWindow::buildPeoplePage() {
    auto* page = new QWidget(this);
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 10, 0, 0);
    layout->setSpacing(8);

    auto* row = new QHBoxLayout;
    row->setSpacing(8);
    idSearch_ = new QLineEdit(page);
    idSearch_->setFont(monoFont(13, true));
    idSearch_->setFixedWidth(130);
    findButton_ = new QPushButton(page);
    findButton_->setFont(displayFont(12, QFont::ExtraBold, 1.2));
    findMessage_ = monoLabel(page, 11, kPinkSoft);
    peopleEdit_ = new QPushButton(page);
    peopleRemove_ = new QPushButton(page);
    peopleRemove_->setObjectName("danger");
    for (QPushButton* button : {peopleEdit_, peopleRemove_}) button->setFont(displayFont(12, QFont::ExtraBold, 1.2));
    row->addWidget(idSearch_);
    row->addWidget(findButton_);
    row->addWidget(findMessage_);
    row->addStretch();
    row->addWidget(peopleEdit_);
    row->addWidget(peopleRemove_);
    layout->addLayout(row);
    connect(findButton_, &QPushButton::clicked, this, [this] { findByNumber(); });
    connect(idSearch_, &QLineEdit::returnPressed, this, [this] { findByNumber(); });
    connect(peopleEdit_, &QPushButton::clicked, this, [this] { editSelected(); });
    connect(peopleRemove_, &QPushButton::clicked, this, [this] { deleteSelected(); });

    people_ = makeTable(PEOPLE_COLUMNS);
    QHeaderView* header = people_->horizontalHeader();
    header->setSectionResizeMode(QHeaderView::Fixed);
    header->setSectionResizeMode(3, QHeaderView::Stretch);
    people_->setColumnWidth(0, 78);
    people_->setColumnWidth(1, 190);
    people_->setColumnWidth(2, 150);
    people_->setColumnWidth(4, 78);
    people_->setColumnWidth(5, 124);
    people_->horizontalHeaderItem(4)->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
    people_->horizontalHeaderItem(5)->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
    layout->addWidget(people_, 1);
    return page;
}

QWidget* MainWindow::buildTasksPage() {
    auto* page = new QWidget(this);
    auto* layout = new QHBoxLayout(page);
    layout->setContentsMargins(0, 14, 0, 0);
    layout->setSpacing(16);

    auto* detailsPanel = new QFrame(page);
    detailsPanel->setObjectName("panel");
    auto* detailsLayout = new QVBoxLayout(detailsPanel);
    detailsLayout->setContentsMargins(20, 16, 20, 16);
    taskDetails_ = new TaskBars(true, detailsPanel);
    detailsLayout->addWidget(taskDetails_);
    detailsLayout->addStretch();
    layout->addWidget(detailsPanel, 1);

    auto* countPanel = new QFrame(page);
    countPanel->setObjectName("panel");
    countPanel->setFixedWidth(320);
    auto* countLayout = new QVBoxLayout(countPanel);
    countLayout->setContentsMargins(20, 16, 20, 16);
    countLayout->setSpacing(10);
    countTitle_ = monoLabel(countPanel, 10, kDim, 2);
    countTitle_->setWordWrap(true);
    auto* kRow = new QHBoxLayout;
    countK_ = new QSpinBox(countPanel);
    countK_->setRange(0, TASK_COUNT);
    countK_->setValue(DEFAULT_K);
    countK_->setFont(monoFont(18, true));
    countK_->setButtonSymbols(QAbstractSpinBox::NoButtons);
    countK_->setAlignment(Qt::AlignCenter);
    countK_->setFixedWidth(64);
    auto* minus = new QPushButton(QString::fromUtf8("−"), countPanel);
    auto* plus = new QPushButton("+", countPanel);
    for (QPushButton* button : {minus, plus}) {
        button->setObjectName("icon");
        button->setFont(monoFont(18, true));
        button->setCursor(Qt::PointingHandCursor);
    }
    connect(minus, &QPushButton::clicked, countK_, &QSpinBox::stepDown);
    connect(plus, &QPushButton::clicked, countK_, &QSpinBox::stepUp);
    kRow->setSpacing(8);
    countUnit_ = new QLabel(countPanel);
    countUnit_->setFont(displayFont(16, QFont::ExtraBold));
    countUnit_->setStyleSheet(css(kText));
    kRow->addWidget(minus);
    kRow->addWidget(countK_);
    kRow->addWidget(plus);
    kRow->addSpacing(4);
    kRow->addWidget(countUnit_);
    kRow->addStretch();
    countValue_ = new QLabel(countPanel);
    countValue_->setFont(displayFont(56, QFont::Black));
    countValue_->setStyleSheet(css(kPink));
    countOf_ = monoLabel(countPanel, 12, kSoft);
    countNames_ = new QLabel(countPanel);
    countNames_->setFont(bodyFont(13, QFont::Medium));
    countNames_->setStyleSheet(css(kText));
    countNames_->setWordWrap(true);
    countNames_->setAlignment(Qt::AlignLeft | Qt::AlignTop);
    countLayout->addWidget(countTitle_);
    countLayout->addLayout(kRow);
    countLayout->addWidget(countValue_);
    countLayout->addWidget(countOf_);
    countLayout->addWidget(countNames_, 1);
    layout->addWidget(countPanel);
    connect(countK_, &QSpinBox::valueChanged, this, [this] { refreshTasks(); });
    return page;
}

QWidget* MainWindow::buildAside() {
    auto* aside = new QWidget(this);
    aside->setFixedWidth(ASIDE_WIDTH);
    auto* layout = new QVBoxLayout(aside);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(10);

    card_ = new ParticipantCard(aside);
    layout->addWidget(card_);
    auto* buttons = new QHBoxLayout;
    buttons->setContentsMargins(5, 0, 5, 0);
    buttons->setSpacing(10);
    editButton_ = new QPushButton(aside);
    removeButton_ = new QPushButton(aside);
    removeButton_->setObjectName("danger");
    for (QPushButton* button : {editButton_, removeButton_}) {
        button->setFont(displayFont(12, QFont::ExtraBold, 1.2));
        button->setCursor(Qt::PointingHandCursor);
        buttons->addWidget(button);
    }
    connect(editButton_, &QPushButton::clicked, this, [this] { editSelected(); });
    connect(removeButton_, &QPushButton::clicked, this, [this] { deleteSelected(); });
    layout->addLayout(buttons);

    auto* barsPanel = new QFrame(aside);
    barsPanel->setObjectName("panel");
    auto* barsLayout = new QVBoxLayout(barsPanel);
    barsLayout->setContentsMargins(16, 12, 16, 8);
    bars_ = new TaskBars(false, barsPanel);
    barsLayout->addWidget(bars_);
    barsPanel->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    layout->addWidget(barsPanel);

    auto* terminal = new QFrame(aside);
    terminal->setObjectName("terminal");
    auto* terminalLayout = new QVBoxLayout(terminal);
    terminalLayout->setContentsMargins(16, 12, 16, 12);
    terminalLayout->setSpacing(6);
    journalTitle_ = monoLabel(terminal, 10, kDim, 2);
    journal_ = new QLabel(terminal);
    journal_->setFont(bodyFont(11));
    journal_->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Ignored);   // длинные итоги не сжимают карточку и полосы
    journal_->setStyleSheet(css(kSoft));
    journal_->setTextFormat(Qt::RichText);
    journal_->setWordWrap(true);
    journal_->setAlignment(Qt::AlignLeft | Qt::AlignTop);
    terminalLayout->addWidget(journalTitle_);
    terminalLayout->addWidget(journal_, 1);
    terminal->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Ignored);   // занимает остаток высоты, не больше
    layout->addWidget(terminal, 1);
    return aside;
}

QWidget* MainWindow::buildFooter() {
    auto* footer = new QFrame(this);
    footer->setObjectName("footer");
    footer->setFixedHeight(30);
    auto* layout = new QHBoxLayout(footer);
    layout->setContentsMargins(24, 0, 24, 0);
    layout->setSpacing(10);
    auto separator = [footer] {
        auto* label = monoLabel(footer, 11, kLine2);
        label->setText("|");
        return label;
    };
    fileLabel_ = monoLabel(footer, 11, kMuted);
    recordsLabel_ = monoLabel(footer, 11, kMuted);
    formulaLabel_ = monoLabel(footer, 11, kSoft);
    layout->addWidget(fileLabel_);
    layout->addWidget(separator());
    layout->addWidget(recordsLabel_);
    layout->addStretch();
    layout->addWidget(formulaLabel_);
    return footer;
}

// ---------- надписи и обновление ----------

void MainWindow::retranslate() {
    title_->setText(T(gt::TITLE));
    subtitle_->setText(T(gt::SUBTITLE));
    status_->setText(QString::fromUtf8("● ") + T(gt::STATUS).arg(CONTEST_MINUTES).arg(TASK_COUNT));
    ruButton_->setChecked(currentLang() == Lang::Ru);
    kzButton_->setChecked(currentLang() == Lang::Kz);
    openButton_->setText(T(gt::OPEN));
    saveButton_->setText(T(gt::SAVE_BTN));
    openButton_->setToolTip(T(gt::OPEN_TIP));
    saveButton_->setToolTip(T(gt::SAVE_TIP));
    helpButton_->setToolTip(T(gt::HELP_TIP));
    {
        const Text* hints[3] = {&gt::HINT_BOARD, &gt::HINT_PEOPLE, &gt::HINT_TASKS};
        hint_->setText(T(*hints[pages_->currentIndex()]));
    }
    legendTitle_->setText(T(gt::LEGEND));
    legendTexts_[0]->setText(T(gt::LEG_SOLVED));
    legendTexts_[1]->setText(T(gt::LEG_PLUS));
    legendTexts_[2]->setText(T(gt::LEG_NO));
    legendTexts_[3]->setText(T(gt::LEG_NONE));
    countUnit_->setText(T(gt::COUNT_UNIT));
    addButton_->setText(T(gt::ADD));
    addButton_->updateGeometry();
    tabs_[0]->setText(T(gt::TAB_BOARD));
    tabs_[1]->setText(T(gt::TAB_PEOPLE));
    tabs_[2]->setText(T(gt::TAB_TASKS));
    search_->setPlaceholderText(T(gt::SEARCH));
    filterLabel_->setText(T(gt::FILTER));

    board_->horizontalHeaderItem(COL_PLACE)->setText(T(gt::H_PLACE));
    board_->horizontalHeaderItem(COL_NAME)->setText(T(gt::H_PARTICIPANT));
    board_->horizontalHeaderItem(COL_SOLVED)->setText(T(gt::H_SOLVED));
    board_->horizontalHeaderItem(COL_PENALTY)->setText(T(gt::H_PENALTY));
    const Text* peopleHeaders[PEOPLE_COLUMNS] = {&gt::H_ID, &gt::H_SURNAME, &gt::H_NAME, &gt::H_INSTITUTION,
                                                 &gt::H_SOLVED, &gt::H_PENALTY};
    for (int column = 0; column < PEOPLE_COLUMNS; ++column) {
        people_->horizontalHeaderItem(column)->setText(T(*peopleHeaders[column]));
    }

    idSearch_->setPlaceholderText(T(gt::ID_PLACEHOLDER));
    findButton_->setText(T(gt::FIND));
    findMessage_->clear();
    peopleEdit_->setText(T(gt::EDIT));
    peopleRemove_->setText(T(gt::REMOVE));
    editButton_->setText(T(gt::EDIT));
    removeButton_->setText(T(gt::REMOVE));
    countTitle_->setText(T(gt::COUNT_TITLE));
    journalTitle_->setText(T(gt::JOURNAL));
    formulaLabel_->setText(T(gt::F_FORMULA));
    rebuildChips();
    refreshAll();
}

void MainWindow::refreshAll() {
    refreshCard();   // первым: выбирает участника (по умолчанию - лучшего), которого выделят таблицы
    refreshBoard();
    refreshPeople();
    refreshTasks();
    refreshJournal();
    refreshFooter();
}

void MainWindow::rebuildChips() {
    for (QAbstractButton* button : chips_->buttons()) {
        chips_->removeButton(button);
        delete button;
    }
    const std::vector<std::string> names = listInstitutions(list_);
    if (std::find(names.begin(), names.end(), institution_) == names.end()) institution_.clear();

    auto addChip = [this](const QString& text, const std::string& institution) {
        auto* chip = new QPushButton(text, board_->parentWidget());
        chip->setObjectName("chip");
        chip->setCheckable(true);
        chip->setFont(bodyFont(12, QFont::DemiBold));
        chip->setCursor(Qt::PointingHandCursor);
        chip->setChecked(institution == institution_);
        chips_->addButton(chip);
        chipsLayout_->addWidget(chip);
        connect(chip, &QPushButton::clicked, this, [this, institution] {
            institution_ = institution;
            refreshBoard();
        });
    };
    addChip(T(gt::ALL) + QString::fromUtf8(" · ") + QString::number(list_.size()), "");
    for (const std::string& name : names) {
        const int count = static_cast<int>(selectByInstitution(list_, name).size());
        addChip(qs(name) + QString::fromUtf8(" · ") + QString::number(count), name);
    }
}

void MainWindow::refreshBoard() {
    const std::vector<Standing> standings = buildStandings(list_);
    std::vector<bool> visible(list_.size(), true);
    bool filtering = false;
    const std::string fragment = trim(search_->text().toStdString());
    if (!fragment.empty()) {
        filtering = true;
        std::vector<bool> hit(list_.size(), false);
        for (int index : findBySurnameFragment(list_, fragment)) hit[static_cast<std::size_t>(index)] = true;
        for (std::size_t i = 0; i < list_.size(); ++i) visible[i] = visible[i] && hit[i];
    }
    if (!institution_.empty()) {
        filtering = true;
        std::vector<bool> hit(list_.size(), false);
        for (int index : selectByInstitution(list_, institution_)) hit[static_cast<std::size_t>(index)] = true;
        for (std::size_t i = 0; i < list_.size(); ++i) visible[i] = visible[i] && hit[i];
    }

    const QSignalBlocker blocker(board_);
    board_->clearSelection();
    board_->setRowCount(0);
    int selectedRow = -1;
    for (const Standing& standing : standings) {
        if (!visible[static_cast<std::size_t>(standing.index)]) continue;
        const Participant& p = list_[static_cast<std::size_t>(standing.index)];
        const int row = board_->rowCount();
        board_->insertRow(row);
        const QColor accent = placeAccent(standing.place);

        QTableWidgetItem* place = cell(KindPlace, placeText(standing.place));
        place->setData(IndexRole, standing.index);
        place->setToolTip(T(gt::TIP_PLACE).arg(standing.place));
        if (accent.isValid()) place->setData(AccentRole, accent);
        board_->setItem(row, COL_PLACE, place);

        QTableWidgetItem* name = cell(KindName, qs(p.surname + " " + p.name));
        const bool missing = trim(p.institution).empty();
        name->setData(SubRole, missing ? T(gt::NOT_SET) : qs(p.institution));
        if (missing) name->setData(SubColorRole, kAmber);
        board_->setItem(row, COL_NAME, name);

        for (int task = 0; task < TASK_COUNT; ++task) {
            QTableWidgetItem* item = cell(KindTask);
            item->setData(ValueARole, p.tasks[task].acceptedMinute);
            item->setData(ValueBRole, p.tasks[task].wrongAttempts);
            item->setToolTip(taskTip(task, p.tasks[task]));
            board_->setItem(row, COL_FIRST_TASK + task, item);
        }
        QTableWidgetItem* solved = cell(KindNumber, QString::number(standing.solved));
        QTableWidgetItem* penalty = cell(KindNumber, QString::number(standing.penalty));
        if (accent.isValid()) solved->setData(SubColorRole, accent);
        if (standing.solved == 0) {
            solved->setData(SubColorRole, kDim);
            penalty->setData(SubColorRole, kDim);
        }
        solved->setToolTip(T(gt::TIP_SOLVED).arg(standing.solved).arg(TASK_COUNT));
        penalty->setToolTip(T(gt::TIP_PENALTY).arg(penaltyFormula(p).mid(4)));
        board_->setItem(row, COL_SOLVED, solved);
        board_->setItem(row, COL_PENALTY, penalty);
        if (standing.index == selected_) selectedRow = row;
    }
    if (selectedRow >= 0) board_->selectRow(selectedRow);

    const int rows = board_->rowCount();
    if (!filtering) foundLabel_->clear();
    else foundLabel_->setText(rows > 0 ? T(gt::FOUND).arg(rows) : T(gt::NOTHING_FOUND));
    foundLabel_->setStyleSheet(css(rows > 0 ? kCyan : kPinkSoft));
    // область таблицы прозрачная: после удаления строк фон под ней нужно перерисовать целиком
    centralWidget()->update();
}

void MainWindow::refreshPeople() {
    std::vector<int> order(list_.size());
    for (std::size_t i = 0; i < list_.size(); ++i) order[i] = static_cast<int>(i);
    std::sort(order.begin(), order.end(), [this](int a, int b) {
        return list_[static_cast<std::size_t>(a)].id < list_[static_cast<std::size_t>(b)].id;
    });

    const QSignalBlocker blocker(people_);
    people_->clearSelection();
    people_->setRowCount(0);
    int selectedRow = -1;
    for (int index : order) {
        const Participant& p = list_[static_cast<std::size_t>(index)];
        const int row = people_->rowCount();
        people_->insertRow(row);
        QTableWidgetItem* id = cell(KindMono, QString::number(p.id));
        id->setData(IndexRole, index);
        people_->setItem(row, 0, id);
        people_->setItem(row, 1, cell(KindText, qs(p.surname)));
        people_->setItem(row, 2, cell(KindText, qs(p.name)));
        const bool missing = trim(p.institution).empty();
        QTableWidgetItem* institution = cell(KindText, missing ? T(gt::NOT_SET) : qs(p.institution));
        if (missing) institution->setData(SubColorRole, kAmber);
        people_->setItem(row, 3, institution);
        people_->setItem(row, 4, cell(KindNumber, QString::number(solvedCount(p))));
        people_->setItem(row, 5, cell(KindNumber, QString::number(penaltyMinutes(p))));
        if (index == selected_) selectedRow = row;
    }
    if (selectedRow >= 0) people_->selectRow(selectedRow);
}

void MainWindow::refreshTasks() {
    const std::vector<int> solved = solvedByTask(list_);
    const int total = static_cast<int>(list_.size());
    std::vector<TaskBarData> rows;
    for (int task = 0; task < TASK_COUNT; ++task) {
        TaskBarData row;
        row.letter = QChar(taskLetter(task));
        row.solved = task < static_cast<int>(solved.size()) ? solved[static_cast<std::size_t>(task)] : 0;
        int firstMinute = 0;
        QString firstWho;
        for (const Participant& p : list_) {
            const int minute = p.tasks[task].acceptedMinute;
            if (minute > 0 && (firstMinute == 0 || minute < firstMinute)) {
                firstMinute = minute;
                firstWho = qs(p.surname + " " + p.name);
            }
        }
        row.note = firstMinute > 0 ? T(gt::TASK_FIRST).arg(firstMinute).arg(firstWho) : T(gt::TASK_NOBODY);
        rows.push_back(row);
    }
    taskDetails_->setData(T(gt::BARS), rows, total, T(gt::TASK_SOLVED_BY));
    bars_->setData(T(gt::BARS), rows, total, T(gt::TASK_SOLVED_BY));

    const int k = countK_->value();
    const int count = countSolvedAtLeast(list_, k);
    countValue_->setText(QString::number(count));
    countOf_->setText(T(gt::COUNT_OF).arg(total).arg(percentOf(count, total)));
    QStringList names;
    for (const Standing& standing : buildStandings(list_)) {
        if (standing.solved >= k) names << qs(list_[static_cast<std::size_t>(standing.index)].surname);
    }
    countNames_->setText(names.join(QString::fromUtf8(" · ")));
}

void MainWindow::refreshCard() {
    CardData data;
    data.emptyTitle = T(gt::CARD_EMPTY);
    data.emptyHint = T(gt::CARD_EMPTY_HINT);
    const bool any = !list_.empty();
    editButton_->setEnabled(any);
    removeButton_->setEnabled(any);
    peopleEdit_->setEnabled(any);
    peopleRemove_->setEnabled(any);
    if (!any) {
        selected_ = -1;
        card_->setData(data);
        return;
    }
    if (selected_ < 0 || selected_ >= static_cast<int>(list_.size())) selected_ = findBestIndex(list_);
    int place = 0;
    for (const Standing& standing : buildStandings(list_)) {
        if (standing.index == selected_) place = standing.place;
    }
    const Participant& p = list_[static_cast<std::size_t>(selected_)];
    data.empty = false;
    data.winner = place == 1;
    data.caption = data.winner ? T(gt::CARD_WINNER).arg(p.id) : T(gt::CARD_PLACE).arg(place).arg(p.id);
    data.surname = qs(p.surname);
    data.name = qs(p.name);
    data.initials = data.surname.left(1).toUpper() + data.name.left(1).toUpper();
    data.institutionMissing = trim(p.institution).empty();
    data.institution = data.institutionMissing ? T(gt::NOT_SET) : qs(p.institution);
    data.solved = solvedCount(p);
    data.taskCount = TASK_COUNT;
    data.penalty = penaltyMinutes(p);
    data.solvedCaption = T(gt::CARD_SOLVED);
    data.penaltyCaption = T(gt::CARD_PENALTY);
    data.formula = penaltyFormula(p);
    card_->setData(data);
}

void MainWindow::refreshJournal() {
    QString html;
    auto line = [&html](const QString&, const QColor& color, const QString& text) {
        html += QString("<div style='margin-bottom:3px'><span style='color:%1'>●</span> %2</div>")
                    .arg(color.name(QColor::HexRgb), text.toHtmlEscaped());
    };
    auto who = [this](int index) { return qs(list_[static_cast<std::size_t>(index)].surname); };
    auto whoById = [this](int id) {
        for (const Participant& p : list_) {
            if (p.id == id) return qs(p.surname);
        }
        return QString::number(id);
    };
    if (!lastAction_.isEmpty()) line("ok", kGreen, lastAction_);
    if (!path_.isEmpty() && !load_.opened) line("!", kPink, T(gt::J_MISSING));
    else if (!load_.badLines.empty()) line("ok", kGreen, T(gt::J_LOADED).arg(load_.loaded));
    if (!load_.badLines.empty()) {
        QStringList numbers;
        for (int number : load_.badLines) numbers << QString::number(number);
        line("!", kPink, T(gt::J_BAD).arg(numbers.join(", ")));
    }

    const std::vector<Standing> standings = buildStandings(list_);
    int sharedShown = 0;
    for (std::size_t i = 0; i < standings.size() && sharedShown < JOURNAL_LIMIT; ++i) {
        std::size_t j = i;
        QStringList ids;
        while (j < standings.size() && standings[j].place == standings[i].place) {
            ids << who(standings[j].index);
            ++j;
        }
        if (ids.size() > 1) {
            line("i", kCyan, T(gt::J_SHARED).arg(standings[i].place).arg(ids.join(T(gt::AND))));
            ++sharedShown;
        }
        i = j - 1;
    }

    if (!list_.empty()) {
        const std::vector<int> solved = solvedByTask(list_);
        QStringList nobody;
        for (int task = 0; task < TASK_COUNT; ++task) {
            if (solved[static_cast<std::size_t>(task)] == 0) nobody << QString(QChar(taskLetter(task)));
        }
        if (!nobody.isEmpty()) line("!", kPink, T(gt::J_NOBODY).arg(nobody.join(", ")));
    }

    int firstMinute = 0, firstTask = 0, firstId = 0;
    int maxWrong = 0, wrongTask = 0, wrongId = 0;
    for (const Participant& p : list_) {
        for (int task = 0; task < TASK_COUNT; ++task) {
            const TaskResult& result = p.tasks[task];
            if (result.acceptedMinute > 0 && (firstMinute == 0 || result.acceptedMinute < firstMinute)) {
                firstMinute = result.acceptedMinute;
                firstTask = task;
                firstId = p.id;
            }
            if (result.wrongAttempts > maxWrong) {
                maxWrong = result.wrongAttempts;
                wrongTask = task;
                wrongId = p.id;
            }
        }
    }
    if (firstMinute > 0) {
        line("i", kCyan, T(gt::J_FIRST).arg(QChar(taskLetter(firstTask))).arg(firstMinute).arg(whoById(firstId)));
    }
    if (maxWrong > 0) {
        line("i", kCyan, T(gt::J_TRIES).arg(whoById(wrongId)).arg(QChar(taskLetter(wrongTask))).arg(maxWrong));
    }
    int missingShown = 0;
    for (const Participant& p : list_) {
        if (missingShown >= JOURNAL_LIMIT) break;
        if (trim(p.institution).empty()) {
            line("?", kAmber, T(gt::J_NO_INST).arg(qs(p.surname)));
            ++missingShown;
        }
    }
    if (dirty_) line("*", kPink, T(gt::J_DIRTY));
    journal_->setText(html);
}

void MainWindow::refreshFooter() {
    QString shown = T(gt::NO_FILE);
    if (!path_.isEmpty()) {
        const QString relative = QDir::current().relativeFilePath(path_);
        shown = QDir::toNativeSeparators(relative.startsWith("..") ? QFileInfo(path_).absoluteFilePath() : relative);
    }
    fileLabel_->setText(shown);
    recordsLabel_->setText(T(gt::F_RECORDS).arg(list_.size()).arg(load_.badLines.size()));
    const QString fileName = path_.isEmpty() ? T(gt::NO_FILE) : QFileInfo(path_).fileName();
    setWindowTitle(T(gt::APP_TITLE) + " - " + fileName + (dirty_ ? "*" : ""));
}

// ---------- действия ----------

void MainWindow::loadFile(const QString& path) {
    list_.clear();
    path_ = path;
    load_ = loadFromFile(path.toStdString(), list_);
    dirty_ = false;
    selected_ = -1;
    institution_.clear();
    lastAction_.clear();
    search_->clear();
    retranslate();
}

bool MainWindow::saveFile() {
    if (path_.isEmpty()) {
        const QString chosen = QFileDialog::getSaveFileName(this, T(gt::SAVE_TITLE), QString(), T(gt::FILE_FILTER));
        if (chosen.isEmpty()) return false;
        path_ = chosen;
    }
    if (!saveToFile(path_.toStdString(), list_)) {
        QMessageBox box(this);
        box.setWindowTitle(T(gt::APP_TITLE));
        box.setText(T(gt::SAVE_ERROR).arg(QDir::toNativeSeparators(path_)));
        darkTitleBar(&box);
        box.exec();
        return false;
    }
    dirty_ = false;
    lastAction_ = T(gt::SAVED).arg(QFileInfo(path_).fileName());
    refreshJournal();
    refreshFooter();
    return true;
}

void MainWindow::openFile() {
    if (dirty_) {
        const int answer = ask(T(gt::ASK_SAVE_OPEN), true);
        if (answer < 0) return;
        if (answer == 1 && !saveFile()) return;
    }
    const QString start = path_.isEmpty() ? QDir::currentPath() : QFileInfo(path_).absolutePath();
    const QString chosen = QFileDialog::getOpenFileName(this, T(gt::OPEN_TITLE), start, T(gt::FILE_FILTER));
    if (!chosen.isEmpty()) loadFile(chosen);
}

void MainWindow::addParticipant() {
    ParticipantDialog dialog(list_, -1, [this] { retranslate(); }, this);
    darkTitleBar(&dialog);
    if (dialog.exec() != QDialog::Accepted) return;
    list_.push_back(dialog.participant());
    selected_ = static_cast<int>(list_.size()) - 1;
    markDirty(T(gt::ADDED));
}

void MainWindow::editSelected() {
    if (selected_ < 0 || selected_ >= static_cast<int>(list_.size())) return;
    ParticipantDialog dialog(list_, selected_, [this] { retranslate(); }, this);
    darkTitleBar(&dialog);
    if (dialog.exec() != QDialog::Accepted) return;
    list_[static_cast<std::size_t>(selected_)] = dialog.participant();
    markDirty(T(gt::CHANGED));
}

void MainWindow::deleteSelected() {
    if (selected_ < 0 || selected_ >= static_cast<int>(list_.size())) return;
    const Participant& p = list_[static_cast<std::size_t>(selected_)];
    const QString who = QString("%1 %2 (%3)").arg(qs(p.surname), qs(p.name)).arg(p.id);
    if (ask(T(gt::ASK_DELETE).arg(who), false) != 1) return;
    list_.erase(list_.begin() + selected_);
    selected_ = -1;
    markDirty(T(gt::DELETED));
}

void MainWindow::findByNumber() {
    int id = 0;
    const int index = parseInt(trim(idSearch_->text().toStdString()), id) ? findById(list_, id) : -1;
    if (index < 0) {
        findMessage_->setText(T(gt::NOT_FOUND));
        return;
    }
    findMessage_->clear();
    selectParticipant(index);
}

void MainWindow::markDirty(const QString& action) {
    dirty_ = true;
    lastAction_ = action;
    rebuildChips();
    refreshAll();
}

void MainWindow::setLanguage(Lang lang) {
    setLang(lang);
    retranslate();
}

void MainWindow::selectParticipant(int index) {
    if (index < 0 || index >= static_cast<int>(list_.size())) return;
    selected_ = index;
    refreshCard();
    for (QTableWidget* table : {board_, people_}) {
        const QSignalBlocker blocker(table);
        for (int row = 0; row < table->rowCount(); ++row) {
            if (table->item(row, 0)->data(IndexRole).toInt() == index) {
                table->selectRow(row);
                table->scrollToItem(table->item(row, 0));
                break;
            }
        }
    }
}

void MainWindow::showTab(int tab) {
    tabs_[tab]->setChecked(true);
    pages_->setCurrentIndex(tab);
}

void MainWindow::showHelp() {
    QDialog dialog(this);
    dialog.setWindowTitle(T(gt::HELP_TITLE));
    dialog.setObjectName("help");
    auto* layout = new QVBoxLayout(&dialog);
    layout->setContentsMargins(28, 22, 28, 20);
    layout->setSpacing(16);
    auto* text = new QLabel(T(gt::HELP_TEXT), &dialog);
    text->setTextFormat(Qt::RichText);
    text->setWordWrap(true);
    text->setFont(bodyFont(13));
    text->setStyleSheet(css(kSoft));
    text->setFixedWidth(HELP_WIDTH);
    layout->addWidget(text);
    auto* ok = new QPushButton(T(gt::OK), &dialog);
    ok->setFont(displayFont(12, QFont::ExtraBold, 1.2));
    ok->setCursor(Qt::PointingHandCursor);
    ok->setDefault(true);
    connect(ok, &QPushButton::clicked, &dialog, &QDialog::accept);
    layout->addWidget(ok, 0, Qt::AlignRight);
    darkTitleBar(&dialog);
    dialog.exec();
}

int MainWindow::ask(const QString& text, bool withCancel) {
    QMessageBox box(this);
    box.setWindowTitle(T(gt::APP_TITLE));
    box.setText(text);
    QAbstractButton* yes = box.addButton(T(gt::YES), QMessageBox::YesRole);
    QAbstractButton* no = box.addButton(T(gt::NO), QMessageBox::NoRole);
    if (withCancel) box.addButton(T(gt::CANCEL_SMALL), QMessageBox::RejectRole);
    box.setDefaultButton(static_cast<QPushButton*>(withCancel ? yes : no));
    darkTitleBar(&box);
    box.exec();
    if (box.clickedButton() == yes) return 1;
    if (box.clickedButton() == no) return 0;
    return -1;
}

void MainWindow::closeEvent(QCloseEvent* event) {
    if (dirty_) {
        const int answer = ask(T(gt::ASK_SAVE), true);
        if (answer < 0 || (answer == 1 && !saveFile())) {
            event->ignore();
            return;
        }
    }
    event->accept();
}
