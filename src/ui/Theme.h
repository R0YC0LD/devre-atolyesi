// Arayüzün renkleri tek yerden buradan gelir.
#pragma once
#include <QColor>
#include <QFont>
#include <QPalette>
#include <QString>

struct Theme {
    QColor window, panel, header, field, border;
    QColor canvas, gridFine, gridMajor, frame;
    QColor ink, inkMuted;
    QColor wire, part, selection;
    QColor success, warning, error;
    QColor instrumentFace, instrumentReadout, instrumentMuted;
    QColor titlebar, titlebarText, accent, accentText;
    // Kabartma: dolgu üstten alta iki renk, ışık üst kenardan gelir.
    QColor raisedTop, raisedBottom, hoverTop, hoverBottom, sunkenTop, sunkenBottom, onTop, onBottom;
    QColor edgeLight, edgeDark, edgeDarkHover, edgeSunken;
    QColor accentTop, accentBottom, accentEdge;
    QColor tabTop, tabBottom;
    bool dark = false;

    static const Theme& current();
    static void setDark(bool dark);
    static const Theme& light();
    static QString styleSheet();
    static QPalette palette();
    static QFont uiFont(int pixelSize = 13, QFont::Weight weight = QFont::Normal);
    static QFont digitFont(int pixelSize);
    // Grafik izleri: renk körlüğünde ayrışan sıralama, çizgi tipiyle birlikte kullanılır.
    static QColor trace(int index);
    static Qt::PenStyle traceStyle(int index);
};

// Dışa aktarım gibi durumlarda açık temayı geçici olarak kullanır.
class LightThemeScope {
public:
    LightThemeScope();
    ~LightThemeScope();

private:
    bool dark_;
};
