#include "ui/Icons.h"

#include <QPainterPath>
#include <QPixmap>

namespace {

using Pts = std::initializer_list<QPointF>;

void poly(QPainter& p, Pts pts, bool closed = false)
{
    QPainterPath path;
    bool first = true;
    for (const QPointF& q : pts) {
        first ? path.moveTo(q) : path.lineTo(q);
        first = false;
    }
    if (closed) path.closeSubpath();
    p.drawPath(path);
}

void fill(QPainter& p, Pts pts)
{
    p.save();
    p.setBrush(p.pen().color());
    poly(p, pts, true);
    p.restore();
}

void magnifier(QPainter& p)
{
    p.drawEllipse(QRectF(3, 3, 10.5, 10.5));
    poly(p, {{12, 12}, {17, 17}});
}

void draw(QPainter& p, Icons::Id id)
{
    switch (id) {
    case Icons::New:
        poly(p, {{4.5, 2.5}, {12, 2.5}, {15.5, 6}, {15.5, 17.5}, {4.5, 17.5}}, true);
        poly(p, {{12, 2.5}, {12, 6}, {15.5, 6}});
        break;
    case Icons::Open:
        poly(p, {{2.5, 16}, {2.5, 4}, {7.5, 4}, {9, 6}, {15.5, 6}, {15.5, 8.5}});
        poly(p, {{2.5, 16}, {5, 8.5}, {18, 8.5}, {15.5, 16}}, true);
        break;
    case Icons::Save:
        poly(p, {{3, 3}, {14.5, 3}, {17, 5.5}, {17, 17}, {3, 17}}, true);
        poly(p, {{6, 3}, {6, 7.5}, {13, 7.5}, {13, 3}});
        poly(p, {{6, 17}, {6, 11.5}, {14, 11.5}, {14, 17}});
        break;
    case Icons::Undo:
    case Icons::Redo: {
        p.save();
        if (id == Icons::Redo) {
            p.translate(20, 0);
            p.scale(-1, 1);
        }
        QPainterPath path(QPointF(4, 8));
        path.lineTo(11.5, 8);
        path.arcTo(QRectF(7.5, 8, 8, 8), 90, -180);
        path.lineTo(7, 16);
        p.drawPath(path);
        poly(p, {{7.5, 4}, {3.5, 8}, {7.5, 12}});
        p.restore();
        break;
    }
    case Icons::Select:
        poly(p, {{5, 3}, {5, 15}, {8.2, 12.2}, {10.2, 17}, {12.4, 16}, {10.4, 11.4}, {14.5, 11}}, true);
        break;
    case Icons::WireTool:
        poly(p, {{4.5, 15.5}, {4.5, 10}, {15.5, 10}, {15.5, 4.5}});
        p.setBrush(p.pen().color());
        p.drawEllipse(QPointF(4.5, 15.5), 1.6, 1.6);
        p.drawEllipse(QPointF(15.5, 4.5), 1.6, 1.6);
        break;
    case Icons::Part: poly(p, {{1.5, 10}, {4, 10}, {5.2, 6}, {7.6, 14}, {10, 6}, {12.4, 14}, {14.8, 6}, {16, 10}, {18.5, 10}}); break;
    case Icons::Probe:
        poly(p, {{3, 17}, {7, 13}});
        poly(p, {{5.5, 11.5}, {8.5, 14.5}, {17, 6}, {14, 3}}, true);
        break;
    case Icons::Run: fill(p, {{6, 4}, {15.5, 10}, {6, 16}}); break;
    case Icons::Stop: fill(p, {{5, 5}, {15, 5}, {15, 15}, {5, 15}}); break;
    case Icons::ZoomIn:
        magnifier(p);
        poly(p, {{8.25, 5.8}, {8.25, 10.7}});
        poly(p, {{5.8, 8.25}, {10.7, 8.25}});
        break;
    case Icons::ZoomOut:
        magnifier(p);
        poly(p, {{5.8, 8.25}, {10.7, 8.25}});
        break;
    case Icons::ZoomFit:
        poly(p, {{3, 7}, {3, 3}, {7, 3}});
        poly(p, {{13, 3}, {17, 3}, {17, 7}});
        poly(p, {{17, 13}, {17, 17}, {13, 17}});
        poly(p, {{7, 17}, {3, 17}, {3, 13}});
        p.drawRect(QRectF(7, 7, 6, 6));
        break;
    case Icons::Rotate: {
        QPainterPath path;
        path.arcMoveTo(QRectF(4, 4, 12, 12), 30);
        path.arcTo(QRectF(4, 4, 12, 12), 30, 270);
        p.drawPath(path);
        poly(p, {{15.8, 2.8}, {15.4, 7.2}, {11, 6.8}});
        break;
    }
    case Icons::Mirror:
        poly(p, {{10, 2.5}, {10, 17.5}});
        poly(p, {{7.5, 5}, {7.5, 15}, {2, 15}}, true);
        poly(p, {{12.5, 5}, {12.5, 15}, {18, 15}}, true);
        break;
    case Icons::Delete:
        poly(p, {{4.5, 4.5}, {15.5, 15.5}});
        poly(p, {{15.5, 4.5}, {4.5, 15.5}});
        break;
    case Icons::Cursor:
        poly(p, {{7, 2.5}, {7, 17.5}});
        poly(p, {{13, 2.5}, {13, 17.5}});
        poly(p, {{7, 10}, {13, 10}});
        break;
    case Icons::Csv:
        p.drawRect(QRectF(3, 3.5, 14, 13));
        poly(p, {{3, 8}, {17, 8}});
        poly(p, {{3, 12.2}, {17, 12.2}});
        poly(p, {{8, 3.5}, {8, 16.5}});
        break;
    case Icons::Volts:
        p.drawRect(QRectF(2.5, 3.5, 15, 13));
        poly(p, {{6.8, 7}, {10, 13.2}, {13.2, 7}});
        break;
    }
}

}

