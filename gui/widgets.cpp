#include "widgets.h"

#include <QFontMetrics>
#include <QGraphicsDropShadowEffect>
#include <QLinearGradient>
#include <QPainter>
#include <QTimer>

#include "neon.h"

using namespace neon;

namespace {
constexpr int CURSOR_BLINK_MS = 530;   // период мигания курсора
constexpr qreal CHIP_WIDTH = 58;       // размер плашки задачи в таблице
constexpr qreal CHIP_HEIGHT = 24;
constexpr int ROW_GAP = 3;             // зазор между строками таблицы (сверху и снизу)
}

// ---------- фон ----------

void Backdrop::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    paintBackground(painter, rect());
}

// ---------- заголовок ----------

GlitchLabel::GlitchLabel(QWidget* parent) : QWidget(parent) {
    auto* glow = new QGraphicsDropShadowEffect(this);
    glow->setColor(withAlpha(kPink, 150));
    glow->setBlurRadius(18);
    glow->setOffset(0, 0);
    setGraphicsEffect(glow);
}

void GlitchLabel::setText(const QString& text) {
    text_ = text;
    updateGeometry();
    update();
}

QSize GlitchLabel::sizeHint() const {
    const QFontMetrics metrics(displayFont(22, QFont::Black, 2.6));
    return {metrics.horizontalAdvance(text_) + 8, metrics.height() + 2};
}

void GlitchLabel::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::TextAntialiasing);
    painter.setFont(displayFont(22, QFont::Black, 2.6));
    const QRectF r = rect().adjusted(3, 0, -3, 0);
    const int flags = Qt::AlignLeft | Qt::AlignVCenter;
    painter.setPen(withAlpha(kPink, 215));
    painter.drawText(r.translated(-2, 0), flags, text_);
    painter.setPen(withAlpha(kCyan, 215));
    painter.drawText(r.translated(2, 0), flags, text_);
    painter.setPen(Qt::white);
    painter.drawText(r, flags, text_);
}

// ---------- главная кнопка ----------

NeonButton::NeonButton(QWidget* parent) : QPushButton(parent) {
    setAttribute(Qt::WA_Hover);
    setCursor(Qt::PointingHandCursor);
    setFont(displayFont(13, QFont::ExtraBold, 1.3));
}

QSize NeonButton::sizeHint() const {
    const QFontMetrics metrics(font());
    return {metrics.horizontalAdvance(text()) + 52, 50};
}

void NeonButton::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    const QRectF r = QRectF(rect()).adjusted(4, 4, -4, -4);
    const QPainterPath path = cutCorners(r, 9);
    const bool enabled = isEnabled();
    if (enabled) {
        for (int i = 4; i >= 1; --i) {
            painter.setPen(QPen(withAlpha(kPink, 60 / i), i * 2));
            painter.drawPath(path);
        }
    }
    QLinearGradient gradient(r.topLeft(), r.topRight());
    gradient.setColorAt(0, withAlpha(kPink, enabled ? 255 : 80));
    gradient.setColorAt(1, withAlpha(kViolet, enabled ? 255 : 80));
    painter.fillPath(path, gradient);
    if (enabled && (underMouse() || isDown())) painter.fillPath(path, QColor(255, 255, 255, isDown() ? 50 : 28));
    if (hasFocus()) {
        painter.setPen(QPen(kCyan, 1));
        painter.drawPath(path);
    }
    painter.setFont(font());
    painter.setPen(enabled ? QColor(Qt::white) : QColor(255, 255, 255, 120));
    painter.drawText(r, Qt::AlignCenter, text());
}

// ---------- курсор ----------

BlinkCursor::BlinkCursor(QWidget* parent) : QWidget(parent) {
    setFixedSize(8, 16);
    auto* timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, [this] {
        visible_ = !visible_;
        update();
    });
    timer->start(CURSOR_BLINK_MS);
}

void BlinkCursor::paintEvent(QPaintEvent*) {
    if (!visible_) return;
    QPainter painter(this);
    painter.fillRect(QRect(1, 1, 6, 14), withAlpha(kCyan, 90));
    painter.fillRect(QRect(2, 2, 4, 12), kCyan);
}

