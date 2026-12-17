#include "domain/Router.h"
#include "library/Library.h"

#include <QHash>
#include <QRect>
#include <climits>
#include <queue>

namespace {

constexpr int kMargin = 12;
constexpr int kBend = 4;
constexpr int kCross = 3;
constexpr int kThroughBody = 12;
const QPoint kSteps[4] = {{1, 0}, {0, 1}, {-1, 0}, {0, -1}};

struct Occupancy {
    QSet<QPoint> nodes;
    QSet<QPoint> horizontal;
    QSet<QPoint> vertical;
    QVector<QRect> bodies;
};

Occupancy occupancy(const Document& doc)
{
    Occupancy o;
    for (const Component& c : doc.components) {
        const PartDef* def = Library::part(c.libraryId);
        if (!def || def->pins.isEmpty()) continue;
        QRect box(c.pos / kGrid, QSize(1, 1));
        for (const PinDef& pin : def->pins) {
            const QPoint p = c.toScene(pin.pos) / kGrid;
            o.nodes.insert(p);
            box |= QRect(p, QSize(1, 1));
        }
        if (def->pins.size() > 1) {
            if (box.width() == 1) box.adjust(-1, 1, 1, -1);
            else if (box.height() == 1) box.adjust(1, -1, -1, 1);
            o.bodies << box;
        }
    }
    for (const Wire& w : doc.wires) {
        for (const QPoint& p : w.points) o.nodes.insert(p / kGrid);
        for (int i = 1; i < w.points.size(); ++i) {
            const QPoint a = w.points[i - 1] / kGrid, b = w.points[i] / kGrid;
            const QPoint d(b.x() > a.x() ? 1 : b.x() < a.x() ? -1 : 0, b.y() > a.y() ? 1 : b.y() < a.y() ? -1 : 0);
            if (d.x() != 0 && d.y() != 0) continue;
            for (QPoint p = a;; p += d) {
                (d.x() != 0 ? o.horizontal : o.vertical).insert(p);
                if (p == b) break;
            }
        }
    }
    return o;
}

}

QVector<QPoint> Router::route(const Document& doc, QPoint fromScene, QPoint toScene)
{
    const QPoint from = fromScene / kGrid, to = toScene / kGrid;
    const Occupancy o = occupancy(doc);
    QRect area = QRect(from, QSize(1, 1)) | QRect(to, QSize(1, 1));
    area.adjust(-kMargin, -kMargin, kMargin, kMargin);

    const int w = area.width(), h = area.height();
    auto index = [&](QPoint p, int dir) { return ((p.y() - area.top()) * w + (p.x() - area.left())) * 4 + dir; };
    auto cell = [&](int i) { return QPoint(area.left() + (i / 4) % w, area.top() + (i / 4) / w); };
    QVector<int> cost(w * h * 4, INT_MAX), previous(w * h * 4, -1);
    using Entry = std::pair<int, int>;
    std::priority_queue<Entry, std::vector<Entry>, std::greater<Entry>> open;
    for (int d = 0; d < 4; ++d) {
        cost[index(from, d)] = 0;
        open.push({0, index(from, d)});
    }

    while (!open.empty()) {
        const auto [spent, at] = open.top();
        open.pop();
        if (spent > cost[at]) continue;
        const QPoint p = cell(at);
        const int dir = at % 4;
        if (p == to) {
            QVector<QPoint> path;
            for (int i = at; i >= 0; i = previous[i]) path.prepend(cell(i) * kGrid);
            return path;
        }
        const bool onWire = p != from && (o.horizontal.contains(p) || o.vertical.contains(p));
        for (int d = 0; d < 4; ++d) {
            if (p != from && (d == (dir + 2) % 4 || (d != dir && onWire))) continue;
            const QPoint q = p + kSteps[d];
            if (!area.contains(q)) continue;
            const QSet<QPoint>& parallel = d % 2 == 0 ? o.horizontal : o.vertical;
            const QSet<QPoint>& crossing = d % 2 == 0 ? o.vertical : o.horizontal;
            if (q != to && (o.nodes.contains(q) || parallel.contains(q))) continue;
            int next = spent + 1;
            if (p != from && d != dir) next += kBend;
            if (q != to && crossing.contains(q)) next += kCross;
            for (const QRect& body : o.bodies)
                if (q != to && body.contains(q)) next += kThroughBody;
            const int i = index(q, d);
            if (next < cost[i]) {
                cost[i] = next;
                previous[i] = at;
                open.push({next, i});
            }
        }
    }
    return {};
}
