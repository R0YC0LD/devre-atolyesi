#include "ui/Theme.h"

#include <QDir>
#include <QImage>
#include <QPainter>
#include <QPixmap>
#include <QStandardPaths>
#include <QStringList>

namespace {

Theme makeLight()
{
    Theme t;
    t.window = "#E7EBE7";
    t.panel = "#EEF1EC";
    t.header = "#DBE2DD";
    t.field = "#FBFCF8";
    t.border = "#B4BEB7";
    t.canvas = "#F4F3EB";
    t.gridFine = "#E4E5DD";
    t.gridMajor = "#C2CAC2";
    t.frame = "#9BAAA2";
    t.ink = "#253238";
    t.inkMuted = "#5A696E";
    t.wire = "#285F60";
    t.part = "#88493D";
    t.selection = "#276B85";
    t.success = "#3B6F47";
    t.warning = "#8F5C14";
    t.error = "#B23D35";
    t.instrumentFace = "#284C47";
    t.instrumentReadout = "#D0E8AA";
    t.instrumentMuted = "#9DB7AE";
    t.titlebar = "#294E59";
    t.titlebarText = "#F6F7F3";
    t.accent = "#2F6964";
    t.accentText = "#FFFFFF";
    t.raisedTop = "#F8F9F5";
    t.raisedBottom = "#DCE2DC";
    t.hoverTop = "#FFFFFF";
    t.hoverBottom = "#E4EAE3";
    t.sunkenTop = "#C9D2CA";
    t.sunkenBottom = "#E5E9E2";
    t.onTop = "#C5D5CE";
    t.onBottom = "#DDE7DF";
    t.edgeLight = "#FFFFFF";
    t.edgeDark = "#A3AEA6";
    t.edgeDarkHover = "#8E9E94";
    t.edgeSunken = "#87968C";
    t.accentTop = "#3C7D77";
    t.accentBottom = "#2A5D58";
    t.accentEdge = "#1E4743";
    t.tabTop = "#E3E8E3";
    t.tabBottom = "#D3DAD4";
    return t;
}

Theme makeDark()
{
    Theme t;
    t.window = "#232C2D";
    t.panel = "#293334";
    t.header = "#323E3F";
    t.field = "#1D2526";
    t.border = "#465455";
    t.canvas = "#1E2627";
    t.gridFine = "#262F30";
    t.gridMajor = "#364344";
    t.frame = "#5C6E6C";
    t.ink = "#E3E7E0";
    t.inkMuted = "#A3B1AE";
    t.wire = "#82BFB5";
    t.part = "#DBA28C";
    t.selection = "#74B4D1";
    t.success = "#86C191";
    t.warning = "#DDAA60";
    t.error = "#EA8A81";
    t.instrumentFace = "#17332F";
    t.instrumentReadout = "#D0E8AA";
    t.instrumentMuted = "#9DB7AE";
    t.titlebar = "#1C3B44";
    t.titlebarText = "#F6F7F3";
    t.accent = "#3B7C76";
    t.accentText = "#FFFFFF";
    t.raisedTop = "#3E4946";
    t.raisedBottom = "#2E3835";
    t.hoverTop = "#4A5651";
    t.hoverBottom = "#37423E";
    t.sunkenTop = "#232C29";
    t.sunkenBottom = "#323D39";
    t.onTop = "#2C4842";
    t.onBottom = "#3A5C53";
    t.edgeLight = "#56615B";
    t.edgeDark = "#171F1C";
    t.edgeDarkHover = "#111815";
    t.edgeSunken = "#111815";
    t.accentTop = "#468A83";
    t.accentBottom = "#326962";
    t.accentEdge = "#1B3E3A";
    t.tabTop = "#2D3738";
    t.tabBottom = "#262F30";
    t.dark = true;
    return t;
}

// Stil sayfası resimleri yalnız dosyadan okuyabildiği için küçük işaretler kullanıcı klasörüne çizilir.
void drawIndicators(const Theme& t)
{
    const QDir dir(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QStringLiteral("/isaretler"));
    dir.mkpath(QStringLiteral("."));
    const QString suffix = t.dark ? QStringLiteral("-koyu") : QString();
    auto draw = [&](const QString& name, const QColor& color, std::initializer_list<QPolygonF> lines) {
        for (int scale : {1, 2}) {
            QPixmap px(16 * scale, 16 * scale);
            px.fill(Qt::transparent);
            QPainter p(&px);
            p.setRenderHint(QPainter::Antialiasing);
            p.scale(scale, scale);
            p.setPen(QPen(color, 1.5, Qt::SolidLine, Qt::FlatCap, Qt::MiterJoin));
            for (const QPolygonF& l : lines) p.drawPolyline(l);
            p.end();
            px.save(dir.filePath(name + suffix + (scale == 2 ? QStringLiteral("@2x.png") : QStringLiteral(".png"))));
        }
    };
    // Kağıt greni: yüzeyin düz baskı gibi durmaması için çok düşük opaklıkta sabit tohumlu nokta deseni.
    QImage grain(96, 96, QImage::Format_ARGB32_Premultiplied);
    grain.fill(Qt::transparent);
    quint32 seed = 0x2F6964u;
    for (int y = 0; y < grain.height(); ++y)
        for (int x = 0; x < grain.width(); ++x) {
            seed = seed * 1664525u + 1013904223u;
            const int n = int(seed >> 24);
            if (n < 52) grain.setPixelColor(x, y, QColor(t.dark ? 0 : 40, t.dark ? 0 : 55, t.dark ? 0 : 50, t.dark ? 26 : 11));
            else if (n > 214) grain.setPixelColor(x, y, QColor(255, 255, 255, t.dark ? 6 : 34));
        }
    grain.save(dir.filePath(QStringLiteral("doku") + suffix + QStringLiteral(".png")));
    draw(QStringLiteral("asagi"), t.inkMuted, {{{4, 6}, {8, 10}, {12, 6}}});
    draw(QStringLiteral("kapat"), t.inkMuted, {{{4.5, 4.5}, {11.5, 11.5}}, {{11.5, 4.5}, {4.5, 11.5}}});
    draw(QStringLiteral("onay"), t.accentText, {{{3.5, 8.5}, {6.5, 11.5}, {12.5, 4.5}}});
    QDir::setSearchPaths(QStringLiteral("isaret"), {dir.path()});
}

const Theme kLight = makeLight();
const Theme kDark = makeDark();
const Theme* active = &kLight;

}