// ---------- карточка участника ----------

ParticipantCard::ParticipantCard(QWidget* parent) : QWidget(parent) {
    setFixedHeight(268);
}

void ParticipantCard::setData(const CardData& data) {
    data_ = data;
    update();
}

void ParticipantCard::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.setRenderHint(QPainter::TextAntialiasing);
    const QRectF r = QRectF(rect()).adjusted(5.5, 5.5, -5.5, -5.5);
    const QColor accent = data_.winner ? kPink : kViolet;

    drawGlowRect(p, r, accent, 5);
    QLinearGradient fill(r.topLeft(), r.bottomRight());
    fill.setColorAt(0, withAlpha(accent, 42));
    fill.setColorAt(0.55, QColor(139, 92, 246, 24));
    fill.setColorAt(1, QColor(7, 6, 13, 210));
    p.fillRect(r, QColor(10, 8, 22, 230));
    p.fillRect(r, fill);
    p.setPen(QPen(withAlpha(accent, 120), 1));
    p.drawRect(r);
    drawBrackets(p, r, accent);

    const qreal left = r.left() + 18;
    const qreal width = r.width() - 36;

    if (data_.empty) {
        p.setFont(monoFont(10, false, 2));
        p.setPen(kPinkSoft);
        p.drawText(QRectF(left, r.top() + 16, width, 16), Qt::AlignLeft | Qt::AlignVCenter, data_.emptyTitle);
        p.setFont(bodyFont(14, QFont::Normal));
        p.setPen(kSoft);
        p.drawText(QRectF(left, r.top() + 50, width, 80), Qt::TextWordWrap, data_.emptyHint);
        return;
    }

    p.setFont(monoFont(10, false, 2));
    p.setPen(data_.winner ? kPinkSoft : kVioletSoft);
    p.drawText(QRectF(left, r.top() + 14, width, 16), Qt::AlignLeft | Qt::AlignVCenter, data_.caption);

    // шестиугольник с инициалами
    const QRectF hex(left, r.top() + 40, 62, 62);
    for (int i = 3; i >= 1; --i) {
        p.setPen(QPen(withAlpha(accent, 50 / i), 2 + i * 2));
        p.drawPath(hexagon(hex));
    }
    p.fillPath(hexagon(hex), QColor(20, 16, 42));
    p.setPen(QPen(accent, 2));
    p.drawPath(hexagon(hex));
    p.setFont(displayFont(19, QFont::Black));
    p.setPen(Qt::white);
    p.drawText(hex, Qt::AlignCenter, data_.initials);

    const qreal textLeft = hex.right() + 14;
    const qreal textWidth = r.right() - 14 - textLeft;
    const QFont surnameFont = displayFont(21, QFont::Black);
    p.setFont(surnameFont);
    const QString surname = QFontMetrics(surnameFont).elidedText(data_.surname, Qt::ElideRight, int(textWidth));
    drawGlowText(p, QRectF(textLeft, hex.top() - 2, textWidth, 28), Qt::AlignLeft | Qt::AlignVCenter, surname,
                 Qt::white, withAlpha(accent, 255));
    const QFont nameFont = bodyFont(15, QFont::Bold);
    p.setFont(nameFont);
    p.setPen(QColor(201, 194, 240));
    p.drawText(QRectF(textLeft, hex.top() + 26, textWidth, 20), Qt::AlignLeft | Qt::AlignVCenter,
               QFontMetrics(nameFont).elidedText(data_.name, Qt::ElideRight, int(textWidth)));
    const QFont instFont = bodyFont(12, QFont::Normal);
    p.setFont(instFont);
    p.setPen(data_.institutionMissing ? kAmber : kMuted);
    p.drawText(QRectF(textLeft, hex.top() + 46, textWidth, 18), Qt::AlignLeft | Qt::AlignVCenter,
               QFontMetrics(instFont).elidedText(data_.institution, Qt::ElideRight, int(textWidth)));

    // два показателя
    const qreal boxTop = r.top() + 118;
    const qreal boxWidth = (width - 10) / 2;
    const QRectF box1(left, boxTop, boxWidth, 60);
    const QRectF box2(left + boxWidth + 10, boxTop, boxWidth, 60);
    for (const QRectF& box : {box1, box2}) {
        p.fillRect(box, QColor(7, 6, 13, 150));
        p.setPen(QPen(kLine2, 1));
        p.drawRect(box);
    }
    const QFont bigFont = monoFont(24, true);
    p.setFont(bigFont);
    const QString solved = QString::number(data_.solved);
    const QRectF solvedRect(box1.left() + 10, box1.top() + 6, box1.width() - 20, 30);
    drawGlowText(p, solvedRect, Qt::AlignLeft | Qt::AlignVCenter, solved, kCyan, kCyan);
    const int solvedWidth = QFontMetrics(bigFont).horizontalAdvance(solved);
    p.setFont(monoFont(13, true));
    p.setPen(kDim);
    p.drawText(solvedRect.adjusted(solvedWidth + 1, 6, 0, 0), Qt::AlignLeft | Qt::AlignVCenter,
               "/" + QString::number(data_.taskCount));
    p.setFont(bigFont);
    drawGlowText(p, QRectF(box2.left() + 10, box2.top() + 6, box2.width() - 20, 30),
                 Qt::AlignLeft | Qt::AlignVCenter, QString::number(data_.penalty), kPink, kPink);
    p.setFont(monoFont(9, false, 1.5));
    p.setPen(kMuted);
    p.drawText(QRectF(box1.left() + 10, box1.top() + 38, box1.width() - 20, 16), Qt::AlignLeft | Qt::AlignVCenter,
               data_.solvedCaption);
    p.drawText(QRectF(box2.left() + 10, box2.top() + 38, box2.width() - 20, 16), Qt::AlignLeft | Qt::AlignVCenter,
               data_.penaltyCaption);

    // формула штрафа
    p.setFont(monoFont(11));
    p.setPen(kSoft);
    p.drawText(QRectF(left, boxTop + 70, width, r.bottom() - boxTop - 76), Qt::TextWordWrap, data_.formula);
}

