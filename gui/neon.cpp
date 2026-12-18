#include "neon.h"

#include <QImage>
#include <QPaintDevice>
#include <QPainter>
#include <QPixmap>
#include <QRadialGradient>
#include <QWidget>

#include <windows.h>
#include <dwmapi.h>

namespace neon {

namespace {
constexpr int GRID_STEP = 40;          // шаг фоновой сетки, пикс
constexpr int SCANLINE_STEP = 3;       // шаг «полос монитора», пикс
}

QColor withAlpha(QColor color, int alpha) {
    color.setAlpha(alpha);
    return color;
}

QFont displayFont(int pixelSize, QFont::Weight weight, qreal spacing) {
    QFont font("Bahnschrift");
    font.setPixelSize(pixelSize);
    font.setWeight(weight);
    if (spacing > 0) font.setLetterSpacing(QFont::AbsoluteSpacing, spacing);
    return font;
}

QFont monoFont(int pixelSize, bool bold, qreal spacing) {
    QFont font("Cascadia Mono");
    font.setStyleHint(QFont::Monospace);
    font.setFamilies({"Cascadia Mono", "Consolas"});
    font.setPixelSize(pixelSize);
    font.setWeight(bold ? QFont::Bold : QFont::Normal);
    if (spacing > 0) font.setLetterSpacing(QFont::AbsoluteSpacing, spacing);
    return font;
}

QFont bodyFont(int pixelSize, QFont::Weight weight) {
    QFont font("Segoe UI");
    font.setPixelSize(pixelSize);
    font.setWeight(weight);
    return font;
}

void paintBackground(QPainter& painter, const QRect& rect) {
    painter.fillRect(rect, kBg);
    QRadialGradient violet(QPointF(rect.width() * 0.15, -rect.height() * 0.1), rect.width() * 0.7);
    violet.setColorAt(0, QColor(139, 92, 246, 72));
    violet.setColorAt(1, QColor(139, 92, 246, 0));
    painter.fillRect(rect, violet);
    QRadialGradient pink(QPointF(rect.width() * 1.05, rect.height() * 1.1), rect.width() * 0.55);
    pink.setColorAt(0, QColor(255, 46, 151, 56));
    pink.setColorAt(1, QColor(255, 46, 151, 0));
    painter.fillRect(rect, pink);
    painter.setPen(QColor(139, 92, 246, 18));
    for (int x = 0; x < rect.width(); x += GRID_STEP) painter.drawLine(x, 0, x, rect.height());
    for (int y = 0; y < rect.height(); y += GRID_STEP) painter.drawLine(0, y, rect.width(), y);
    painter.setPen(QColor(255, 255, 255, 5));
    for (int y = 0; y < rect.height(); y += SCANLINE_STEP) painter.drawLine(0, y, rect.width(), y);
}

void drawGlowRect(QPainter& painter, const QRectF& rect, const QColor& color, int layers) {
    painter.setBrush(Qt::NoBrush);
    for (int i = layers; i >= 1; --i) {
        painter.setPen(QPen(withAlpha(color, 70 / (i + 1)), 1));
        painter.drawRect(rect.adjusted(-i, -i, i, i));
    }
}

void drawBrackets(QPainter& painter, const QRectF& r, const QColor& color, qreal length) {
    painter.setPen(QPen(color, 2, Qt::SolidLine, Qt::SquareCap));
    painter.drawLine(r.topLeft(), r.topLeft() + QPointF(length, 0));
    painter.drawLine(r.topLeft(), r.topLeft() + QPointF(0, length));
    painter.drawLine(r.topRight(), r.topRight() + QPointF(-length, 0));
    painter.drawLine(r.topRight(), r.topRight() + QPointF(0, length));
    painter.drawLine(r.bottomLeft(), r.bottomLeft() + QPointF(length, 0));
    painter.drawLine(r.bottomLeft(), r.bottomLeft() + QPointF(0, -length));
    painter.drawLine(r.bottomRight(), r.bottomRight() + QPointF(-length, 0));
    painter.drawLine(r.bottomRight(), r.bottomRight() + QPointF(0, -length));
}

void drawGlowText(QPainter& painter, const QRectF& rect, int flags, const QString& text,
                  const QColor& color, const QColor& glow) {
    if (glow.isValid()) {
        // Свечение: текст рисуется в уменьшенную в 4 раза картинку и растягивается обратно -
        // получается мягкое размытие вокруг букв.
        constexpr int SHRINK = 4;
        constexpr qreal PADDING = 10;
        const qreal ratio = painter.device()->devicePixelRatioF();
        const QRectF area = rect.adjusted(-PADDING, -PADDING, PADDING, PADDING);
        const QSize smallSize = (area.size() * ratio / SHRINK).toSize().expandedTo(QSize(1, 1));
        QImage small(smallSize, QImage::Format_ARGB32_Premultiplied);
        small.fill(Qt::transparent);
        {
            QPainter sp(&small);
            sp.setRenderHint(QPainter::Antialiasing);
            sp.setRenderHint(QPainter::TextAntialiasing);
            sp.scale(ratio / SHRINK, ratio / SHRINK);
            sp.translate(-area.topLeft());
            sp.setFont(painter.font());
            sp.setPen(glow);
            sp.drawText(rect, flags, text);
        }
        QImage halo = small.scaled((area.size() * ratio).toSize(), Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
        halo.setDevicePixelRatio(ratio);
        painter.drawImage(area.topLeft(), halo);
        painter.drawImage(area.topLeft(), halo);
    }
    painter.setPen(color);
    painter.drawText(rect, flags, text);
}

QPainterPath hexagon(const QRectF& r) {
    QPainterPath path;
    const qreal cx = r.center().x();
    path.moveTo(cx, r.top());
    path.lineTo(r.right(), r.top() + r.height() * 0.23);
    path.lineTo(r.right(), r.top() + r.height() * 0.77);
    path.lineTo(cx, r.bottom());
    path.lineTo(r.left(), r.top() + r.height() * 0.77);
    path.lineTo(r.left(), r.top() + r.height() * 0.23);
    path.closeSubpath();
    return path;
}

QPainterPath cutCorners(const QRectF& r, qreal cut) {
    QPainterPath path;
    path.moveTo(r.left() + cut, r.top());
    path.lineTo(r.right(), r.top());
    path.lineTo(r.right(), r.bottom() - cut);
    path.lineTo(r.right() - cut, r.bottom());
    path.lineTo(r.left(), r.bottom());
    path.lineTo(r.left(), r.top() + cut);
    path.closeSubpath();
    return path;
}

QIcon makeIcon(const QString& kind, const QColor& color) {
    constexpr int SIZE = 36;
    QPixmap pixmap(SIZE, SIZE);
    pixmap.fill(Qt::transparent);
    QPainter p(&pixmap);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(QPen(color, 3, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.setBrush(Qt::NoBrush);
    if (kind == "folder") {
        QPainterPath path;
        path.moveTo(5, 11);
        path.lineTo(14, 11);
        path.lineTo(17, 14);
        path.lineTo(31, 14);
        path.lineTo(31, 29);
        path.lineTo(5, 29);
        path.closeSubpath();
        p.drawPath(path);
    } else if (kind == "save") {
        QPainterPath path;
        path.moveTo(7, 6);
        path.lineTo(24, 6);
        path.lineTo(30, 12);
        path.lineTo(30, 30);
        path.lineTo(7, 30);
        path.closeSubpath();
        p.drawPath(path);
        p.drawLine(12, 6, 12, 13);
        p.drawLine(12, 13, 22, 13);
        p.drawLine(22, 13, 22, 6);
        p.drawRect(QRectF(12, 20, 12, 10));
    }
    return QIcon(pixmap);
}

QIcon appIcon() {
    QIcon icon;
    for (int size : {16, 24, 32, 48, 64, 128, 256}) {
        QPixmap pixmap(size, size);
        pixmap.fill(Qt::transparent);
        QPainter p(&pixmap);
        p.setRenderHint(QPainter::Antialiasing);
        const QRectF r(size * 0.06, size * 0.03, size * 0.88, size * 0.94);
        p.fillPath(hexagon(r), QColor(20, 16, 42));
        p.setPen(QPen(kPink, qMax(1.5, size / 16.0)));
        p.drawPath(hexagon(r));
        QFont font = displayFont(qMax(7, static_cast<int>(size * 0.42)));
        p.setFont(font);
        p.setPen(kCyan);
        p.drawText(r, Qt::AlignCenter, "#1");
        icon.addPixmap(pixmap);
    }
    return icon;
}

QString styleSheet() {
    // Шрифты задаются в коде, а не здесь: свойство font в таблице стилей перекрыло бы их.
    return R"(
QWidget { color: #EDE9FF; }
QToolTip { background: #14102A; color: #EDE9FF; border: 1px solid #2E2457; padding: 4px; }
QFrame#header { background: rgba(7,6,13,150); border: none; border-bottom: 1px solid #231A45; }
QFrame#footer { background: rgba(7,6,13,205); border: none; border-top: 1px solid #231A45; }
QFrame#panel { background: rgba(14,10,30,195); border: 1px solid #231A45; }
QFrame#terminal { background: rgba(5,4,10,220); border: 1px solid #231A45; }
QFrame#statusChip { border: 1px solid #2E2457; }
QFrame#langBox { border: 1px solid #2E2457; }
QFrame#searchBox { background: rgba(7,6,13,190); border: 1px solid #2E2457; }
QFrame#tabLine { background: #231A45; border: none; }
QFrame#errBox { background: rgba(255,46,151,18); border: 1px solid rgba(255,46,151,128); }
QFrame#okBox { background: rgba(124,255,178,12); border: 1px solid rgba(124,255,178,90); }
QFrame#statBox { background: rgba(7,6,13,150); border: 1px solid #2E2457; }
QLabel#legendOk { color: #20E3FF; border: 1px solid #20E3FF; background: rgba(32,227,255,26); padding: 0 4px; }
QLabel#legendNo { color: #FF5CAE; border: 1px dashed #FF2E97; padding: 0 4px; }
QLabel#legendNone { color: #6E66A3; padding: 0 4px; }
QFrame#hint { background: rgba(32,227,255,14); border: 1px solid rgba(32,227,255,70); }
QLabel#hintIcon { color: #07060D; background: #20E3FF; border-radius: 9px; min-width: 18px; max-width: 18px; min-height: 18px; max-height: 18px; }

QPushButton { background: transparent; border: 1px solid #2E2457; color: #B3ABDB; padding: 0 16px; min-height: 36px; }
QPushButton:hover { border-color: #20E3FF; color: #FFFFFF; }
QPushButton:pressed { background: rgba(32,227,255,30); }
QPushButton:disabled { color: #3A3166; border-color: #1E1840; }
QPushButton#danger:hover { border-color: #FF2E97; color: #FF5CAE; }
QPushButton#icon { min-width: 42px; max-width: 42px; min-height: 42px; max-height: 42px; padding: 0; }
QPushButton#iconText { min-height: 42px; max-height: 42px; padding: 0 14px 0 10px; }
QPushButton#lang { border: none; min-width: 46px; max-width: 46px; min-height: 34px; padding: 0; }
QPushButton#lang:checked { background: #FF2E97; color: #07060D; }
QPushButton#tab { border: none; border-bottom: 2px solid transparent; color: #6E66A3; padding: 0 4px; min-height: 40px; }
QPushButton#tab:hover { color: #EDE9FF; }
QPushButton#tab:checked { color: #FFFFFF; border-bottom: 2px solid #20E3FF; }
QPushButton#chip { min-height: 30px; max-height: 30px; padding: 0 12px; }
QPushButton#chip:checked { border-color: #20E3FF; color: #20E3FF; background: rgba(32,227,255,22); }

QLineEdit { background: rgba(7,6,13,215); border: 1px solid #2E2457; color: #EDE9FF; padding: 0 10px;
            min-height: 36px; selection-background-color: #8B5CF6; }
QLineEdit:focus { border-color: #20E3FF; }
QLineEdit[state="err"] { border-color: #FF2E97; background: rgba(255,46,151,20); }
QLineEdit#search { border: none; background: transparent; min-height: 30px; padding: 0; }

QSpinBox { background: rgba(7,6,13,215); border: 1px solid #2E2457; color: #20E3FF; padding: 0 8px;
           min-height: 40px; min-width: 70px; selection-background-color: #8B5CF6; }
QSpinBox:focus { border-color: #20E3FF; }
QTableWidget { background: transparent; border: none; outline: 0; }
QHeaderView { background: transparent; border: none; }
QHeaderView::section { background: transparent; color: #6E66A3; border: none; padding: 0 8px; }
QTableCornerButton::section { background: transparent; border: none; }
QScrollBar:vertical { background: transparent; width: 8px; margin: 0; }
QScrollBar::handle:vertical { background: #2E2457; min-height: 30px; }
QScrollBar::handle:vertical:hover { background: #8B5CF6; }
QScrollBar::add-line, QScrollBar::sub-line { height: 0; width: 0; }
QScrollBar::add-page, QScrollBar::sub-page { background: transparent; }
QScrollBar:horizontal { height: 0; }

QMessageBox, QDialog#help { background: #0E0A1E; }
QMessageBox QLabel { color: #EDE9FF; min-width: 300px; }
QMessageBox QPushButton { min-width: 90px; }
)";
}

void darkTitleBar(QWidget* window) {
    // Атрибуты DWM: 20 - тёмная тема заголовка, 35 - цвет заголовка, 36 - цвет текста (Windows 11).
    constexpr DWORD DARK_MODE = 20;
    constexpr DWORD CAPTION_COLOR = 35;
    constexpr DWORD TEXT_COLOR = 36;
    const HWND hwnd = reinterpret_cast<HWND>(window->winId());
    const BOOL dark = TRUE;
    DwmSetWindowAttribute(hwnd, DARK_MODE, &dark, sizeof(dark));
    const COLORREF caption = RGB(kBg.red(), kBg.green(), kBg.blue());
    DwmSetWindowAttribute(hwnd, CAPTION_COLOR, &caption, sizeof(caption));
    const COLORREF text = RGB(kText.red(), kText.green(), kText.blue());
    DwmSetWindowAttribute(hwnd, TEXT_COLOR, &text, sizeof(text));
}

}  // namespace neon
