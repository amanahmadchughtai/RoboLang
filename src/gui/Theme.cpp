#include "Theme.h"

#include <QApplication>
#include <QPainter>
#include <QPalette>
#include <QPixmap>
#include <QStyleFactory>

namespace theme {

// The style of every kind of widget. This is Qt Style Sheet, it looks like CSS.
static const char* kStyleSheet = R"(
QMainWindow, QDialog, QMessageBox { background: #17181b; }
QLabel { color: #f4f5f8; }
QLabel#caption { color: #ff8a50; font-weight: bold; padding: 2px; }
QLabel#brand { color: #ffffff; font-size: 22px; font-weight: 800; padding: 0 14px 0 4px; }

QMenuBar { background: #17181b; color: #d3d5da; padding: 3px 8px; }
QMenuBar::item { background: transparent; padding: 5px 11px; border-radius: 5px; }
QMenuBar::item:selected { background: #33363c; color: #ffffff; }
QMenu { background: #26282d; color: #f4f5f8; border: 1px solid #3b3e46; padding: 5px; }
QMenu::item { padding: 6px 28px 6px 14px; border-radius: 4px; }
QMenu::item:selected { background: #d9531e; color: #ffffff; }
QMenu::separator { height: 1px; background: #3b3e46; margin: 5px 8px; }

/* The buttons look like the 3D blocks: light on top and a thick dark side below. */
QToolBar { background: #1f2125; border: none; border-bottom: 1px solid #33363c;
           padding: 8px 10px; spacing: 8px; }
QToolBar::separator { background: #3b3e46; width: 1px; margin: 6px 5px; }
QToolButton, QPushButton { color: #ffffff; font-weight: bold; padding: 7px 13px; border: none;
    border-bottom: 4px solid #2b2e34; border-radius: 8px;
    background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #5d626d, stop:1 #484c55); }
QToolButton:hover, QPushButton:hover {
    background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #6c717d, stop:1 #555a64); }
QToolButton:pressed, QPushButton:pressed { border-bottom-width: 1px; margin-top: 3px; }
QPushButton:focus { border-bottom-color: #ff8a50; }
QPushButton:disabled { background: #2b2e34; color: #7d828d; border-bottom-color: #212328; }
QToolButton#compileButton { color: #17181b; border-bottom-color: #9a9ea8;
    background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #ffffff, stop:1 #dfe1e7); }
QToolButton#simulateButton, QPushButton#runButton { border-bottom-color: #8f3210;
    background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #e8642f, stop:1 #cf4a17); }
QToolButton#simulateButton:hover, QPushButton#runButton:hover {
    background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #f2743f, stop:1 #dd5a22); }
QPushButton#runButton:disabled { background: #54301f; color: #b09a90; border-bottom-color: #3a2217; }

QPlainTextEdit, QTableWidget, QTreeWidget {
    background: #1f2125; color: #f4f5f8; border: 1px solid #3b3e46; border-radius: 8px;
    alternate-background-color: #24262b; outline: none;
    selection-background-color: #7a3417; selection-color: #ffffff; }
QTableWidget::item { padding: 2px 8px; border: none; }
QTreeWidget::item { padding: 3px 2px; }
QTableWidget::item:selected, QTreeWidget::item:selected { background: #7a3417; color: #ffffff; }
QHeaderView { background: #2b2e34; border: none; }
QHeaderView::section { background: #2b2e34; color: #d3d5da; font-weight: bold; border: none;
                       padding: 6px 8px; }

QTabWidget::pane { background: #1f2125; border: 1px solid #3b3e46; border-radius: 8px; top: -1px; }
QTabWidget QTableWidget, QTabWidget QTreeWidget { border: none; }
QTabBar::tab { background: transparent; color: #a9adb7; font-weight: bold; padding: 8px 15px;
               margin-right: 2px; border: none; border-bottom: 3px solid transparent; }
QTabBar::tab:hover { color: #ffffff; }
QTabBar::tab:selected { color: #ff8a50; border-bottom-color: #ff8a50; }

QSlider::groove:horizontal { height: 5px; background: #3b3e46; border-radius: 2px; }
QSlider::sub-page:horizontal { height: 5px; background: #d9531e; border-radius: 2px; }
QSlider::handle:horizontal { width: 14px; height: 14px; margin: -6px 0; border-radius: 8px;
                             background: #ffffff; border: 2px solid #d9531e; }

QSplitter::handle { background: transparent; }
QScrollBar { background: transparent; margin: 0; }
QScrollBar:vertical { width: 11px; }
QScrollBar:horizontal { height: 11px; }
QScrollBar::handle { background: #4b4f59; border-radius: 4px; margin: 2px; }
QScrollBar::handle:vertical { min-height: 28px; }
QScrollBar::handle:horizontal { min-width: 28px; }
QScrollBar::handle:hover { background: #6c717d; }
QScrollBar::add-line, QScrollBar::sub-line { width: 0; height: 0; }
QScrollBar::add-page, QScrollBar::sub-page { background: transparent; }

QToolTip { background: #26282d; color: #ffffff; border: 1px solid #3b3e46; padding: 5px; }
)";

// Makes a shape from points: x1, y1, x2, y2, ...
static QPolygonF shape(const QList<int>& numbers) {
    QPolygonF points;
    for (int i = 0; i + 1 < numbers.size(); i += 2) points << QPointF(numbers[i], numbers[i + 1]);
    return points;
}

// Draws an icon on a picture of 64 x 64 pixels.
QIcon icon(Icon kind, const QString& colour) {
    QPixmap pixmap(64, 64);
    pixmap.fill(Qt::transparent);
    QPainter p(&pixmap);
    p.setRenderHint(QPainter::Antialiasing);
    QColor c(colour);
    p.setPen(QPen(c, 5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));

    switch (kind) {
        case Icon::New:
            p.drawPolygon(shape({38, 8, 14, 8, 14, 56, 50, 56, 50, 20}));
            p.drawLine(32, 28, 32, 46);
            p.drawLine(23, 37, 41, 37);
            break;
        case Icon::Open:
            p.drawPolygon(shape({8, 52, 8, 14, 25, 14, 31, 22, 56, 22, 56, 52}));
            p.drawLine(8, 32, 56, 32);
            break;
        case Icon::Save:
            p.drawRoundedRect(10, 10, 44, 44, 5, 5);
            p.drawRect(22, 10, 20, 13);
            p.drawRect(19, 35, 26, 19);
            break;
        case Icon::Compile:
            p.drawPolyline(shape({12, 34, 26, 48, 53, 17}));
            break;
        case Icon::Run:
            p.setBrush(c);
            p.drawPolygon(shape({18, 12, 50, 32, 18, 52}));
            break;
        case Icon::Pause:
            p.setPen(Qt::NoPen);
            p.setBrush(c);
            p.drawRoundedRect(15, 11, 12, 42, 3, 3);
            p.drawRoundedRect(37, 11, 12, 42, 3, 3);
            break;
        case Icon::Step:
            p.setBrush(c);
            p.drawPolygon(shape({13, 14, 38, 32, 13, 50}));
            p.drawLine(50, 14, 50, 50);
            break;
        case Icon::Reset:
            p.drawArc(QRectF(12, 12, 40, 40), 60 * 16, 290 * 16);
            p.setBrush(c);
            p.drawPolygon(shape({41, 5, 43, 20, 54, 10}));
            break;
    }
    p.end();
    return QIcon(pixmap);
}

QPixmap picture(const QString& name) {
    return QPixmap(QCoreApplication::applicationDirPath() + "/images/" + name);
}

void apply(QApplication& app) {
    // Always the same dark theme, also when Windows is in light mode.
    app.setStyle(QStyleFactory::create("Fusion"));
    QPalette palette(QColor("#33363c"), QColor("#17181b"));  // Qt works out the other colours
    palette.setColor(QPalette::Base, QColor("#1f2125"));
    palette.setColor(QPalette::Text, QColor(kText));
    palette.setColor(QPalette::WindowText, QColor(kText));
    palette.setColor(QPalette::ButtonText, QColor(kText));
    palette.setColor(QPalette::PlaceholderText, QColor(kMuted));
    palette.setColor(QPalette::Highlight, QColor(kAccent));
    palette.setColor(QPalette::HighlightedText, Qt::white);
    app.setPalette(palette);
    app.setStyleSheet(kStyleSheet);
    app.setWindowIcon(QIcon(picture("logo.png")));
}

} // namespace theme