// ---------- полосы решаемости задач ----------

TaskBars::TaskBars(bool detailed, QWidget* parent) : QWidget(parent), detailed_(detailed) {
    setMinimumWidth(240);
}

void TaskBars::setData(const QString& title, const std::vector<TaskBarData>& rows, int total,
                       const QString& percentText) {
    title_ = title;
    rows_ = rows;
    total_ = total;
    percentText_ = percentText;
    updateGeometry();
    update();
}

QSize TaskBars::sizeHint() const {
    const int rowHeight = detailed_ ? 78 : 24;
    return {300, 34 + rowHeight * static_cast<int>(rows_.size())};
}

void TaskBars::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const qreal w = width();
    p.setFont(monoFont(10, false, 2));
    p.setPen(kDim);
    p.drawText(QRectF(0, 0, w, 18), Qt::AlignLeft | Qt::AlignVCenter, title_);

    const qreal rowHeight = detailed_ ? 78 : 24;
    const qreal letterWidth = detailed_ ? 44 : 18;
    const qreal valueWidth = detailed_ ? 190 : 46;
    const qreal barHeight = detailed_ ? 14 : 8;
    qreal y = 30;
    for (const TaskBarData& row : rows_) {
        const bool none = row.solved == 0;
        const QColor letterColor = none ? kPink : kCyan;
        p.setFont(detailed_ ? displayFont(30, QFont::Black) : monoFont(12, true));
        const QRectF letterRect(0, y, letterWidth, detailed_ ? 40 : rowHeight - 6);
        drawGlowText(p, letterRect, Qt::AlignLeft | Qt::AlignVCenter, QString(row.letter), letterColor,
                     detailed_ ? letterColor : QColor());

        const qreal barLeft = letterWidth + 6;
        const qreal barWidth = w - barLeft - valueWidth - 10;
        const qreal barTop = letterRect.center().y() - barHeight / 2;
        const QRectF bar(barLeft, barTop, barWidth, barHeight);
        p.fillRect(bar, QColor(26, 19, 54));
        if (none) {
            p.setPen(QPen(withAlpha(kPink, 130), 1, Qt::DashLine));
            p.setBrush(Qt::NoBrush);
            p.drawRect(bar.adjusted(0.5, 0.5, -0.5, -0.5));
        } else if (total_ > 0) {
            const QRectF filled(bar.left(), bar.top(), bar.width() * row.solved / total_, bar.height());
            for (int i = 3; i >= 1; --i) {
                p.fillRect(filled.adjusted(0, -i, i, i), withAlpha(kCyan, 22 / i));
            }
            QLinearGradient gradient(filled.topLeft(), filled.topRight());
            gradient.setColorAt(0, kViolet);
            gradient.setColorAt(1, kCyan);
            p.fillRect(filled, gradient);
        }

        const int percent = total_ > 0 ? (row.solved * 100 + total_ / 2) / total_ : 0;
        p.setFont(monoFont(detailed_ ? 13 : 12, detailed_));
        p.setPen(none ? kPinkSoft : kText);
        const QString value = detailed_ ? percentText_.arg(row.solved).arg(total_).arg(percent)
                                        : QString("%1/%2").arg(row.solved).arg(total_);
        p.drawText(QRectF(w - valueWidth, letterRect.top(), valueWidth, letterRect.height()),
                   Qt::AlignRight | Qt::AlignVCenter, value);
        if (detailed_) {
            p.setFont(monoFont(11));
            p.setPen(none ? kPinkSoft : kMuted);
            p.drawText(QRectF(barLeft, letterRect.bottom() + 2, w - barLeft, 18), Qt::AlignLeft | Qt::AlignVCenter,
                       row.note);
        }
        y += rowHeight;
    }
}

