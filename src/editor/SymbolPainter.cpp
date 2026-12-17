#include "editor/SymbolPainter.h"
#include "library/Library.h"
#include "ui/Theme.h"

#include <QPainterPath>
#include <cmath>

namespace {

constexpr qreal kStroke = 1.75;

class Pen {
public:
    Pen(QPainter& p, const Component& c, const QColor& color) : p_(p), c_(c), color_(color)
    {
        p_.setPen(QPen(color, kStroke, Qt::SolidLine, Qt::FlatCap, Qt::MiterJoin));
        p_.setBrush(Qt::NoBrush);
    }
    void lines(std::initializer_list<QPointF> pts)
    {
        QPainterPath path;
        bool first = true;
        for (const QPointF& pt : pts) {
            first ? path.moveTo(pt) : path.lineTo(pt);
            first = false;
        }
        p_.drawPath(path);
    }
    void path(const QPainterPath& path) { p_.drawPath(path); }
    void circle(QPointF center, qreal r, bool filled = false)
    {
        p_.setBrush(filled ? QBrush(color_) : Qt::NoBrush);
        p_.drawEllipse(center, r, r);
        p_.setBrush(Qt::NoBrush);
    }
    void arrow(QPointF from, QPointF tip, qreal size = 7)
    {
        const QPointF d = tip - from;
        const qreal len = std::hypot(d.x(), d.y());
        const QPointF u = d / len, n(-u.y(), u.x());
        p_.setBrush(color_);
        const QPen old = p_.pen();
        p_.setPen(Qt::NoPen);
        p_.drawPolygon(QPolygonF{tip, tip - u * size + n * size * 0.42, tip - u * size - n * size * 0.42});
        p_.setPen(old);
        p_.setBrush(Qt::NoBrush);
    }
    // Harf ve işaretler sembol dönse de okunur kalır.
    void upright(QPointF at, const QString& text, int pixelSize, QFont::Weight weight = QFont::DemiBold)
    {
        p_.save();
        p_.translate(at);
        if (c_.mirrored) {
            p_.rotate(90.0 * c_.rotation);
            p_.scale(-1, 1);
        } else {
            p_.rotate(-90.0 * c_.rotation);
        }
        p_.setFont(Theme::uiFont(pixelSize, weight));
        p_.drawText(QRectF(-20, -20, 40, 40), Qt::AlignCenter, text);
        p_.restore();
    }

private:
    QPainter& p_;
    const Component& c_;
    QColor color_;
};

void sourceBody(Pen& s)
{
    s.lines({{0, -36}, {0, -18}});
    s.lines({{0, 18}, {0, 36}});
    s.circle({0, 0}, 18);
}

void diodeBody(Pen& s);

void sine(Pen& s)
{
    QPainterPath path(QPointF(-10, 0));
    path.cubicTo(-6, -12, -3, -12, 0, 0);
    path.cubicTo(3, 12, 6, 12, 10, 0);
    s.path(path);
}

void zigzag(Pen& s)
{
    s.lines({{-36, 0}, {-21, 0}, {-17.5, -8}, {-10.5, 8}, {-3.5, -8}, {3.5, 8}, {10.5, -8}, {17.5, 8}, {21, 0}, {36, 0}});
}

void light(Pen& s, QPointF from, bool outward)
{
    const QPointF to = from + QPointF(10, -10);
    s.lines({from, to});
    outward ? s.arrow(from, to, 6) : s.arrow(to, from, 6);
}

// x ekseninde iç kenarı verilen dikey sargı. side: +1 sağa, -1 sola şişer.
void winding(Pen& s, qreal x, qreal top, int turns, int side)
{
    QPainterPath path(QPointF(x, top));
    for (int i = 0; i < turns; ++i) path.arcTo(QRectF(x - 6, top + i * 12, 12, 12), 90, side > 0 ? -180 : 180);
    s.path(path);
}

void amplifier(Pen& s)
{
    s.lines({{-24, -26}, {26, 0}, {-24, 26}, {-24, -26}, {26, 0}});
    s.lines({{-36, -12}, {-24, -12}});
    s.lines({{-36, 12}, {-24, 12}});
    s.lines({{26, 0}, {36, 0}});
    s.upright({-16, -11}, QStringLiteral("−"), 14);
    s.upright({-16, 11}, QStringLiteral("+"), 14);
}

void fourTerminal(Pen& s, bool currentSensed, bool source)
{
    if (currentSensed) {
        s.lines({{-36, -24}, {-16, -24}, {-16, 24}, {-36, 24}});
        s.arrow({-16, 0}, {-16, 6}, 8);
    } else {
        s.lines({{-36, -24}, {-21, -24}});
        s.lines({{-36, 24}, {-21, 24}});
        s.circle({-18, -24}, 3);
        s.circle({-18, 24}, 3);
        s.upright({-18, -11}, QStringLiteral("+"), 12);
        s.upright({-18, 11}, QStringLiteral("−"), 12);
    }
    s.lines({{36, -24}, {16, -24}, {16, -15}});
    s.lines({{16, 15}, {16, 24}, {36, 24}});
    if (source) s.lines({{16, -15}, {31, 0}, {16, 15}, {1, 0}, {16, -15}, {31, 0}});
}

void block(Pen& s, const Component& c)
{
    const QString& id = c.libraryId;
    if (id == u"opamp" || id == u"karsilastirici") {
        amplifier(s);
        s.lines({{0, -36}, {0, -13.5}});
        s.lines({{0, 13.5}, {0, 36}});
    } else if (id == u"darln" || id == u"darlp") {
        const qreal k = id == u"darln" ? 1 : -1;
        s.lines({{-36, 0}, {-16, 0}});
        s.lines({{-16, -10}, {-16, 10}});
        s.lines({{-16, -5 * k}, {-4, -17 * k}, {24, -17 * k}});
        s.lines({{-16, 5 * k}, {-4, 10 * k}, {6, 10 * k}});
        s.lines({{6, 0}, {6, 20 * k}});
        s.lines({{6, 5 * k}, {24, -6 * k}, {24, -36 * k}});
        s.lines({{6, 15 * k}, {24, 25 * k}, {24, 36 * k}});
        k > 0 ? s.arrow({6, 15}, {21, 23.4}, 8) : s.arrow({24, -25}, {9, -16.7}, 8);
    } else if (id == u"tristor") {
        diodeBody(s);
        s.lines({{10, -11}, {10, 11}});
        s.lines({{10, 4}, {12, 10}, {12, 24}});
    } else if (id == u"opto") {
        s.lines({{-26, -22}, {26, -22}, {26, 22}, {-26, 22}, {-26, -22}, {26, -22}});
        s.lines({{-36, -12}, {-16, -12}, {-16, -5}});
        s.lines({{-22, -5}, {-10, -5}, {-16, 5}, {-22, -5}, {-10, -5}});
        s.lines({{-22, 5}, {-10, 5}});
        s.lines({{-16, 5}, {-16, 12}, {-36, 12}});
        s.lines({{-6, 0}, {1, 0}});
        s.arrow({-6, 0}, {4, 0}, 5);
        s.lines({{9, -9}, {9, 9}});
        s.lines({{9, -4}, {18, -12}, {36, -12}});
        s.lines({{9, 4}, {18, 12}, {36, 12}});
        s.arrow({9, 4}, {17, 11.1}, 6);
    } else if (id == u"ne555") {
        s.lines({{-42, -54}, {42, -54}, {42, 54}, {-42, 54}, {-42, -54}, {42, -54}});
        for (const PinDef& pin : Library::part(id)->pins) {
            const QPointF at = pin.pos;
            const bool side = std::abs(at.x()) > 42;
            s.lines({at, side ? QPointF(at.x() > 0 ? 42 : -42, at.y()) : QPointF(at.x(), at.y() > 0 ? 54 : -54)});
            s.upright(side ? QPointF(at.x() > 0 ? 27 : -26, at.y()) : QPointF(at.x(), at.y() > 0 ? 45 : -45), pin.name, 9, QFont::Normal);
        }
        s.upright({6, -14}, QStringLiteral("555"), 15);
    } else {
        s.lines({{-25, -17}, {25, -17}, {25, 17}, {-25, 17}, {-25, -17}, {25, -17}});
        s.lines({{-36, 0}, {-25, 0}});
        s.lines({{25, 0}, {36, 0}});
        s.lines({{0, 17}, {0, 36}});
        s.upright({0, 0}, id == u"ayarli" ? QStringLiteral("ADJ") : id == u"negregulator" ? QStringLiteral("− REG") : QStringLiteral("+ REG"), 10);
    }
}

void diodeBody(Pen& s)
{
    s.lines({{-36, 0}, {-10, 0}});
    s.lines({{10, 0}, {36, 0}});
    s.lines({{-10, -11}, {10, 0}, {-10, 11}, {-10, -11}, {10, 0}});
}

}

