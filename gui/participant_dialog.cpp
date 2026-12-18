#include "participant_dialog.h"

#include <QCompleter>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPainter>
#include <QPushButton>
#include <QStyle>
#include <QVBoxLayout>

#include "../textutil.h"
#include "gui_text.h"
#include "neon.h"
#include "widgets.h"

using namespace neon;

namespace {

constexpr int DIALOG_WIDTH = 680;
constexpr int NUMBER_FIELD_WIDTH = 150;
constexpr int BAD_NUMBER = -1;   // поле не число: проверка покажет ошибку диапазона

QString colorName(const QColor& color) {
    return color.name(QColor::HexRgb);
}

// Число из поля; если там не число - значение вне допустимого диапазона.
int fieldNumber(const QLineEdit* edit, int whenBad) {
    int value = 0;
    if (parseInt(trim(edit->text().toStdString()), value)) return value;
    return whenBad;
}

void markField(QLineEdit* edit, bool error) {
    const QString state = error ? "err" : "";
    if (edit->property("state").toString() == state) return;
    edit->setProperty("state", state);
    edit->style()->unpolish(edit);
    edit->style()->polish(edit);
}

QLineEdit* makeEdit(QWidget* parent, bool mono) {
    auto* edit = new QLineEdit(parent);
    edit->setFont(mono ? monoFont(14, true) : bodyFont(14, QFont::DemiBold));
    return edit;
}

}  // namespace

