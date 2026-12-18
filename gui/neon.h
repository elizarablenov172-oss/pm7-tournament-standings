// Оформление окна в стиле «неон»: цвета, шрифты и рисование светящихся элементов.
#pragma once

#include <QColor>
#include <QFont>
#include <QIcon>
#include <QPainterPath>
#include <QRectF>
#include <QString>

class QPainter;
class QWidget;

namespace neon {

const QColor kBg(7, 6, 13);              // фон окна
const QColor kPanel(22, 16, 44, 184);    // фон строки таблицы
const QColor kLine(35, 26, 69);          // тонкая рамка
const QColor kLine2(46, 36, 87);         // рамка полей и кнопок
const QColor kPink(255, 46, 151);        // основной акцент
const QColor kPinkSoft(255, 92, 174);
const QColor kCyan(32, 227, 255);        // решённые задачи
const QColor kViolet(139, 92, 246);
const QColor kVioletSoft(167, 139, 250);
const QColor kText(237, 233, 255);       // основной текст
const QColor kSoft(179, 171, 219);       // второстепенный текст
const QColor kMuted(125, 117, 174);      // подписи
const QColor kDim(110, 102, 163);        // заголовки колонок
const QColor kEmpty(58, 49, 102);        // «попыток не было»
const QColor kGreen(124, 255, 178);
const QColor kAmber(255, 181, 71);

QColor withAlpha(QColor color, int alpha);

QFont displayFont(int pixelSize, QFont::Weight weight = QFont::Black, qreal spacing = 0);  // заголовки
QFont monoFont(int pixelSize, bool bold = false, qreal spacing = 0);                       // числа, подписи
QFont bodyFont(int pixelSize, QFont::Weight weight = QFont::DemiBold);                     // имена

void paintBackground(QPainter& painter, const QRect& rect);          // фон с сеткой и полосами
void drawGlowRect(QPainter& painter, const QRectF& rect, const QColor& color, int layers = 4);
void drawBrackets(QPainter& painter, const QRectF& rect, const QColor& color, qreal length = 14);
void drawGlowText(QPainter& painter, const QRectF& rect, int flags, const QString& text,
                  const QColor& color, const QColor& glow);
QPainterPath hexagon(const QRectF& rect);
QPainterPath cutCorners(const QRectF& rect, qreal cut);

QIcon makeIcon(const QString& kind, const QColor& color);   // folder, save
QIcon appIcon();
QString styleSheet();
void darkTitleBar(QWidget* window);   // тёмный заголовок окна Windows

}  // namespace neon