const Theme& Theme::current() { return *active; }
const Theme& Theme::light() { return kLight; }
void Theme::setDark(bool dark) { active = dark ? &kDark : &kLight; }

LightThemeScope::LightThemeScope() : dark_(Theme::current().dark) { Theme::setDark(false); }
LightThemeScope::~LightThemeScope() { Theme::setDark(dark_); }

QFont Theme::uiFont(int pixelSize, QFont::Weight weight)
{
    QFont f(QStringLiteral("Segoe UI"));
    f.setPixelSize(pixelSize);
    f.setWeight(weight);
    return f;
}

QFont Theme::digitFont(int pixelSize)
{
    QFont f(QStringList{QStringLiteral("Consolas"), QStringLiteral("Courier New")});
    f.setPixelSize(pixelSize);
    return f;
}

QColor Theme::trace(int i)
{
    static const QColor light[] = {"#1F6F8B", "#B4531B", "#3F7A3A", "#8A4A7D", "#6B5B12", "#4A4F57"};
    static const QColor dark[] = {"#7CC0DA", "#EFA06C", "#93CB8C", "#D7A3CB", "#D6C46A", "#C3C9CF"};
    return (active->dark ? dark : light)[i % 6];
}

Qt::PenStyle Theme::traceStyle(int i)
{
    static const Qt::PenStyle styles[] = {Qt::SolidLine, Qt::DashLine, Qt::DashDotLine, Qt::DotLine};
    return styles[i % 4];
}