ParticipantDialog::ParticipantDialog(const std::vector<Participant>& all, int editIndex,
                                     std::function<void()> onLanguage, QWidget* parent)
    : QDialog(parent), all_(all), editIndex_(editIndex), onLanguage_(std::move(onLanguage)) {
    setModal(true);
    setFixedWidth(DIALOG_WIDTH);
    setWindowIcon(appIcon());
    freeId_ = nextFreeId(all_);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(28, 24, 28, 24);
    root->setSpacing(0);

    // заголовок и переключатель языка
    auto* top = new QHBoxLayout;
    top->setSpacing(12);
    captionLabel_ = new QLabel(this);
    captionLabel_->setFont(monoFont(10, false, 2));
    captionLabel_->setStyleSheet(QString("color:%1;").arg(colorName(kCyan)));
    title_ = new GlitchLabel(this);
    auto* langBox = new QFrame(this);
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
        button->setFocusPolicy(Qt::NoFocus);
        langLayout->addWidget(button);
    }
    top->addWidget(captionLabel_);
    top->addWidget(title_);
    top->addStretch();
    top->addWidget(langBox);
    root->addLayout(top);
    root->addSpacing(18);

    // номер, фамилия, имя
    auto* fields = new QGridLayout;
    fields->setHorizontalSpacing(12);
    fields->setVerticalSpacing(6);
    idLabel_ = caption(this);
    surnameLabel_ = caption(this);
    nameLabel_ = caption(this);
    id_ = makeEdit(this, true);
    id_->setFixedWidth(NUMBER_FIELD_WIDTH);
    surname_ = makeEdit(this, false);
    name_ = makeEdit(this, false);
    idHint_ = new QLabel(this);
    idHint_->setFont(monoFont(10));
    surnameHint_ = new QLabel(this);
    surnameHint_->setFont(monoFont(10));
    fields->addWidget(idLabel_, 0, 0);
    fields->addWidget(surnameLabel_, 0, 1);
    fields->addWidget(nameLabel_, 0, 2);
    fields->addWidget(id_, 1, 0);
    fields->addWidget(surname_, 1, 1);
    fields->addWidget(name_, 1, 2);
    fields->addWidget(idHint_, 2, 0);
    fields->addWidget(surnameHint_, 2, 1, 1, 2);
    fields->setColumnStretch(1, 1);
    fields->setColumnStretch(2, 1);
    root->addLayout(fields);
    root->addSpacing(10);

    institutionLabel_ = caption(this);
    institution_ = makeEdit(this, false);
    QStringList known;
    for (const std::string& name : listInstitutions(all_)) known << QString::fromStdString(name);
    auto* completer = new QCompleter(known, institution_);
    completer->setCaseSensitivity(Qt::CaseInsensitive);
    institution_->setCompleter(completer);
    root->addWidget(institutionLabel_);
    root->addSpacing(6);
    root->addWidget(institution_);
    root->addSpacing(16);

    auto* separator = new QFrame(this);
    separator->setObjectName("tabLine");
    separator->setFixedHeight(1);
    root->addWidget(separator);
    root->addSpacing(12);

    // задачи
    auto* tasks = new QGridLayout;
    tasks->setHorizontalSpacing(12);
    tasks->setVerticalSpacing(6);
    taskHeader_ = caption(this);
    minuteHeader_ = caption(this);
    wrongHeader_ = caption(this);
    resultHeader_ = caption(this);
    resultHeader_->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    tasks->addWidget(taskHeader_, 0, 0);
    tasks->addWidget(minuteHeader_, 0, 1);
    tasks->addWidget(wrongHeader_, 0, 2);
    tasks->addWidget(resultHeader_, 0, 3);
    for (int task = 0; task < TASK_COUNT; ++task) {
        letters_[task] = new QLabel(QString(QChar(taskLetter(task))), this);
        letters_[task]->setFont(displayFont(18, QFont::Black));
        minutes_[task] = makeEdit(this, true);
        wrongs_[task] = makeEdit(this, true);
        minutes_[task]->setFixedWidth(NUMBER_FIELD_WIDTH);
        wrongs_[task]->setFixedWidth(120);
        results_[task] = new QLabel(this);
        results_[task]->setFont(monoFont(11));
        results_[task]->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        results_[task]->setWordWrap(true);
        tasks->addWidget(letters_[task], task + 1, 0);
        tasks->addWidget(minutes_[task], task + 1, 1);
        tasks->addWidget(wrongs_[task], task + 1, 2);
        tasks->addWidget(results_[task], task + 1, 3);
    }
    tasks->setColumnMinimumWidth(0, 50);
    tasks->setColumnStretch(3, 1);
    root->addLayout(tasks);
    root->addSpacing(16);

    // ошибки и итоговый штраф
    auto* summary = new QHBoxLayout;
    summary->setSpacing(12);
    errorBox_ = new QFrame(this);
    auto* errorLayout = new QVBoxLayout(errorBox_);
    errorLayout->setContentsMargins(12, 10, 12, 10);
    errorLayout->setSpacing(4);
    errorTitle_ = new QLabel(errorBox_);
    errorTitle_->setFont(monoFont(10, false, 1.6));
    errorList_ = new QLabel(errorBox_);
    errorList_->setFont(monoFont(12));
    errorList_->setWordWrap(true);
    errorLayout->addWidget(errorTitle_);
    errorLayout->addWidget(errorList_);
    errorLayout->addStretch();
    auto* penaltyBox = new QFrame(this);
    penaltyBox->setObjectName("statBox");
    penaltyBox->setFixedWidth(150);
    auto* penaltyLayout = new QVBoxLayout(penaltyBox);
    penaltyLayout->setContentsMargins(12, 10, 12, 10);
    penaltyTitle_ = new QLabel(penaltyBox);
    penaltyTitle_->setFont(monoFont(10, false, 1.6));
    penaltyTitle_->setStyleSheet(QString("color:%1;").arg(colorName(kMuted)));
    penaltyValue_ = new QLabel(penaltyBox);
    penaltyValue_->setFont(monoFont(24, true));
    penaltyLayout->addWidget(penaltyTitle_);
    penaltyLayout->addWidget(penaltyValue_);
    penaltyLayout->addStretch();
    summary->addWidget(errorBox_, 1);
    summary->addWidget(penaltyBox);
    root->addLayout(summary);
    root->addSpacing(16);

    // кнопки
    auto* buttons = new QHBoxLayout;
    buttons->setSpacing(10);
    buttons->addStretch();
    cancel_ = new QPushButton(this);
    cancel_->setFont(displayFont(13, QFont::ExtraBold, 1.3));
    cancel_->setMinimumHeight(42);
    save_ = new NeonButton(this);
    save_->setDefault(true);
    buttons->addWidget(cancel_);
    buttons->addWidget(save_);
    root->addLayout(buttons);

    // начальные значения
    if (editIndex_ >= 0) {
        const Participant& p = all_[static_cast<std::size_t>(editIndex_)];
        id_->setText(QString::number(p.id));
        surname_->setText(QString::fromStdString(p.surname));
        name_->setText(QString::fromStdString(p.name));
        institution_->setText(QString::fromStdString(p.institution));
        for (int task = 0; task < TASK_COUNT; ++task) {
            minutes_[task]->setText(QString::number(p.tasks[task].acceptedMinute));
            wrongs_[task]->setText(QString::number(p.tasks[task].wrongAttempts));
        }
    } else {
        id_->setText(freeId_ > 0 ? QString::number(freeId_) : QString());
        for (int task = 0; task < TASK_COUNT; ++task) {
            minutes_[task]->setText("0");
            wrongs_[task]->setText("0");
        }
    }

    for (QLineEdit* edit : {id_, surname_, name_, institution_}) {
        connect(edit, &QLineEdit::textChanged, this, [this] { revalidate(); });
    }
    for (int task = 0; task < TASK_COUNT; ++task) {
        connect(minutes_[task], &QLineEdit::textChanged, this, [this] { revalidate(); });
        connect(wrongs_[task], &QLineEdit::textChanged, this, [this] { revalidate(); });
    }
    connect(cancel_, &QPushButton::clicked, this, &QDialog::reject);
    connect(save_, &QPushButton::clicked, this, [this] {
        if (save_->isEnabled()) accept();
    });
    auto switchLanguage = [this](Lang lang) {
        if (currentLang() == lang) return;
        setLang(lang);
        retranslate();
        if (onLanguage_) onLanguage_();
    };
    connect(ruButton_, &QPushButton::clicked, this, [switchLanguage] { switchLanguage(Lang::Ru); });
    connect(kzButton_, &QPushButton::clicked, this, [switchLanguage] { switchLanguage(Lang::Kz); });

    retranslate();
    surname_->setFocus();
}

