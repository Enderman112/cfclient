#pragma once

#include <QApplication>

namespace Theme {

enum class Mode {
    Dark,
    Light,
};

namespace {
Mode g_mode = Mode::Dark;
}

inline Mode currentMode()
{
    return g_mode;
}

inline void setMode(Mode m)
{
    g_mode = m;
}

inline bool isDark()
{
    return g_mode == Mode::Dark;
}

inline QString qss(Mode m)
{
    const bool dark = (m == Mode::Dark);
    const QString bg = dark ? QStringLiteral("#17191c") : QStringLiteral("#f5f6f8");
    const QString panel = dark ? QStringLiteral("#1f2226") : QStringLiteral("#ffffff");
    const QString input = dark ? QStringLiteral("#1c1f23") : QStringLiteral("#ffffff");
    const QString card = dark ? QStringLiteral("#1a1d21") : QStringLiteral("#fafbfc");
    const QString sidebar = dark ? QStringLiteral("#131518") : QStringLiteral("#eef0f3");
    const QString head = dark ? QStringLiteral("#23272d") : QStringLiteral("#eef0f3");
    const QString border = dark ? QStringLiteral("#2c3036") : QStringLiteral("#d9dde3");
    const QString border2 = dark ? QStringLiteral("#363b42") : QStringLiteral("#c8cdd4");
    const QString text = dark ? QStringLiteral("#d7dae0") : QStringLiteral("#1f2328");
    const QString sub = dark ? QStringLiteral("#a7adb6") : QStringLiteral("#6b7280");
    const QString faint = dark ? QStringLiteral("#8b949e") : QStringLiteral("#6b7280");
    const QString btn = dark ? QStringLiteral("#262a30") : QStringLiteral("#ffffff");
    const QString btnHover = dark ? QStringLiteral("#2f343b") : QStringLiteral("#f0f2f5");
    const QString altRow = dark ? QStringLiteral("#20242a") : QStringLiteral("#f3f4f6");

    return QStringLiteral(R"(
* {
    font-family: "PingFang SC", "Microsoft YaHei", "Segoe UI", "Helvetica Neue", sans-serif;
    font-size: 13px;
}
QWidget { color: %9; }

QMainWindow, QDialog { background-color: %1; }

QMenuBar { background-color: %4; color: %9; border-bottom: 1px solid %7; padding: 2px; }
QMenuBar::item { background: transparent; padding: 5px 12px; border-radius: 4px; }
QMenuBar::item:selected { background: %8; }
QMenu { background-color: %2; color: %9; border: 1px solid %7; padding: 4px; }
QMenu::item { padding: 6px 26px 6px 16px; border-radius: 4px; }
QMenu::item:selected { background-color: #f6821f; color: #ffffff; }
QMenu::separator { height: 1px; background: %7; margin: 4px 8px; }

#Sidebar { background-color: %4; border-right: 1px solid %7; outline: none; padding: 4px; }
#Sidebar::item { padding: 10px 12px; margin: 2px 4px; border-radius: 6px; color: %10; }
#Sidebar::item:hover { background-color: %13; }
#Sidebar::item:selected {
    background-color: rgba(246, 130, 31, 0.16);
    color: #ff8c33;
    border-left: 3px solid #f6821f;
}
#SidebarTitle { color: #f6821f; font-size: 16px; font-weight: bold; padding: 8px 6px 10px 6px; }

QLabel { background: transparent; }
QFormLayout > QLabel { color: %10; }

QTabWidget::pane { border: 1px solid %7; border-radius: 6px; background-color: %1; top: -1px; }
QTabBar::tab { background: transparent; color: %10; padding: 7px 16px; margin-right: 2px; border-top-left-radius: 6px; border-top-right-radius: 6px; }
QTabBar::tab:hover:!selected { background-color: %13; }
QTabBar::tab:selected { background-color: #f6821f; color: #ffffff; }

QPushButton {
    background-color: %11;
    border: 1px solid %8;
    border-radius: 6px;
    padding: 6px 14px;
    color: %9;
}
QPushButton:hover { background-color: %12; border-color: %16; }
QPushButton:pressed { background-color: %15; }
QPushButton:disabled { color: %14; background-color: %15; border-color: %7; }
QPushButton#Primary { background-color: #f6821f; border: 1px solid #f6821f; color: #ffffff; font-weight: bold; }
QPushButton#Primary:hover { background-color: #ff8c33; }
QPushButton#Primary:pressed { background-color: #d97312; }

QLineEdit, QSpinBox, QComboBox {
    background-color: %3;
    border: 1px solid %8;
    border-radius: 6px;
    padding: 6px 8px;
    color: %9;
    selection-background-color: #f6821f;
    selection-color: #ffffff;
}
QLineEdit:focus, QSpinBox:focus, QComboBox:focus { border-color: #f6821f; }
QLineEdit:disabled, QSpinBox:disabled, QComboBox:disabled { color: %14; background-color: %6; }
QComboBox::drop-down { border: none; width: 24px; }
QComboBox::down-arrow {
    image: none;
    border-left: 5px solid transparent;
    border-right: 5px solid transparent;
    border-top: 6px solid %10;
    margin-right: 8px;
}
QComboBox QAbstractItemView { background-color: %2; border: 1px solid %7; color: %9; selection-background-color: #f6821f; selection-color: #ffffff; }
QSpinBox::up-button, QSpinBox::down-button { background-color: %11; border: none; width: 18px; }
QSpinBox::up-arrow { image: none; border-left: 4px solid transparent; border-right: 4px solid transparent; border-bottom: 5px solid %10; }
QSpinBox::down-arrow { image: none; border-left: 4px solid transparent; border-right: 4px solid transparent; border-top: 5px solid %10; }

QCheckBox { color: %9; spacing: 7px; }
QCheckBox::indicator { width: 16px; height: 16px; border: 1px solid %16; border-radius: 4px; background-color: %3; }
QCheckBox::indicator:hover { border-color: #f6821f; }
QCheckBox::indicator:checked { background-color: #f6821f; border-color: #f6821f; }
QCheckBox:disabled { color: %14; }

QGroupBox { border: 1px solid %7; border-radius: 8px; margin-top: 12px; padding: 10px 8px 8px 8px; background-color: %6; }
QGroupBox::title { subcontrol-origin: margin; left: 12px; padding: 0 4px; color: %10; }

QTableWidget, QTableView {
    background-color: %3;
    alternate-background-color: %17;
    border: 1px solid %7;
    border-radius: 6px;
    gridline-color: transparent;
    color: %9;
    selection-background-color: rgba(246, 130, 31, 0.25);
    selection-color: #ffffff;
}
QHeaderView::section { background-color: %5; color: %10; border: none; border-bottom: 1px solid %7; padding: 7px 8px; font-weight: bold; }
QTableCornerButton::section { background-color: %5; border: none; }

QScrollBar:vertical { background: transparent; width: 10px; margin: 0; }
QScrollBar::handle:vertical { background: %16; border-radius: 5px; min-height: 30px; }
QScrollBar::handle:vertical:hover { background: %15; }
QScrollBar:horizontal { background: transparent; height: 10px; }
QScrollBar::handle:horizontal { background: %16; border-radius: 5px; min-width: 30px; }
QScrollBar::handle:horizontal:hover { background: %15; }
QScrollBar::add-line, QScrollBar::sub-line { width: 0; height: 0; }
QScrollBar::add-page, QScrollBar::sub-page { background: transparent; }

QSplitter::handle { background-color: %7; }
QSplitter::handle:horizontal { width: 1px; }
QSplitter::handle:vertical { height: 1px; }

QStatusBar { background-color: %4; color: %10; border-top: 1px solid %7; }
QStatusBar::item { border: none; }

QToolTip { background-color: %2; color: %9; border: 1px solid #f6821f; padding: 6px 8px; border-radius: 4px; }

QMessageBox { background-color: %1; }
QDialogButtonBox QPushButton { min-width: 70px; }
)")
        .arg(bg, panel, input, sidebar, head, card, border, border2, text)
        .arg(sub, btn, btnHover,
             dark ? QStringLiteral("#22262b") : QStringLiteral("#e5e8ec"), faint,
             dark ? QStringLiteral("#1e2126") : QStringLiteral("#eceef1"),
             dark ? QStringLiteral("#454b54") : QStringLiteral("#c2c8d0"), altRow);
}

inline void apply(QApplication &app, Mode m)
{
    setMode(m);
    app.setStyleSheet(qss(m));
}

} // namespace Theme
