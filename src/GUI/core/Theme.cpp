#include "Theme.h"
#include <QApplication>
#include <QPalette>
#include <QSettings>
#include <QStyleFactory>
#include <QStyleHints>
#include <QtGlobal>

namespace recoverysuite::gui::core {
namespace {

struct Colors {
    QColor window, surface, alternate, text, muted, border, accent, accentHover, accentText, notice, noticeBorder, danger;
};

const Colors kLight{
    QColor("#f4f6fa"), QColor("#ffffff"), QColor("#f7f8fb"), QColor("#1c2330"), QColor("#5f6b7d"),
    QColor("#d8dee8"), QColor("#2563eb"), QColor("#1d4fd7"), QColor("#ffffff"), QColor("#eef4ff"),
    QColor("#c7d7fb"), QColor("#c62828")};
const Colors kDark{
    QColor("#14171d"), QColor("#1c2029"), QColor("#222733"), QColor("#e5e8ee"), QColor("#9aa4b5"),
    QColor("#323947"), QColor("#4c8dff"), QColor("#6aa1ff"), QColor("#0b1220"), QColor("#1a2740"),
    QColor("#2d4673"), QColor("#ff6b6b")};

bool& paletteCaptured() { static bool captured = false; return captured; }
QPalette& systemPalette() { static QPalette palette; return palette; }
bool g_dark = false;

bool systemPrefersDark() {
#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
    if (const auto* hints = QGuiApplication::styleHints())
        if (hints->colorScheme() != Qt::ColorScheme::Unknown) return hints->colorScheme() == Qt::ColorScheme::Dark;
#endif
    return systemPalette().color(QPalette::Window).lightness() < 128;
}

QPalette paletteFor(const Colors& c) {
    QPalette p;
    p.setColor(QPalette::Window, c.window);
    p.setColor(QPalette::WindowText, c.text);
    p.setColor(QPalette::Base, c.surface);
    p.setColor(QPalette::AlternateBase, c.alternate);
    p.setColor(QPalette::Text, c.text);
    p.setColor(QPalette::Button, c.surface);
    p.setColor(QPalette::ButtonText, c.text);
    p.setColor(QPalette::ToolTipBase, c.surface);
    p.setColor(QPalette::ToolTipText, c.text);
    p.setColor(QPalette::PlaceholderText, c.muted);
    p.setColor(QPalette::Highlight, c.accent);
    p.setColor(QPalette::HighlightedText, c.accentText);
    p.setColor(QPalette::Link, c.accent);
    p.setColor(QPalette::Mid, c.border);
    p.setColor(QPalette::Dark, c.border.darker(130));
    p.setColor(QPalette::Light, c.surface.lighter(110));
    for (auto role : {QPalette::WindowText, QPalette::Text, QPalette::ButtonText})
        p.setColor(QPalette::Disabled, role, c.muted);
    p.setColor(QPalette::Disabled, QPalette::Button, c.alternate);
    return p;
}

QString styleSheetFor(const Colors& c) {
    QString css = QStringLiteral(R"(
QMainWindow, QDialog { background: @window; }
QWidget { font-size: 13px; }
QMenuBar { background: @window; border-bottom: 1px solid @border; padding: 2px 6px; }
QMenuBar::item { padding: 5px 10px; border-radius: 6px; }
QMenuBar::item:selected { background: @alternate; }
QMenu { background: @surface; border: 1px solid @border; border-radius: 8px; padding: 6px; }
QMenu::item { padding: 6px 22px 6px 14px; border-radius: 6px; }
QMenu::item:selected { background: @accent; color: @accentText; }
QMenu::separator { height: 1px; background: @border; margin: 5px 8px; }
QStatusBar { background: @surface; border-top: 1px solid @border; color: @muted; }
QStatusBar QLabel { padding: 3px 6px; color: @muted; }

QPushButton {
    background: @surface; color: @text; border: 1px solid @border; border-radius: 8px;
    padding: 8px 16px; min-height: 18px;
}
QPushButton:hover { border-color: @accent; }
QPushButton:pressed { background: @alternate; }
QPushButton:checked { background: @notice; border-color: @noticeBorder; }
QPushButton:disabled { color: @muted; background: @alternate; border-color: @border; }
QPushButton[role="primary"] { background: @accent; color: @accentText; border: 1px solid @accent; font-weight: 600; padding: 9px 22px; }
QPushButton[role="primary"]:hover { background: @accentHover; border-color: @accentHover; }
QPushButton[role="primary"]:disabled { background: @border; border-color: @border; color: @muted; }
QPushButton[role="danger"] { color: @danger; }
QPushButton[role="danger"]:hover { border-color: @danger; }
QPushButton[role="danger"]:disabled { color: @muted; border-color: @border; }
QPushButton[role="link"] { border: none; background: transparent; color: @accent; padding: 4px 2px; text-align: left; }
QPushButton[role="link"]:hover { text-decoration: underline; }

QLineEdit, QComboBox, QPlainTextEdit, QTextBrowser {
    background: @surface; border: 1px solid @border; border-radius: 8px; padding: 6px 8px;
    selection-background-color: @accent; selection-color: @accentText;
}
QLineEdit:focus, QComboBox:focus, QPlainTextEdit:focus { border-color: @accent; }
QComboBox::drop-down { border: none; width: 24px; }
QComboBox QAbstractItemView { background: @surface; border: 1px solid @border; selection-background-color: @accent; selection-color: @accentText; }
QCheckBox { spacing: 8px; }

QTreeWidget, QListWidget {
    background: @surface; alternate-background-color: @alternate; border: 1px solid @border;
    border-radius: 10px; padding: 4px; outline: none;
}
QTreeWidget::item, QListWidget::item { padding: 7px 6px; }
QTreeWidget::item:hover, QListWidget::item:hover { background: @alternate; }
QTreeView, QListView { selection-background-color: @accent; selection-color: @accentText; show-decoration-selected: 1; }
QHeaderView { background: transparent; }
QHeaderView::section {
    background: @surface; color: @muted; border: none; border-bottom: 1px solid @border;
    padding: 8px 6px; font-weight: 600; text-transform: uppercase; font-size: 11px;
}

QGroupBox {
    background: @surface; border: 1px solid @border; border-radius: 10px;
    margin-top: 18px; padding: 16px 12px 12px 12px; font-weight: 600;
}
QGroupBox::title { subcontrol-origin: margin; left: 12px; padding: 0 4px; color: @muted; }

QProgressBar {
    background: @alternate; border: 1px solid @border; border-radius: 9px;
    text-align: center; min-height: 18px; color: @text; font-weight: 600;
}
QProgressBar::chunk { background: @accent; border-radius: 8px; }

QScrollBar:vertical { background: transparent; width: 10px; margin: 2px; }
QScrollBar::handle:vertical { background: @border; border-radius: 4px; min-height: 30px; }
QScrollBar::handle:vertical:hover { background: @muted; }
QScrollBar:horizontal { background: transparent; height: 10px; margin: 2px; }
QScrollBar::handle:horizontal { background: @border; border-radius: 4px; min-width: 30px; }
QScrollBar::add-line, QScrollBar::sub-line { width: 0; height: 0; }

QLabel[role="heading"] { font-size: 24px; font-weight: 700; color: @text; padding: 2px 0; }
QLabel[role="subheading"] { font-size: 16px; font-weight: 600; color: @text; padding: 4px 0; }
QLabel[role="hint"] { color: @muted; }
QLabel[role="notice"] {
    background: @notice; border: 1px solid @noticeBorder; border-radius: 8px; padding: 10px 12px; color: @text;
}
QLabel[role="status"] { color: @muted; padding: 4px 0; }
QLabel[role="metric"] { background: @alternate; border: 1px solid @border; border-radius: 8px; padding: 6px 10px; }

QFrame#stepBar { background: @surface; border: 1px solid @border; border-radius: 12px; }
QLabel[step="todo"]   { color: @muted; padding: 6px 12px; border-radius: 14px; }
QLabel[step="active"] { color: @accentText; background: @accent; padding: 6px 12px; border-radius: 14px; font-weight: 700; }
QLabel[step="done"]   { color: @accent; padding: 6px 12px; border-radius: 14px; font-weight: 600; }
QLabel[role="stepArrow"] { color: @border; font-size: 16px; }
QLabel#brand { font-size: 15px; font-weight: 700; color: @text; }
QLabel#brandMark {
    background: @accent; color: @accentText; border-radius: 8px; font-weight: 800;
    min-width: 30px; max-width: 30px; min-height: 30px; max-height: 30px; qproperty-alignment: AlignCenter;
}
QLabel#readOnlyBadge {
    color: @accent; background: @notice; border: 1px solid @noticeBorder; border-radius: 11px;
    padding: 3px 10px; font-size: 11px; font-weight: 700;
}
)");
    const std::pair<const char*, QColor> tokens[] = {
        {"@window", c.window}, {"@surface", c.surface}, {"@alternate", c.alternate}, {"@text", c.text},
        {"@muted", c.muted}, {"@border", c.border}, {"@accentHover", c.accentHover}, {"@accentText", c.accentText},
        {"@accent", c.accent}, {"@noticeBorder", c.noticeBorder}, {"@notice", c.notice}, {"@danger", c.danger}};
    // Longer tokens first so "@accent" does not clobber "@accentHover".
    for (const auto& [token, color] : tokens) css.replace(QString::fromLatin1(token), color.name());
    return css;
}

}  // namespace