void SymbolPainter::paint(QPainter& p, const Component& c, const QColor& part, const QColor& wire)
{
    const PartDef* def = Library::part(c.libraryId);
    p.save();
    p.rotate(90.0 * c.rotation);
    if (c.mirrored) p.scale(-1, 1);
    Pen s(p, c, part);

    if (!def) {
        s.lines({{-24, -18}, {24, -18}, {24, 18}, {-24, 18}, {-24, -18}});
        s.upright({0, 0}, QStringLiteral("?"), 18);
        p.restore();
        return;
    }

    switch (def->spice) {
    case PartDef::Resistor:
        zigzag(s);
        break;
    case PartDef::Capacitor:
        if (c.libraryId == u"ecap") {
            QPainterPath plate(QPointF(8, -13));
            plate.quadTo(1, 0, 8, 13);
            s.path(plate);
            s.lines({{-36, 0}, {-4, 0}});
            s.lines({{4.5, 0}, {36, 0}});
            s.lines({{-4, -13}, {-4, 13}});
            s.upright({-12, -9}, QStringLiteral("+"), 13);
            break;
        }
        s.lines({{-36, 0}, {-4, 0}});
        s.lines({{4, 0}, {36, 0}});
        s.lines({{-4, -13}, {-4, 13}});
        s.lines({{4, -13}, {4, 13}});
        break;
    case PartDef::Inductor: {
        QPainterPath path(QPointF(-36, 0));
        path.lineTo(-24, 0);
        for (int i = 0; i < 4; ++i) path.arcTo(QRectF(-24 + i * 12, -7, 12, 14), 180, -180);
        path.lineTo(36, 0);
        s.path(path);
        break;
    }
    case PartDef::VDc:
        sourceBody(s);
        s.upright({0, -8}, QStringLiteral("+"), 15);
        s.upright({0, 8}, QStringLiteral("−"), 15);
        break;
    case PartDef::VSin:
        sourceBody(s);
        sine(s);
        s.upright({-9, -25}, QStringLiteral("+"), 13);
        break;
    case PartDef::Mains:
        sourceBody(s);
        sine(s);
        s.upright({-11, -25}, QStringLiteral("~"), 14);
        break;
    case PartDef::Generator: {
        sourceBody(s);
        const QString shape = c.text(QStringLiteral("dalga"));
        if (shape == u"kare") s.lines({{-11, 6}, {-11, -6}, {0, -6}, {0, 6}, {11, 6}, {11, -6}});
        else if (shape == u"ucgen") s.lines({{-12, 4}, {-6, -7}, {6, 7}, {12, -4}});
        else if (shape == u"testere") s.lines({{-11, 6}, {0, -6}, {0, 6}, {11, -6}, {11, 6}});
        else sine(s);
        s.upright({-9, -25}, QStringLiteral("+"), 13);
        break;
    }
    case PartDef::ISin:
        sourceBody(s);
        s.lines({{-5, -11}, {-5, 5}});
        s.arrow({-5, 0}, {-5, 12}, 9);
        s.upright({7, 0}, QStringLiteral("~"), 16);
        break;
    case PartDef::Battery:
        s.lines({{0, -36}, {0, -8}});
        s.lines({{-13, -8}, {13, -8}});
        s.lines({{-7, -3}, {7, -3}});
        s.lines({{-13, 3}, {13, 3}});
        s.lines({{-7, 8}, {7, 8}});
        s.lines({{0, 8}, {0, 36}});
        s.upright({-9, -17}, QStringLiteral("+"), 13);
        break;
    case PartDef::Rail:
        s.lines({{0, 0}, {0, -12}});
        s.lines({{-10, -12}, {10, -12}});
        break;
    case PartDef::Potentiometer:
        zigzag(s);
        s.lines({{0, -36}, {0, -14}});
        s.arrow({0, -20}, {0, -8}, 8);
        break;
    case PartDef::Thermistor:
        zigzag(s);
        s.lines({{-20, 14}, {-13, 14}, {13, -14}});
        break;
    case PartDef::Photoresistor:
        zigzag(s);
        light(s, {-9, -10}, false);
        light(s, {2, -10}, false);
        break;
    case PartDef::Lamp:
        s.lines({{-36, 0}, {-14, 0}});
        s.lines({{14, 0}, {36, 0}});
        s.circle({0, 0}, 14);
        s.lines({{-9.9, -9.9}, {9.9, 9.9}});
        s.lines({{-9.9, 9.9}, {9.9, -9.9}});
        break;
    case PartDef::Transformer:
    case PartDef::TappedTransformer: {
        const bool tapped = def->spice == PartDef::TappedTransformer;
        const qreal half = tapped ? 36 : 24;
        s.lines({{-36, -24}, {-14, -24}});
        s.lines({{-36, 24}, {-14, 24}});
        winding(s, -14, -24, 4, 1);
        winding(s, 14, -half, tapped ? 6 : 4, -1);
        s.lines({{14, -half}, {36, -half}});
        s.lines({{14, half}, {36, half}});
        if (tapped) s.lines({{14, 0}, {36, 0}});
        s.lines({{-3, -half}, {-3, half}});
        s.lines({{3, -half}, {3, half}});
        s.circle({-20, -16}, 2, true);
        s.circle({20, 8 - half}, 2, true);
        break;
    }
    case PartDef::VPulse:
        sourceBody(s);
        s.lines({{-11, 6}, {-5, 6}, {-5, -7}, {5, -7}, {5, 6}, {11, 6}});
        s.upright({-9, -25}, QStringLiteral("+"), 13);
        break;
    case PartDef::IDc:
        sourceBody(s);
        s.lines({{0, -11}, {0, 5}});
        s.arrow({0, 0}, {0, 12}, 9);
        break;
    case PartDef::Diode:
        diodeBody(s);
        if (c.libraryId == u"schottky") {
            s.lines({{15, -7}, {15, -11}, {10, -11}, {10, 11}, {5, 11}, {5, 7}});
            break;
        }
        s.lines({{10, -11}, {10, 11}});
        if (c.libraryId == u"varikap") s.lines({{15, -11}, {15, 11}});
        if (c.libraryId == u"led") {
            light(s, {2, -13}, true);
            light(s, {10, -11}, true);
        }
        break;
    case PartDef::Photodiode:
        diodeBody(s);
        s.lines({{10, -11}, {10, 11}});
        light(s, {0, -12}, false);
        light(s, {10, -13}, false);
        break;
    case PartDef::Bridge:
        s.lines({{0, -36}, {0, -27}, {27, 0}, {0, 27}, {-27, 0}, {0, -27}, {27, 0}});
        s.lines({{0, 27}, {0, 36}});
        s.lines({{-36, 0}, {-27, 0}});
        s.lines({{27, 0}, {36, 0}});
        s.lines({{-14, 0}, {14, 0}});
        s.lines({{-6, -7}, {6, 0}, {-6, 7}, {-6, -7}, {6, 0}});
        s.lines({{6, -7}, {6, 7}});
        s.upright({28, -10}, QStringLiteral("+"), 13);
        s.upright({-28, -10}, QStringLiteral("−"), 13);
        s.upright({8, -32}, QStringLiteral("~"), 13);
        break;
    case PartDef::Zener:
        diodeBody(s);
        s.lines({{15, -14}, {10, -10}, {10, 10}, {5, 14}});
        break;
    case PartDef::Bjt: {
        s.lines({{-36, 0}, {-6, 0}});
        s.lines({{-6, -13}, {-6, 13}});
        s.lines({{-6, -6}, {24, -19}, {24, -36}});
        s.lines({{-6, 6}, {24, 19}, {24, 36}});
        s.circle({7, 0}, 25);
        if (c.libraryId == u"npn") s.arrow({-6, 6}, {18, 16.4}, 9);
        else s.arrow({24, -19}, {-1, -8.2}, 9);
        break;
    }
    case PartDef::Jfet:
        s.lines({{-36, 0}, {-6, 0}});
        s.lines({{-6, -15}, {-6, 15}});
        s.lines({{-6, -10}, {24, -10}, {24, -36}});
        s.lines({{-6, 10}, {24, 10}, {24, 36}});
        s.circle({7, 0}, 25);
        c.libraryId == u"njf" ? s.arrow({-30, 0}, {-7, 0}, 9) : s.arrow({-7, 0}, {-17, 0}, 9);
        break;
    case PartDef::PowerMosfet:
    case PartDef::Mosfet: {
        const bool n = c.libraryId == u"nmos" || c.libraryId == u"nguc";
        s.lines({{-36, 0}, {-11, 0}});
        s.lines({{-11, -13}, {-11, 13}});
        for (qreal y : {-12.0, 0.0, 12.0}) s.lines({{-5, y - 4.5}, {-5, y + 4.5}});
        s.lines({{-5, -12}, {24, -12}, {24, -36}});
        s.lines({{-5, 12}, {24, 12}, {24, 36}});
        s.lines({{-5, 0}, {12, 0}, {12, n ? 12.0 : -12.0}});
        n ? s.arrow({12, 0}, {-4, 0}, 8) : s.arrow({-5, 0}, {9, 0}, 8);
        if (def->spice == PartDef::PowerMosfet) {
            s.lines({{24, -18}, {34, -18}, {34, 18}, {24, 18}});
            s.lines({{29, 4}, {39, 4}, {34, -4}, {29, 4}, {39, 4}});
            s.lines({{29, -4}, {39, -4}});
        }
        break;
    }
    case PartDef::Vcvs:
    case PartDef::Ccvs:
        fourTerminal(s, def->spice == PartDef::Ccvs, true);
        s.upright({16, -6}, QStringLiteral("+"), 12);
        s.upright({16, 6}, QStringLiteral("−"), 12);
        break;
    case PartDef::Vccs:
    case PartDef::Cccs:
        fourTerminal(s, def->spice == PartDef::Cccs, true);
        s.lines({{16, -9}, {16, 3}});
        s.arrow({16, 0}, {16, 10}, 8);
        break;
    case PartDef::VoltageSwitch:
        fourTerminal(s, false, false);
        s.circle({16, -12}, 3);
        s.circle({16, 12}, 3);
        s.lines({{17.5, 9.5}, {28, -10}});
        break;
    case PartDef::IdealOpamp:
        amplifier(s);
        s.upright({3, 0}, QStringLiteral("∞"), 13);
        break;
    case PartDef::Block: block(s, c); break;
    case PartDef::TimedSwitch:
        s.circle({0, -22}, 7);
        s.lines({{0, -26}, {0, -22}, {3, -20}});
        [[fallthrough]];
    case PartDef::Switch: {
        s.lines({{-36, 0}, {-17, 0}});
        s.lines({{17, 0}, {36, 0}});
        s.circle({-14, 0}, 3);
        s.circle({14, 0}, 3);
        if (c.text(QStringLiteral("durum")) == u"kapali") s.lines({{-11, -1}, {11, -1}});
        else s.lines({{-11.5, -1.5}, {11, -14}});
        break;
    }
    case PartDef::Voltmeter:
        sourceBody(s);
        s.upright({0, 0}, QStringLiteral("V"), 16);
        s.upright({-9, -25}, QStringLiteral("+"), 13);
        s.upright({-9, 25}, QStringLiteral("−"), 13);
        break;
    case PartDef::Ammeter:
        s.lines({{-36, 0}, {-18, 0}});
        s.lines({{18, 0}, {36, 0}});
        s.circle({0, 0}, 18);
        s.upright({0, 0}, QStringLiteral("A"), 16);
        s.arrow({20, 0}, {32, 0}, 8);
        break;
    case PartDef::Ground: {
        Pen g(p, c, wire);
        g.lines({{0, 0}, {0, 10}});
        g.lines({{-12, 10}, {12, 10}});
        g.lines({{-8, 15}, {8, 15}});
        g.lines({{-4, 20}, {4, 20}});
        break;
    }
    case PartDef::Probe: {
        Pen g(p, c, wire);
        g.circle({0, 0}, 3, true);
        g.lines({{0, 0}, {8, -10}});
        g.lines({{5, -13}, {12, -7}, {23, -20}, {16, -26}, {5, -13}});
        break;
    }
    case PartDef::NetLabel: {
        Pen g(p, c, wire);
        g.circle({0, 0}, 2.5, true);
        g.lines({{0, 0}, {10, 0}});
        break;
    }
    case PartDef::None: break;
    }
    p.restore();
}

