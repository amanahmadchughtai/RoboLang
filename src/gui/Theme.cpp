#include "Theme.h"

#include <QApplication>
#include <QPainter>
#include <QPalette>
#include <QPixmap>
#include <QStyleFactory>

namespace theme {

// The style of every kind of widget. This is Qt Style Sheet, it looks like CSS.
static const char* kStyleSheet = R"(
QMainWindow, QDialog, QMessageBox { background: #eef2f7; }

QMenuBar { background: #14213d; color: #e2e8f0; padding: 3px 8px; }
QMenuBar::item { background: transparent; padding: 5px 11px; border-radius: 5px; }
QMenuBar::item:selected { background: #2a3b61; color: #ffffff; }
QMenu { background: #ffffff; color: #1e293b; border: 1px solid #cbd5e1; padding: 5px; }
QMenu::item { padding: 6px 28px 6px 14px; border-radius: 4px; }
QMenu::item:selected { background: #e0eaff; color: #1d4ed8; }
QMenu::separator { height: 1px; background: #e2e8f0; margin: 5px 8px; }

QToolBar { background: #14213d; border: none; padding: 6px 10px 10px 10px; spacing: 6px; }
QToolBar::separator { background: #34456b; width: 1px; margin: 5px 8px; }
QToolBar QToolButton { color: #e2e8f0; background: transparent; border: none;
                       border-radius: 6px; padding: 7px 12px; }
QToolBar QToolButton:hover { background: #2a3b61; color: #ffffff; }
QToolBar QToolButton:pressed { background: #34456b; }
QToolBar QToolButton#compileButton { background: #2563eb; color: #ffffff; font-weight: bold; }
QToolBar QToolButton#compileButton:hover { background: #3b76f6; }
QToolBar QToolButton#simulateButton { background: #15803d; color: #ffffff; font-weight: bold; }
QToolBar QToolButton#simulateButton:hover { background: #1a9a4a; }
QLabel#brand { color: #ffffff; font-size: 17px; font-weight: bold; padding: 0 14px 0 4px; }

QLabel { color: #1e293b; }
QLabel#caption { color: #64748b; font-weight: bold; padding: 2px 2px; }

QPlainTextEdit, QTableWidget, QTreeWidget {
    background: #ffffff; color: #1e293b; border: 1px solid #dbe2ec; border-radius: 6px;
    selection-background-color: #cfe0ff; selection-color: #14213d; }
QTableWidget, QTreeWidget { alternate-background-color: #f7f9fc; gridline-color: #edf1f7; outline: none; }
QTableWidget::item { padding: 2px 8px; border: none; }
QTreeWidget::item { padding: 3px 2px; }
QTableWidget::item:selected, QTreeWidget::item:selected { background: #dbe8ff; color: #14213d; }
QHeaderView { background: #f1f5fa; border: none; }
QHeaderView::section { background: #f1f5fa; color: #475569; font-weight: bold; border: none;
                       border-bottom: 1px solid #dbe2ec; padding: 6px 8px; }

QTabWidget::pane { background: #ffffff; border: 1px solid #dbe2ec; border-radius: 6px; top: -1px; }
QTabWidget QTableWidget, QTabWidget QTreeWidget { border: none; }
QTabBar::tab { background: transparent; color: #64748b; padding: 8px 15px; margin-right: 2px;
               border: none; border-bottom: 3px solid transparent; }
QTabBar::tab:hover { color: #1e293b; }
QTabBar::tab:selected { color: #2563eb; border-bottom: 3px solid #2563eb; }

QPushButton { background: #ffffff; color: #1e293b; border: 1px solid #cbd5e1; border-radius: 6px;
              padding: 7px 16px; }
QPushButton:hover { background: #f1f5fa; border-color: #94a3b8; }
QPushButton:pressed { background: #e2e8f0; }
QPushButton:focus { border-color: #2563eb; }
QPushButton:disabled { background: #f4f6fa; color: #a3afc0; border-color: #e2e8f0; }
QPushButton#runButton { background: #2563eb; color: #ffffff; border-color: #2563eb; font-weight: bold; }
QPushButton#runButton:hover { background: #3b76f6; }
QPushButton#runButton:disabled { background: #b9c8e6; border-color: #b9c8e6; color: #ffffff; }

QSlider::groove:horizontal { height: 4px; background: #dbe2ec; border-radius: 2px; }
QSlider::sub-page:horizontal { height: 4px; background: #2563eb; border-radius: 2px; }
QSlider::handle:horizontal { width: 14px; height: 14px; margin: -6px 0; border-radius: 8px;
                             background: #ffffff; border: 2px solid #2563eb; }

QSplitter::handle { background: transparent; }

QScrollBar:vertical { background: transparent; width: 11px; margin: 0; }
QScrollBar:horizontal { background: transparent; height: 11px; margin: 0; }
QScrollBar::handle { background: #c3cddb; border-radius: 4px; margin: 2px; }
QScrollBar::handle:vertical { min-height: 28px; }
QScrollBar::handle:horizontal { min-width: 28px; }
QScrollBar::handle:hover { background: #94a3b8; }
QScrollBar::add-line, QScrollBar::sub-line { width: 0; height: 0; }
QScrollBar::add-page, QScrollBar::sub-page { background: transparent; }

QToolTip { background: #14213d; color: #ffffff; border: none; padding: 5px; }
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
        case Icon::Robot:
            p.drawLine(32, 8, 32, 18);
            p.drawRoundedRect(10, 18, 44, 36, 9, 9);
            p.setPen(Qt::NoPen);
            p.setBrush(c);
            p.drawEllipse(QPointF(32, 8), 5, 5);
            p.drawEllipse(QPointF(23, 33), 5, 5);
            p.drawEllipse(QPointF(41, 33), 5, 5);
            p.drawRoundedRect(22, 43, 20, 4, 2, 2);
            break;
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

void apply(QApplication& app) {
    // A fixed light theme, so the syntax colours stay readable in dark mode.
    app.setStyle(QStyleFactory::create("Fusion"));
    QPalette palette;
    palette.setColor(QPalette::Window, QColor("#eef2f7"));
    palette.setColor(QPalette::WindowText, QColor(kText));
    palette.setColor(QPalette::Base, QColor("#ffffff"));
    palette.setColor(QPalette::AlternateBase, QColor("#f7f9fc"));
    palette.setColor(QPalette::Text, QColor(kText));
    palette.setColor(QPalette::PlaceholderText, QColor(kMuted));
    palette.setColor(QPalette::Button, QColor("#ffffff"));
    palette.setColor(QPalette::ButtonText, QColor(kText));
    palette.setColor(QPalette::ToolTipBase, QColor(kNavy));
    palette.setColor(QPalette::ToolTipText, QColor("#ffffff"));
    palette.setColor(QPalette::Highlight, QColor(kAccent));
    palette.setColor(QPalette::HighlightedText, QColor("#ffffff"));
    palette.setColor(QPalette::Disabled, QPalette::Text, QColor("#a3afc0"));
    palette.setColor(QPalette::Disabled, QPalette::ButtonText, QColor("#a3afc0"));
    app.setPalette(palette);
    app.setStyleSheet(kStyleSheet);
    app.setWindowIcon(icon(Icon::Robot, kAccent));
}

} // namespace theme