QString Theme::styleSheet()
{
    const Theme& t = *active;
    drawIndicators(t);
    QString css = QStringLiteral(R"(
QWidget { color: @ink; font-family: "Segoe UI"; font-size: 13px; }
QMainWindow, QDialog, QMessageBox { background: @window; }
QMainWindow::separator { background: @border; width: 3px; height: 3px; }
QMainWindow::separator:hover { background: @selection; }
QWidget#ustSerit { background-color: @panel; background-image: url(isaret:doku@mod.png); border-bottom: 1px solid @eDark; }
QMenuBar { background: transparent; border: 0; padding: 0 2px; }
QMenuBar::item { padding: 5px 7px; background: transparent; border: 1px solid transparent; border-radius: 2px; }
QMenuBar::item:selected { background: @gHover; border-color: @eLight @eHover @eHover @eLight; }
QMenuBar::item:pressed { background: @gSunken; border-color: @eSunken @eLight @eLight @eSunken; }
QMenu { background: @field; border: 1px solid @eDark; padding: 4px 0; }
QMenu::item { padding: 5px 28px 5px 30px; }
QMenu::item:selected { background: @header; }
QMenu::item:disabled { color: @inkMuted; }
QMenu::separator { height: 1px; background: @border; margin: 4px 8px; }
QMenu::icon { left: 8px; }
QToolBar { background: transparent; border: 0; spacing: 2px; padding: 3px 4px; }
QToolBar::separator { background: @border; width: 1px; margin: 5px 5px; }
QToolBar QToolButton { padding: 2px 4px; min-height: 18px; }
QToolButton { background: transparent; border: 1px solid transparent; border-radius: 3px; padding: 4px 7px; min-height: 20px; }
QToolButton:hover { background: @gHover; border-color: @eLight @eHover @eHover @eLight; }
QToolButton:pressed { background: @gSunken; border-color: @eSunken @eLight @eLight @eSunken; padding-top: 5px; padding-bottom: 3px; }
QToolButton:checked { background: @gOn; border-color: @eSunken @eLight @eLight @eSunken; }
QToolButton:checked:hover { border-color: @eSunken @selection @selection @eSunken; }
QToolButton:focus, QPushButton:focus { border: 1px solid @selection; }
QToolButton:disabled { color: @inkMuted; }
QToolButton#calistir { background: @gAccent; color: @accentText; border: 1px solid @eAccent; border-top-color: @accentTop; font-weight: 600; padding: 2px 12px; }
QToolButton#calistir:hover { background: @accent; }
QToolButton#calistir:pressed { background: @accentBottom; border-top-color: @eAccent; padding-top: 3px; padding-bottom: 1px; }
QToolButton#calistir:focus { border: 1px solid @ink; }
QToolButton#calistir:disabled { background: @gRaised; color: @inkMuted; border-color: @eLight @eDark @eDark @eLight; }
QPushButton { background: @gRaised; border: 1px solid @eDark; border-top-color: @eLight; border-left-color: @eLight; border-radius: 3px; padding: 5px 14px; min-height: 18px; }
QPushButton:hover { background: @gHover; border-right-color: @eHover; border-bottom-color: @eHover; }
QPushButton:pressed { background: @gSunken; border-color: @eSunken @eLight @eLight @eSunken; padding-top: 6px; padding-bottom: 4px; }
QPushButton:checked { background: @gOn; border-color: @eSunken @eLight @eLight @eSunken; font-weight: 600; }
QPushButton:disabled { color: @inkMuted; background: @window; border-color: @border; }
QPushButton:default { border-right-color: @accent; border-bottom-color: @accent; }
QLineEdit, QComboBox, QPlainTextEdit, QTextEdit, QTextBrowser, QListWidget, QTreeWidget, QTableWidget {
  background: @field; border: 1px solid @border; border-top-color: @eSunken; border-radius: 2px; selection-background-color: @selection; selection-color: @accentText; }
QLineEdit, QComboBox { padding: 3px 7px; min-height: 19px; }
QComboBox:!editable { background: @gRaised; border: 1px solid @eDark; border-top-color: @eLight; border-left-color: @eLight; border-radius: 3px; }
QComboBox:!editable:hover { background: @gHover; border-right-color: @eHover; border-bottom-color: @eHover; }
QComboBox:!editable:on { background: @gSunken; border-color: @eSunken @eLight @eLight @eSunken; }
QLineEdit:focus, QComboBox:focus, QTreeWidget:focus, QListWidget:focus, QTableWidget:focus { border: 1px solid @selection; }
QLineEdit[hatali="true"] { border: 2px solid @error; padding: 2px 6px; }
QLineEdit:disabled, QComboBox:disabled { color: @inkMuted; background: @window; }
QComboBox::drop-down { border: 0; border-left: 1px solid @border; width: 22px; margin: 3px 0; }
QComboBox::down-arrow { image: url(isaret:asagi@mod.png); width: 16px; height: 16px; }
QComboBox QAbstractItemView { background: @field; border: 1px solid @eDark; selection-background-color: @header; selection-color: @ink; outline: 0; }
QTreeWidget, QListWidget { outline: 0; }
QTreeWidget::item, QListWidget::item { padding: 3px 4px; border: 1px solid transparent; }
QTreeWidget::item:hover, QListWidget::item:hover { background: @panel; }
QTreeWidget::item:selected, QListWidget::item:selected { background: @gOn; color: @ink; border: 1px solid @selection; }
QTreeWidget#kitaplik { background: @panel; border: 0; border-top: 1px solid @border; }
QTreeWidget#kitaplik::item:hover { background: @header; }
QHeaderView::section { background: @gHead; border: 0; border-right: 1px solid @border; border-bottom: 1px solid @eDark; padding: 4px 8px; font-weight: 600; }
QTabWidget::pane { border: 0; border-top: 1px solid @eDark; }
QTabBar { background: @window; }
QTabBar::tab { background: @gTab; padding: 4px 12px 3px 12px; margin: 2px 1px 0 0; border: 1px solid @border; border-top-color: @eLight; border-bottom: 1px solid @eDark; border-top-left-radius: 3px; border-top-right-radius: 3px; color: @inkMuted; min-height: 18px; }
QTabBar::tab:hover { background: @gHover; color: @ink; }
QTabBar::tab:selected { background: @field; color: @ink; border-color: @eDark; border-top: 2px solid @accent; border-bottom: 1px solid @field; margin-top: 0; font-weight: 600; }
QTabBar::tab:focus { color: @selection; }
QTabBar::close-button { image: url(isaret:kapat@mod.png); subcontrol-position: right; border-radius: 2px; }
QTabBar::close-button:hover { background: @border; }
QTabBar#kitaplikSekmesi::tab { margin: 0; border-radius: 0; border-left: 0; border-top: 1px solid @eLight; }
QTabBar#kitaplikSekmesi::tab:selected { border-top: 2px solid @accent; }
QLabel#calisma { background: @field; border: 1px solid @border; border-top-color: @eSunken; border-radius: 2px; padding: 6px 8px; }
QLabel#kitaplikAciklama { background: @field; border-top: 1px solid @border; font-size: 12px; }
QStatusBar { background-color: @header; background-image: url(isaret:doku@mod.png); border-top: 1px solid @eDark; min-height: 27px; }
QStatusBar::item { border: 0; }
QStatusBar QLabel { padding: 0 8px; font-size: 12px; border-left: 1px solid @border; }
QLabel#panelBasligi { background: @gHead; border-top: 1px solid @eLight; border-bottom: 1px solid @eDark; font-size: 11px; font-weight: 600; color: @ink; padding: 0 12px; }
QToolButton#bolumBasligi { background: @gHead; border: 0; border-top: 1px solid @eLight; border-bottom: 1px solid @eDark; border-radius: 0; font-size: 11px; font-weight: 600; color: @ink; padding: 0 8px; text-align: left; }
QToolButton#bolumBasligi:hover { background: @gHover; }
QToolButton#bolumBasligi:focus { border: 1px solid @selection; }
QLabel#bolum { font-size: 11px; font-weight: 600; color: @inkMuted; padding-top: 4px; }
QLabel#ikincil { color: @inkMuted; font-size: 12px; }
QLabel#hata { color: @error; font-size: 12px; }
QLabel#kimlik { font-size: 14px; font-weight: 600; }
QWidget#panel, QScrollArea#panel > QWidget > QWidget { background-color: @panel; background-image: url(isaret:doku@mod.png); }
QScrollArea#panel { background: @panel; }
QScrollArea { border: 0; }
QFrame#cizgi { background: @border; max-height: 1px; border: 0; border-bottom: 1px solid @eLight; }
QCheckBox { spacing: 7px; }
QCheckBox::indicator { width: 14px; height: 14px; border: 1px solid @inkMuted; border-top-color: @eSunken; border-radius: 2px; background: @field; }
QCheckBox::indicator:hover { border-color: @selection; }
QCheckBox::indicator:checked { background: @gAccent; border-color: @eAccent; image: url(isaret:onay@mod.png); }
QCheckBox::indicator:disabled { border-color: @border; }
QCheckBox:focus { color: @selection; }
QToolTip { background: @field; color: @ink; border: 1px solid @eDark; padding: 4px 6px; font-size: 12px; }
QScrollBar:vertical { background: @panel; width: 12px; margin: 0; border-left: 1px solid @border; }
QScrollBar:horizontal { background: @panel; height: 12px; margin: 0; border-top: 1px solid @border; }
QScrollBar::handle { border: 1px solid @eDark; border-top-color: @eLight; border-left-color: @eLight; border-radius: 2px; margin: 1px; }
QScrollBar::handle:vertical { background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 @raisedTop, stop:1 @raisedBottom); min-height: 28px; }
QScrollBar::handle:horizontal { background: @gRaised; min-width: 28px; }
QScrollBar::handle:hover { border-right-color: @eHover; border-bottom-color: @eHover; }
QAbstractScrollArea::corner { background: @panel; border: 0; }
QTableWidget { alternate-background-color: @panel; }
QTableWidget::item { padding: 0 6px; }
QScrollBar::add-line, QScrollBar::sub-line { width: 0; height: 0; }
QScrollBar::add-page, QScrollBar::sub-page { background: transparent; }
)");
    auto grad = [](const QColor& top, const QColor& bottom) {
        return QStringLiteral("qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 %1, stop:1 %2)").arg(top.name(), bottom.name());
    };
    const QList<QPair<QString, QString>> gradients{
        {QStringLiteral("@gRaised"), grad(t.raisedTop, t.raisedBottom)}, {QStringLiteral("@gHover"), grad(t.hoverTop, t.hoverBottom)},
        {QStringLiteral("@gSunken"), grad(t.sunkenTop, t.sunkenBottom)}, {QStringLiteral("@gOn"), grad(t.onTop, t.onBottom)},
        {QStringLiteral("@gAccent"), grad(t.accentTop, t.accentBottom)}, {QStringLiteral("@gTab"), grad(t.tabTop, t.tabBottom)},
        {QStringLiteral("@gHead"), grad(t.header.lighter(t.dark ? 112 : 103), t.header.darker(t.dark ? 104 : 103))},
        {QStringLiteral("@eLight"), t.edgeLight.name()}, {QStringLiteral("@eDark"), t.edgeDark.name()},
        {QStringLiteral("@eHover"), t.edgeDarkHover.name()}, {QStringLiteral("@eSunken"), t.edgeSunken.name()},
        {QStringLiteral("@eAccent"), t.accentEdge.name()}, {QStringLiteral("@raisedTop"), t.raisedTop.name()},
        {QStringLiteral("@raisedBottom"), t.raisedBottom.name()}, {QStringLiteral("@accentTop"), t.accentTop.name()},
        {QStringLiteral("@accentBottom"), t.accentBottom.name()}};
    for (const auto& [token, value] : gradients) css.replace(token, value);
    const QList<QPair<QString, QColor>> tokens{
        {QStringLiteral("@accentText"), t.accentText}, {QStringLiteral("@accent"), t.accent},
        {QStringLiteral("@inkMuted"), t.inkMuted},     {QStringLiteral("@ink"), t.ink},
        {QStringLiteral("@window"), t.window},         {QStringLiteral("@panel"), t.panel},
        {QStringLiteral("@header"), t.header},         {QStringLiteral("@field"), t.field},
        {QStringLiteral("@border"), t.border},         {QStringLiteral("@selection"), t.selection},
        {QStringLiteral("@titlebar"), t.titlebar},     {QStringLiteral("@error"), t.error}};
    css.replace(QStringLiteral("@mod"), t.dark ? QStringLiteral("-koyu") : QString());
    for (const auto& [token, color] : tokens) css.replace(token, color.name());
    return css;
}

QPalette Theme::palette()
{
    const Theme& t = *active;
    QPalette p(t.window);
    p.setColor(QPalette::Window, t.window);
    p.setColor(QPalette::WindowText, t.ink);
    p.setColor(QPalette::Base, t.field);
    p.setColor(QPalette::AlternateBase, t.panel);
    p.setColor(QPalette::Text, t.ink);
    p.setColor(QPalette::PlaceholderText, t.inkMuted);
    p.setColor(QPalette::Button, t.window);
    p.setColor(QPalette::ButtonText, t.ink);
    p.setColor(QPalette::Highlight, t.selection);
    p.setColor(QPalette::HighlightedText, t.dark ? t.canvas : t.accentText);
    p.setColor(QPalette::Link, t.selection);
    p.setColor(QPalette::ToolTipBase, t.field);
    p.setColor(QPalette::ToolTipText, t.ink);
    for (auto role : {QPalette::Text, QPalette::WindowText, QPalette::ButtonText}) p.setColor(QPalette::Disabled, role, t.inkMuted);
    return p;
}