// ---------- ячейки таблицы ----------

void CellDelegate::paint(QPainter* p, const QStyleOptionViewItem& option, const QModelIndex& index) const {
    p->save();
    p->setRenderHint(QPainter::Antialiasing);
    p->setRenderHint(QPainter::TextAntialiasing);

    const bool selected = option.state & QStyle::State_Selected;
    const QRectF r = QRectF(option.rect).adjusted(0, ROW_GAP, 0, -ROW_GAP);
    const int column = index.column();
    const int last = index.model()->columnCount() - 1;
    const QColor accent = index.data(AccentRole).value<QColor>();

    // фон строки и рамка: строка выглядит отдельной плашкой
    p->fillRect(r, selected ? QColor(42, 29, 88, 225) : kPanel);
    const QColor edge = selected ? kViolet : kLine;
    p->setPen(QPen(edge, 1));
    p->drawLine(QPointF(r.left(), r.top() + 0.5), QPointF(r.right() + 1, r.top() + 0.5));
    p->drawLine(QPointF(r.left(), r.bottom() + 0.5), QPointF(r.right() + 1, r.bottom() + 0.5));
    if (column == 0) {
        if (accent.isValid()) {
            QLinearGradient glow(r.left(), 0, r.left() + 16, 0);
            glow.setColorAt(0, withAlpha(accent, 80));
            glow.setColorAt(1, withAlpha(accent, 0));
            p->fillRect(QRectF(r.left(), r.top(), 16, r.height()), glow);
            p->fillRect(QRectF(r.left(), r.top(), 3, r.height() + 1), accent);
        } else {
            p->drawLine(QPointF(r.left() + 0.5, r.top()), QPointF(r.left() + 0.5, r.bottom() + 1));
        }
    }
    if (column == last) p->drawLine(QPointF(r.right() + 0.5, r.top()), QPointF(r.right() + 0.5, r.bottom() + 1));

    const QRectF content = r.adjusted(10, 0, -10, 0);
    const QString text = index.data(Qt::DisplayRole).toString();
    switch (index.data(KindRole).toInt()) {
    case KindPlace: {
        p->setFont(displayFont(18, QFont::Black));
        drawGlowText(*p, content, Qt::AlignLeft | Qt::AlignVCenter, text, accent.isValid() ? accent : kDim,
                     accent.isValid() ? accent : QColor());
        break;
    }
    case KindName: {
        const QFont nameFont = bodyFont(14, QFont::DemiBold);
        p->setFont(nameFont);
        p->setPen(kText);
        const QFontMetrics nameMetrics(nameFont);
        const QString name = nameMetrics.elidedText(text, Qt::ElideRight, int(content.width()));
        p->drawText(content, Qt::AlignLeft | Qt::AlignVCenter, name);
        const QString sub = index.data(SubRole).toString();
        const qreal used = nameMetrics.horizontalAdvance(name) + 8;
        if (!sub.isEmpty() && used < content.width() - 20) {
            const QFont subFont = bodyFont(11, QFont::Medium);
            p->setFont(subFont);
            const QColor subColor = index.data(SubColorRole).value<QColor>();
            p->setPen(subColor.isValid() ? subColor : kMuted);
            const QRectF subRect = content.adjusted(used, 1, 0, 0);
            p->drawText(subRect, Qt::AlignLeft | Qt::AlignVCenter,
                        QFontMetrics(subFont).elidedText(sub, Qt::ElideRight, int(subRect.width())));
        }
        break;
    }
    case KindTask: {
        const int minute = index.data(ValueARole).toInt();
        const int wrong = index.data(ValueBRole).toInt();
        QRectF chip(0, 0, CHIP_WIDTH, CHIP_HEIGHT);
        chip.moveCenter(QPointF(r.center().x(), r.center().y()));
        chip = chip.adjusted(0.5, 0.5, -0.5, -0.5);
        if (minute > 0) {
            drawGlowRect(*p, chip, kCyan, 3);
            p->fillRect(chip, QColor(32, 227, 255, 26));
            p->setPen(QPen(kCyan, 1));
            p->drawRect(chip);
            const QFont mainFont = monoFont(12, true);
            const QFont supFont = monoFont(9, true);
            const QString minuteText = QString::number(minute);
            const QString supText = wrong > 0 ? "+" + QString::number(wrong) : QString();
            const qreal mainWidth = QFontMetrics(mainFont).horizontalAdvance(minuteText);
            const qreal supWidth = supText.isEmpty() ? 0 : QFontMetrics(supFont).horizontalAdvance(supText) + 2;
            const qreal startX = chip.center().x() - (mainWidth + supWidth) / 2;
            p->setFont(mainFont);
            p->setPen(kCyan);
            p->drawText(QRectF(startX, chip.top(), mainWidth + 2, chip.height()), Qt::AlignLeft | Qt::AlignVCenter,
                        minuteText);
            if (!supText.isEmpty()) {
                p->setFont(supFont);
                p->setPen(kPink);
                p->drawText(QRectF(startX + mainWidth + 2, chip.top() + 2, supWidth + 2, chip.height() / 2),
                            Qt::AlignLeft | Qt::AlignVCenter, supText);
            }
        } else if (wrong > 0) {
            p->fillRect(chip, QColor(255, 46, 151, 18));
            p->setPen(QPen(kPink, 1, Qt::DashLine));
            p->drawRect(chip);
            p->setFont(monoFont(12, true));
            p->setPen(kPinkSoft);
            p->drawText(chip, Qt::AlignCenter, QString::fromUtf8("×") + QString::number(wrong));
        } else {
            p->setPen(kEmpty);
            p->setFont(monoFont(14, true));
            p->drawText(r, Qt::AlignCenter, QString::fromUtf8("·"));
        }
        break;
    }
    case KindNumber: {
        p->setFont(monoFont(14, true));
        p->setPen(accent.isValid() && index.data(ValueARole).toInt() == 1 ? accent : kText);
        const QColor color = index.data(SubColorRole).value<QColor>();
        if (color.isValid()) p->setPen(color);
        p->drawText(content, Qt::AlignRight | Qt::AlignVCenter, text);
        break;
    }
    case KindMono: {
        p->setFont(monoFont(13, true));
        p->setPen(kSoft);
        p->drawText(content, Qt::AlignLeft | Qt::AlignVCenter, text);
        break;
    }
    default: {
        const QFont font = bodyFont(13, QFont::Medium);
        p->setFont(font);
        const QColor color = index.data(SubColorRole).value<QColor>();
        p->setPen(color.isValid() ? color : kText);
        p->drawText(content, Qt::AlignLeft | Qt::AlignVCenter,
                    QFontMetrics(font).elidedText(text, Qt::ElideRight, int(content.width())));
        break;
    }
    }
    p->restore();
}