QRectF SymbolPainter::localBounds(const QString& id)
{
    const PartDef* def = Library::part(id);
    if (!def) return {-25, -19, 50, 38};
    switch (def->spice) {
    case PartDef::Resistor: return {-36, -10, 72, 20};
    case PartDef::Capacitor:
    case PartDef::Inductor:
    case PartDef::Thermistor:
    case PartDef::Lamp:
    case PartDef::Zener: return {-36, -15, 72, 30};
    case PartDef::Potentiometer: return {-36, -36, 72, 46};
    case PartDef::Photoresistor: return {-36, -22, 72, 32};
    case PartDef::Photodiode: return {-36, -24, 72, 37};
    case PartDef::Transformer: return {-36, -25, 72, 50};
    case PartDef::TappedTransformer:
    case PartDef::Bridge: return {-36, -36, 72, 72};
    case PartDef::Vcvs:
    case PartDef::Vccs:
    case PartDef::Cccs:
    case PartDef::Ccvs:
    case PartDef::VoltageSwitch: return {-36, -28, 72, 56};
    case PartDef::TimedSwitch: return {-36, -30, 72, 36};
    case PartDef::IdealOpamp: return {-36, -27, 72, 54};
    case PartDef::Rail: return {-10, -13, 20, 14};
    case PartDef::Block:
        if (id == u"ne555") return {-60, -72, 120, 144};
        if (id == u"tristor") return {-36, -12, 72, 36};
        if (id == u"opto") return {-36, -23, 72, 46};
        if (id == u"darln" || id == u"darlp") return {-36, -36, 62, 72};
        if (id == u"opamp" || id == u"karsilastirici") return {-36, -36, 72, 72};
        return {-36, -18, 72, 54};
    case PartDef::Diode: return id == u"led" ? QRectF(-36, -24, 72, 37) : QRectF(-36, -13, 72, 26);
    case PartDef::Switch: return {-36, -16, 72, 22};
    case PartDef::Ammeter: return {-36, -19, 72, 38};
    case PartDef::VDc:
    case PartDef::IDc:
    case PartDef::VSin:
    case PartDef::VPulse:
    case PartDef::Generator:
    case PartDef::Mains:
    case PartDef::ISin:
    case PartDef::Battery:
    case PartDef::Voltmeter: return {-19, -36, 38, 72};
    case PartDef::Bjt: return {-36, -36, 69, 72};
    case PartDef::Mosfet: return {-36, -36, 62, 72};
    case PartDef::PowerMosfet: return {-36, -36, 76, 72};
    case PartDef::Jfet: return {-36, -36, 69, 72};
    case PartDef::Ground: return {-12, -1, 24, 22};
    case PartDef::Probe: return {-4, -27, 28, 31};
    case PartDef::NetLabel: return {-4, -4, 14, 8};
    case PartDef::None: return {-4, -4, 8, 8};
    }
    return {};
}