void Theme::apply(Mode mode) {
    auto* app = qobject_cast<QApplication*>(QCoreApplication::instance());
    if (!app) return;
    if (!paletteCaptured()) { systemPalette() = QApplication::palette(); paletteCaptured() = true; }
    QApplication::setStyle(QStyleFactory::create("Fusion"));
    g_dark = mode == Mode::Dark || (mode == Mode::System && systemPrefersDark());
    const auto& colors = g_dark ? kDark : kLight;
    QApplication::setPalette(paletteFor(colors));
    app->setStyleSheet(styleSheetFor(colors));
}

Theme::Mode Theme::saved() {
    const auto value = QSettings().value("ui/theme", "system").toString();
    if (value == "light") return Mode::Light;
    if (value == "dark") return Mode::Dark;
    return Mode::System;
}

void Theme::choose(Mode mode) {
    QSettings().setValue("ui/theme", mode == Mode::Light ? "light" : mode == Mode::Dark ? "dark" : "system");
    apply(mode);
}

bool Theme::isDark() { return g_dark; }

QString Theme::name(Mode mode) {
    switch (mode) {
    case Mode::Light: return QObject::tr("Light");
    case Mode::Dark: return QObject::tr("Dark");
    default: return QObject::tr("Match system");
    }
}

}