QLabel* ParticipantDialog::caption(QWidget* parent) {
    auto* label = new QLabel(parent);
    label->setFont(monoFont(10, false, 1.6));
    label->setStyleSheet(QString("color:%1;").arg(colorName(kMuted)));
    return label;
}

void ParticipantDialog::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    paintBackground(p, rect());
    const QRectF r = QRectF(rect()).adjusted(6.5, 6.5, -6.5, -6.5);
    QLinearGradient fill(r.topLeft(), r.bottomLeft());
    fill.setColorAt(0, QColor(32, 227, 255, 20));
    fill.setColorAt(0.4, QColor(14, 10, 30, 235));
    fill.setColorAt(1, QColor(14, 10, 30, 245));
    p.fillRect(r, fill);
    p.setPen(QPen(withAlpha(kCyan, 100), 1));
    p.drawRect(r);
    drawBrackets(p, r, kCyan, 16);
}

void ParticipantDialog::retranslate() {
    const bool edit = editIndex_ >= 0;
    setWindowTitle(T(gt::APP_TITLE) + " - " + T(edit ? gt::D_EDIT : gt::D_NEW));
    captionLabel_->setText(T(gt::D_CAPTION));
    title_->setText(T(edit ? gt::D_EDIT : gt::D_NEW));
    ruButton_->setChecked(currentLang() == Lang::Ru);
    kzButton_->setChecked(currentLang() == Lang::Kz);
    idLabel_->setText(T(gt::D_ID));
    surnameLabel_->setText(T(gt::D_SURNAME));
    nameLabel_->setText(T(gt::D_NAME));
    institutionLabel_->setText(T(gt::D_INSTITUTION));
    taskHeader_->setText(T(gt::D_TASK));
    minuteHeader_->setText(T(gt::D_MINUTE));
    wrongHeader_->setText(T(gt::D_WRONG));
    resultHeader_->setText(T(gt::D_RESULT));
    penaltyTitle_->setText(T(gt::D_PENALTY));
    cancel_->setText(T(gt::CANCEL));
    save_->setText(T(gt::SAVE));
    save_->updateGeometry();
    revalidate();
}

Participant ParticipantDialog::collect() const {
    Participant p;
    p.id = fieldNumber(id_, 0);
    p.surname = trim(surname_->text().toStdString());
    p.name = trim(name_->text().toStdString());
    p.institution = trim(institution_->text().toStdString());
    for (int task = 0; task < TASK_COUNT; ++task) {
        p.tasks[task].acceptedMinute = fieldNumber(minutes_[task], BAD_NUMBER);
        p.tasks[task].wrongAttempts = fieldNumber(wrongs_[task], BAD_NUMBER);
    }
    return p;
}

Participant ParticipantDialog::participant() const {
    return collect();
}