QRectF SymbolPainter::sceneBounds(const Component& c)
{
    QTransform t;
    t.translate(c.pos.x(), c.pos.y());
    t.rotate(90.0 * c.rotation);
    if (c.mirrored) t.scale(-1, 1);
    return t.mapRect(localBounds(c.libraryId));
}

QPixmap SymbolPainter::thumbnail(const QString& spec, QSize size, qreal ratio)
{
    Document scratch;
    Component c = Library::create(scratch, spec, {});
    const QString& id = c.libraryId;
    QPixmap pix(size * ratio);
    pix.setDevicePixelRatio(ratio);
    pix.fill(Qt::transparent);
    QPainter p(&pix);
    p.setRenderHint(QPainter::Antialiasing);
    const Theme& t = Theme::current();
    if (id == u"note" || id == u"netlabel") {
        const QColor color = id == u"note" ? t.part : t.wire;
        const QRectF box(5, size.height() / 2.0 - 7, size.width() - 10, 14);
        p.setPen(QPen(color, 1.3));
        if (id == u"netlabel") p.drawPolygon(QPolygonF{box.topLeft() + QPointF(6, 0), box.topRight(), box.bottomRight(), box.bottomLeft() + QPointF(6, 0), QPointF(box.left(), box.center().y())});
        else p.drawRect(box);
        p.setFont(Theme::uiFont(10, QFont::DemiBold));
        p.drawText(box.adjusted(id == u"netlabel" ? 5 : 0, 0, 0, 0), Qt::AlignCenter, id == u"note" ? QStringLiteral("Aa") : QStringLiteral("NET"));
        return pix;
    }
    QRectF b = localBounds(id);
    if (b.height() > b.width() && b.width() < 40 && b.height() > 60) {
        c.rotation = 3;
        b = QRectF(b.top(), b.left(), b.height(), b.width());
    }
    const qreal k = qMin((size.width() - 4) / b.width(), (size.height() - 2) / b.height());
    p.translate(size.width() / 2.0, size.height() / 2.0);
    p.scale(k, k);
    p.translate(-b.center());
    paint(p, c, t.part, t.wire);
    return pix;
}
