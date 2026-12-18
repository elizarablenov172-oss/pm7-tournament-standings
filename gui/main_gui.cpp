// Турнирная таблица чемпионата по спортивному программированию - оконная версия (Qt Widgets).
// Запуск: tournament_gui.exe [файл данных] [--kz]
// Без файла открывается data/participants.txt из текущей папки; --kz - казахский интерфейс.
#include <QApplication>
#include <QPalette>
#include <QStyleFactory>

#include "../lang.h"
#include "mainwindow.h"
#include "neon.h"

namespace {
const char* DEFAULT_FILE = "data/participants.txt";
}

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    QApplication::setStyle(QStyleFactory::create("Fusion"));
    QApplication::setFont(neon::bodyFont(13, QFont::Normal));

    QPalette palette;
    palette.setColor(QPalette::Window, neon::kBg);
    palette.setColor(QPalette::WindowText, neon::kText);
    palette.setColor(QPalette::Base, QColor(14, 10, 30));
    palette.setColor(QPalette::AlternateBase, QColor(22, 16, 44));
    palette.setColor(QPalette::Text, neon::kText);
    palette.setColor(QPalette::Button, QColor(22, 16, 44));
    palette.setColor(QPalette::ButtonText, neon::kText);
    palette.setColor(QPalette::Highlight, neon::kViolet);
    palette.setColor(QPalette::HighlightedText, Qt::white);
    palette.setColor(QPalette::PlaceholderText, neon::kDim);
    palette.setColor(QPalette::ToolTipBase, QColor(20, 16, 42));
    palette.setColor(QPalette::ToolTipText, neon::kText);
    QApplication::setPalette(palette);
    app.setStyleSheet(neon::styleSheet());

    QString path = DEFAULT_FILE;
    const QStringList args = QApplication::arguments();
    for (int i = 1; i < args.size(); ++i) {
        if (args[i] == "--kz") setLang(Lang::Kz);
        else path = args[i];
    }

    MainWindow window(path);
    neon::darkTitleBar(&window);
    window.show();
    return QApplication::exec();
}
