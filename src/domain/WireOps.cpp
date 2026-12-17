#include "domain/WireOps.h"
#include "domain/Connectivity.h"
#include "domain/Router.h"
#include "library/Library.h"

#include <QHash>
#include <algorithm>
#include <cmath>

namespace WireOps {
namespace {

QVector<QPoint> simplified(const QVector<QPoint>& in)
{
    QVector<QPoint> out;
    for (const QPoint& p : in) {
        if (!out.isEmpty() && out.last() == p) continue;
        while (out.size() >= 2) {
            const QPoint u = out.last() - out[out.size() - 2];
            const QPoint v = p - out.last();
            if (u.x() * v.y() - u.y() * v.x() != 0) break;
            out.removeLast();
        }
        if (out.isEmpty() || out.last() != p) out << p;
    }
    return out;
}

void reshapeStart(QVector<QPoint>& pts, QPoint to)
{
    const QPoint from = pts.first();
    if (from == to) return;
    const bool horizontal = pts[1].y() == from.y();
    const bool vertical = pts[1].x() == from.x();
    pts[0] = to;
    if (!horizontal && !vertical) return;
    if (pts.size() >= 3) {
        if (horizontal) pts[1].setY(to.y());
        else pts[1].setX(to.x());
        return;
    }
    const QPoint end = pts[1];
    if (to.x() == end.x() || to.y() == end.y()) return;
    if (horizontal) {
        const int mid = snap(QPointF((to.x() + end.x()) / 2.0, 0)).x();
        pts = {to, {mid, to.y()}, {mid, end.y()}, end};
    } else {
        const int mid = snap(QPointF(0, (to.y() + end.y()) / 2.0)).y();
        pts = {to, {to.x(), mid}, {end.x(), mid}, end};
    }
}

void moveEndpoints(Wire& w, const QHash<QPoint, QPoint>& map)
{
    const QPoint a = w.points.first(), b = w.points.last();
    const QPoint na = map.value(a, a), nb = map.value(b, b);
    if (na - a == nb - b) {
        for (QPoint& p : w.points) p += na - a;
        return;
    }
    reshapeStart(w.points, na);
    std::reverse(w.points.begin(), w.points.end());
    reshapeStart(w.points, nb);
    std::reverse(w.points.begin(), w.points.end());
}

// Pinlerin hangi gruplar halinde bağlı olduğunu net adlarından bağımsız olarak karşılaştırır.
bool sameConnections(const NetMap& a, const NetMap& b)
{
    QHash<int, int> forward, backward;
    for (auto it = a.byPin.cbegin(); it != a.byPin.cend(); ++it) {
        const int x = it.value(), y = b.byPin.value(it.key(), -1);
        if (forward.value(x, y) != y || backward.value(y, x) != x) return false;
        forward.insert(x, y);
        backward.insert(y, x);
    }
    return true;
}

// Seçimin dönüşümünü uygular; seçili olmayan teller uçlarından uzayarak bağlı kalır.
// Uzayan bir tel bağlantıyı bozarsa etkilenen teller yeniden yönlendirilir.
template <typename MapComponent, typename MapPoint>
void transform(Document& doc, const QSet<QString>& ids, MapComponent mapComponent, MapPoint mapPoint)
{
    const Document original = doc;
    QHash<QPoint, QPoint> moved;
    QSet<QPoint> fixedPins;
    for (Component& c : doc.components) {
        const PartDef* def = Library::part(c.libraryId);
        QVector<QPoint> before;
        if (def)
            for (const PinDef& pin : def->pins) before << c.toScene(pin.pos);
        if (!ids.contains(c.id)) {
            for (const QPoint& p : before) fixedPins.insert(p);
            continue;
        }
        mapComponent(c);
        for (int i = 0; i < before.size(); ++i) moved.insert(before[i], c.toScene(def->pins[i].pos));
    }
    for (const Wire& w : doc.wires) {
        if (!ids.contains(w.id)) continue;
        for (const QPoint& p : {w.points.first(), w.points.last()})
            if (!fixedPins.contains(p) && !moved.contains(p)) moved.insert(p, mapPoint(p));
    }
    Document rerouted = doc;
    rerouted.wires.clear();
    QVector<Wire> stretched;
    for (Wire& w : doc.wires) {
        const QPoint a = w.points.first(), b = w.points.last();
        const bool rigid = ids.contains(w.id) && moved.contains(a) && moved.contains(b)
                           && moved[a] == mapPoint(a) && moved[b] == mapPoint(b);
        if (rigid)
            for (QPoint& p : w.points) p = mapPoint(p);
        else
            moveEndpoints(w, moved);
        const bool untouched = !moved.contains(a) && !moved.contains(b);
        if (rigid || untouched) rerouted.wires << w;
        else stretched << w;
    }
    normalize(doc);
    if (stretched.isEmpty()) return;

    const NetMap before = Connectivity::extract(original);
    if (sameConnections(before, Connectivity::extract(doc))) return;
    for (Wire w : stretched) {
        w.points = Router::route(rerouted, w.points.first(), w.points.last());
        if (w.points.size() < 2) return;
        rerouted.wires << w;
    }
    normalize(rerouted);
    if (sameConnections(before, Connectivity::extract(rerouted))) doc = rerouted;
}

QPoint selectionCenter(const Document& doc, const QSet<QString>& ids)
{
    QVector<QPoint> pts;
    for (const Component& c : doc.components)
        if (ids.contains(c.id)) pts << c.pos;
    if (pts.size() == 1) return pts.first();
    for (const Wire& w : doc.wires)
        if (ids.contains(w.id)) pts += w.points;
    if (pts.isEmpty()) return {};
    QPoint lo = pts.first(), hi = pts.first();
    for (const QPoint& p : pts) {
        lo = {qMin(lo.x(), p.x()), qMin(lo.y(), p.y())};
        hi = {qMax(hi.x(), p.x()), qMax(hi.y(), p.y())};
    }
    return snap(QPointF(lo + hi) / 2.0);
}

}

QPoint snap(QPointF p)
{
    return {int(std::lround(p.x() / kGrid)) * kGrid, int(std::lround(p.y() / kGrid)) * kGrid};
}

bool onSegment(QPoint a, QPoint b, QPoint p)
{
    const QPoint u = b - a, v = p - a;
    if (u.x() * v.y() - u.y() * v.x() != 0) return false;
    return p.x() >= qMin(a.x(), b.x()) && p.x() <= qMax(a.x(), b.x()) && p.y() >= qMin(a.y(), b.y())
           && p.y() <= qMax(a.y(), b.y());
}

QVector<QPoint> allPins(const Document& doc)
{
    QVector<QPoint> out;
    for (const Component& c : doc.components)
        if (const PartDef* def = Library::part(c.libraryId))
            for (const PinDef& pin : def->pins) out << c.toScene(pin.pos);
    return out;
}

void normalize(Document& doc, const QVector<QPoint>& extraSplits)
{
    QVector<Wire> clean;
    for (Wire w : doc.wires) {
        w.points = simplified(w.points);
        if (w.points.size() >= 2) clean << w;
    }

    const QVector<QPoint> pins = allPins(doc);
    QSet<QPoint> nodes(pins.begin(), pins.end());
    for (const QPoint& p : extraSplits) nodes.insert(p);
    for (const Wire& w : clean) nodes << w.points.first() << w.points.last();

    QVector<Wire> split;
    for (const Wire& w : clean) {
        Wire part{w.id, {w.points.first()}};
        for (int i = 1; i < w.points.size(); ++i) {
            const QPoint a = w.points[i - 1], b = w.points[i];
            QVector<QPoint> cuts;
            for (const QPoint& n : nodes)
                if (n != a && onSegment(a, b, n)) cuts << n;
            std::sort(cuts.begin(), cuts.end(), [a](QPoint x, QPoint y) {
                return (x - a).manhattanLength() < (y - a).manhattanLength();
            });
            for (const QPoint& cut : cuts) {
                if (cut == w.points.last()) break;
                part.points << cut;
                split << part;
                part = Wire{doc.nextId(QLatin1Char('w')), {cut}};
            }
            if (part.points.last() != b) part.points << b;
        }
        if (part.points.size() >= 2) split << part;
    }

    QVector<Wire> unique;
    for (const Wire& w : split) {
        const QVector<QPoint> reversed(w.points.rbegin(), w.points.rend());
        bool duplicate = w.points.first() == w.points.last();
        for (const Wire& u : unique) duplicate = duplicate || u.points == w.points || u.points == reversed;
        if (!duplicate) unique << w;
    }

    const QSet<QPoint> pinSet(pins.begin(), pins.end());
    for (bool changed = true; changed;) {
        changed = false;
        QHash<QPoint, QVector<int>> ends;
        for (int i = 0; i < unique.size(); ++i) {
            ends[unique[i].points.first()] << i;
            ends[unique[i].points.last()] << i;
        }
        for (int i = 0; i < unique.size() && !changed; ++i)
            for (const QPoint& p : {unique[i].points.first(), unique[i].points.last()}) {
                const QVector<int> at = ends.value(p);
                if (at.size() != 2 || at[0] == at[1] || pinSet.contains(p)) continue;
                Wire& a = unique[at[0]];
                Wire b = unique[at[1]];
                if (a.points.last() != p) std::reverse(a.points.begin(), a.points.end());
                if (b.points.first() != p) std::reverse(b.points.begin(), b.points.end());
                a.points = simplified(a.points + b.points);
                unique.removeAt(at[1]);
                changed = true;
                break;
            }
        if (changed) unique.removeIf([](const Wire& w) { return w.points.size() < 2; });
    }
    doc.wires = unique;
}

void moveSelection(Document& doc, const QSet<QString>& ids, QPoint delta)
{
    transform(doc, ids, [delta](Component& c) { c.pos += delta; }, [delta](QPoint p) { return p + delta; });
}

void rotateSelection(Document& doc, const QSet<QString>& ids)
{
    const QPoint o = selectionCenter(doc, ids);
    auto turn = [o](QPoint p) {
        p -= o;
        return o + QPoint(-p.y(), p.x());
    };
    transform(doc, ids, [turn](Component& c) {
        c.pos = turn(c.pos);
        c.rotation = (c.rotation + 1) % 4;
        c.refMoved = c.valueMoved = false;
    }, turn);
}

void mirrorSelection(Document& doc, const QSet<QString>& ids)
{
    const QPoint o = selectionCenter(doc, ids);
    auto flip = [o](QPoint p) { return QPoint(2 * o.x() - p.x(), p.y()); };
    transform(doc, ids, [flip](Component& c) {
        c.pos = flip(c.pos);
        c.mirrored = !c.mirrored;
        c.rotation = (4 - c.rotation) % 4;
        c.refMoved = c.valueMoved = false;
    }, flip);
}

void removeSelection(Document& doc, const QSet<QString>& ids)
{
    doc.components.removeIf([&](const Component& c) { return ids.contains(c.id); });
    doc.wires.removeIf([&](const Wire& w) { return ids.contains(w.id); });
    doc.traces.removeIf([&](const TraceSpec& t) { return ids.contains(t.componentId); });
    normalize(doc);
}

QVector<QPoint> junctions(const Document& doc)
{
    QHash<QPoint, int> degree;
    for (const Wire& w : doc.wires) {
        ++degree[w.points.first()];
        ++degree[w.points.last()];
    }
    for (const Component& c : doc.components) {
        const PartDef* def = Library::part(c.libraryId);
        if (!def || def->spice == PartDef::NetLabel || def->spice == PartDef::Probe) continue;
        for (const PinDef& pin : def->pins) ++degree[c.toScene(pin.pos)];
    }
    QVector<QPoint> out;
    for (auto it = degree.cbegin(); it != degree.cend(); ++it)
        if (it.value() >= 3) out << it.key();
    std::sort(out.begin(), out.end(), [](QPoint a, QPoint b) {
        return a.y() != b.y() ? a.y() < b.y() : a.x() < b.x();
    });
    return out;
}

bool isPlainCrossing(const Document& doc, QPoint p)
{
    int through = 0;
    for (const Wire& w : doc.wires) {
        if (w.points.first() == p || w.points.last() == p) return false;
        for (int i = 1; i < w.points.size(); ++i)
            if (onSegment(w.points[i - 1], w.points[i], p)) {
                ++through;
                break;
            }
    }
    return through >= 2;
}

}