void ParticipantDialog::revalidate() {
    const Participant p = collect();
    const std::vector<ValidationError> errors = validateParticipant(p, all_, editIndex_);

    bool idError = false;
    bool surnameError = false;
    bool nameError = false;
    bool institutionError = false;
    bool minuteError[TASK_COUNT] = {};
    bool wrongError[TASK_COUNT] = {};
    QString surnameMessage;
    QStringList lines;
    for (const ValidationError& error : errors) {
        lines << QString::fromUtf8("› ") + gt::errorText(error);
        switch (error.code) {
        case ErrorCode::IdOutOfRange:
        case ErrorCode::IdDuplicate: idError = true; break;
        case ErrorCode::SurnameEmpty: surnameError = true; surnameMessage = gt::errorText(error); break;
        case ErrorCode::NameEmpty: nameError = true; break;
        case ErrorCode::MinuteOutOfRange: minuteError[error.task] = true; break;
        case ErrorCode::WrongOutOfRange: wrongError[error.task] = true; break;
        case ErrorCode::SeparatorInText:
            // символ «;» может быть в любом текстовом поле
            surnameError = surnameError || p.surname.find(FIELD_SEPARATOR) != std::string::npos;
            nameError = nameError || p.name.find(FIELD_SEPARATOR) != std::string::npos;
            institutionError = p.institution.find(FIELD_SEPARATOR) != std::string::npos;
            break;
        }
    }

    markField(id_, idError);
    markField(surname_, surnameError);
    markField(name_, nameError);
    markField(institution_, institutionError);
    surnameLabel_->setStyleSheet(QString("color:%1;").arg(colorName(surnameError ? kPinkSoft : kMuted)));
    surnameHint_->setText(surnameMessage);
    surnameHint_->setStyleSheet(QString("color:%1;").arg(colorName(kPinkSoft)));
    idHint_->setText(freeId_ > 0 ? T(gt::D_FREE).arg(freeId_) : QString());
    idHint_->setStyleSheet(QString("color:%1;").arg(colorName(kDim)));

    for (int task = 0; task < TASK_COUNT; ++task) {
        markField(minutes_[task], minuteError[task]);
        markField(wrongs_[task], wrongError[task]);
        const TaskResult& result = p.tasks[task];
        QString text;
        QColor color = kDim;
        QColor letter = kDim;
        if (minuteError[task]) {
            text = T(gt::E_MINUTE);
            color = kPinkSoft;
            letter = kPink;
        } else if (wrongError[task]) {
            text = T(gt::E_WRONG);
            color = kPinkSoft;
            letter = kPink;
        } else if (isSolved(result)) {
            text = result.wrongAttempts > 0
                       ? QString::fromUtf8("%1 + %2×%3 = %4")
                             .arg(result.acceptedMinute)
                             .arg(PENALTY_PER_WRONG)
                             .arg(result.wrongAttempts)
                             .arg(result.acceptedMinute + PENALTY_PER_WRONG * result.wrongAttempts)
                       : T(gt::D_SOLVED).arg(result.acceptedMinute);
            color = kCyan;
            letter = kCyan;
        } else if (result.wrongAttempts > 0) {
            text = T(gt::D_UNSOLVED);
            color = kSoft;
            letter = kSoft;
        } else {
            text = T(gt::D_NO_TRIES);
        }
        results_[task]->setText(text);
        results_[task]->setStyleSheet(QString("color:%1;").arg(colorName(color)));
        letters_[task]->setStyleSheet(QString("color:%1;").arg(colorName(letter)));
    }

    const bool ok = errors.empty();
    errorBox_->setObjectName(ok ? "okBox" : "errBox");
    errorBox_->style()->unpolish(errorBox_);
    errorBox_->style()->polish(errorBox_);
    errorTitle_->setText(ok ? T(gt::D_READY) : T(gt::D_ERRORS).arg(errors.size()));
    errorTitle_->setStyleSheet(QString("color:%1;").arg(colorName(ok ? kGreen : kPinkSoft)));
    errorList_->setText(ok ? QString::fromUtf8("› ") + QString::fromStdString(p.surname + " " + p.name)
                           : lines.join("\n"));
    errorList_->setStyleSheet(QString("color:%1;").arg(ok ? "#D6FFE7" : "#FFD1E6"));
    penaltyValue_->setText(ok ? QString::number(penaltyMinutes(p)) + " " + T(gt::D_MIN) : QString("-- ") + T(gt::D_MIN));
    penaltyValue_->setStyleSheet(QString("color:%1;").arg(colorName(ok ? kPink : kDim)));
    save_->setEnabled(ok);
}