QIcon Icons::get(Id id, const QColor& color)
{
    QIcon icon;
    for (const auto& [mode, opacity] : {std::pair{QIcon::Normal, 1.0}, std::pair{QIcon::Disabled, 0.38}})
        for (qreal ratio : {1.0, 1.5, 2.0}) {
            QPixmap pix(QSize(20, 20) * ratio);
            pix.setDevicePixelRatio(ratio);
            pix.fill(Qt::transparent);
            QPainter p(&pix);
            p.setRenderHint(QPainter::Antialiasing);
            p.setOpacity(opacity);
            p.setPen(QPen(color, 1.4, Qt::SolidLine, Qt::SquareCap, Qt::MiterJoin));
            draw(p, id);
            icon.addPixmap(pix, mode);
        }
    return icon;
}

void Icons::paintAppMark(QPainter& p, QRectF box)
{
    p.save();
    p.setRenderHint(QPainter::Antialiasing);
    p.translate(box.topLeft());
    p.scale(box.width() / 32.0, box.height() / 32.0);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor("#294E59"));
    p.drawRoundedRect(QRectF(1, 1, 30, 30), 2.5, 2.5);
    p.setBrush(QColor("#B58145"));
    p.drawRect(QRectF(1, 4, 3, 24));
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(QColor("#D0E8AA"), 2.4, Qt::SolidLine, Qt::FlatCap, Qt::MiterJoin));
    p.drawPolyline(QPolygonF{{7, 21}, {12, 21}, {12, 10}, {20, 10}, {20, 21}, {25, 21}});
    p.setPen(Qt::NoPen);
    p.setBrush(QColor("#F1F0DF"));
    p.drawEllipse(QPointF(25.5, 21), 2.6, 2.6);
    p.restore();
}

QIcon Icons::app()
{
    QIcon icon;
    for (int size : {16, 20, 24, 32, 48, 64, 128, 256}) {
        QPixmap pix(size, size);
        pix.fill(Qt::transparent);
        QPainter p(&pix);
        paintAppMark(p, QRectF(0, 0, size, size));
        p.end();
        icon.addPixmap(pix);
    }
    return icon;
}
