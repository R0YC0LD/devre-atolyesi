#pragma once
#include <QIcon>
#include <QPainter>

// 20x20 ızgarada, 1,4 px çizgiyle çizilmiş özgün ikon ailesi.
namespace Icons {

enum Id { New, Open, Save, Undo, Redo, Select, WireTool, Part, Probe, Run, Stop, ZoomIn, ZoomOut, ZoomFit, Rotate, Mirror, Delete, Cursor, Csv, Volts };

QIcon get(Id id, const QColor& color);
// Uygulama simgesi: kare çerçeve içinde osiloskop izi ve bağlantı noktası.
void paintAppMark(QPainter& p, QRectF box);
QIcon app();

}
