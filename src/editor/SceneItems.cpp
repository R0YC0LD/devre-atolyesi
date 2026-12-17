#include "editor/SceneItems.h"
#include "domain/WireOps.h"
#include "editor/SymbolPainter.h"
#include "library/Library.h"
#include "ui/Theme.h"

#include <QFontMetricsF>
#include <QPainter>

namespace {

using namespace SceneItems;

constexpr int kLabelPixels = 12;

class ComponentItem : public QGraphicsItem {
public:
    ComponentItem(const Component& c, bool selected) : component_(c), selected_(selected)
    {
        setPos(c.pos);
        setData(IdKey, c.id);
        setData(RoleKey, ComponentRole);
        setZValue(2);
        body_ = SymbolPainter::sceneBounds(c).translated(-QPointF(c.pos));
    }
    QRectF boundingRect() const override { return body_.adjusted(-8, -8, 8, 8); }
    QPainterPath shape() const override
    {
        QPainterPath path;
        path.addRect(body_.adjusted(-2, -2, 2, 2));
        return path;
    }
    void paint(QPainter* p, const QStyleOptionGraphicsItem*, QWidget*) override
    {
        const Theme& t = Theme::current();
        SymbolPainter::paint(*p, component_, t.part, t.wire);
        if (!selected_) return;
        const QRectF r = body_.adjusted(-5, -5, 5, 5);
        p->setPen(QPen(t.selection, 1));
        p->setBrush(Qt::NoBrush);
        p->drawRect(r);
        p->setBrush(t.selection);
        for (const QPointF& corner : {r.topLeft(), r.topRight(), r.bottomLeft(), r.bottomRight()})
            p->drawRect(QRectF(corner - QPointF(2, 2), QSizeF(4, 4)));
    }

private:
    Component component_;
    bool selected_;
    QRectF body_;
};

class WireItem : public QGraphicsItem {
public:
    WireItem(const Wire& w, bool selected, bool highlighted) : selected_(selected), highlighted_(highlighted)
    {
        setData(IdKey, w.id);
        setData(RoleKey, WireRole);
        setZValue(selected ? 1.5 : 1);
        path_.moveTo(w.points.first());
        for (int i = 1; i < w.points.size(); ++i) path_.lineTo(w.points[i]);
    }
    QRectF boundingRect() const override { return path_.boundingRect().adjusted(-6, -6, 6, 6); }
    QPainterPath shape() const override
    {
        QPainterPathStroker s;
        s.setWidth(9);
        return s.createStroke(path_);
    }
    void paint(QPainter* p, const QStyleOptionGraphicsItem*, QWidget*) override
    {
        const Theme& t = Theme::current();
        p->setBrush(Qt::NoBrush);
        if (highlighted_ && !selected_) {
            QColor halo = t.wire;
            halo.setAlpha(50);
            p->setPen(QPen(halo, 8, Qt::SolidLine, Qt::SquareCap, Qt::MiterJoin));
            p->drawPath(path_);
        }
        p->setPen(QPen(selected_ ? t.selection : t.wire, selected_ ? 3 : 2, Qt::SolidLine, Qt::SquareCap, Qt::MiterJoin));
        p->drawPath(path_);
    }

private:
    QPainterPath path_;
    bool selected_;
    bool highlighted_;

public:
    void setHighlighted(bool on)
    {
        if (highlighted_ == on) return;
        highlighted_ = on;
        update();
    }
};

class TextItem : public QGraphicsItem {
public:
    TextItem(const QString& text, const QRectF& rect, const QColor& color, QFont font, Role role, const QString& id = {})
        : text_(text), rect_(rect), color_(color), font_(font)
    {
        setData(IdKey, id);
        setData(RoleKey, role);
        setZValue(3);
    }
    void setPlate(const QColor& fill, const QColor& line)
    {
        plate_ = true;
        fill_ = fill;
        line_ = line;
    }
    QRectF boundingRect() const override { return rect_.adjusted(-5, -2, 5, 2); }
    void paint(QPainter* p, const QStyleOptionGraphicsItem*, QWidget*) override
    {
        if (plate_) {
            p->setPen(QPen(line_, 1));
            p->setBrush(fill_);
            p->drawRect(rect_.adjusted(-4, -1, 4, 1));
        }
        p->setFont(font_);
        p->setPen(color_);
        p->drawText(rect_.adjusted(-1, -2, 4, 2), Qt::AlignLeft | Qt::AlignVCenter, text_);
    }

private:
    QString text_;
    QRectF rect_;
    QColor color_;
    QFont font_;
    bool plate_ = false;
    QColor fill_, line_;
};

class DotItem : public QGraphicsItem {
public:
    explicit DotItem(QPointF at)
    {
        setPos(at);
        setData(RoleKey, DecorationRole);
        setZValue(2.5);
    }
    QRectF boundingRect() const override { return {-5, -5, 10, 10}; }
    void paint(QPainter* p, const QStyleOptionGraphicsItem*, QWidget*) override
    {
        p->setPen(Qt::NoPen);
        p->setBrush(Theme::current().wire);
        p->drawEllipse(QPointF(), 3.8, 3.8);
    }
};

class PinItem : public QGraphicsItem {
public:
    explicit PinItem(QPointF at)
    {
        setPos(at);
        setData(RoleKey, DecorationRole);
        setZValue(2.4);
    }
    QRectF boundingRect() const override { return {-4, -4, 8, 8}; }
    void paint(QPainter* p, const QStyleOptionGraphicsItem*, QWidget*) override
    {
        const Theme& t = Theme::current();
        p->setPen(QPen(t.part, 1.2));
        p->setBrush(t.canvas);
        p->drawRect(QRectF(-2.5, -2.5, 5, 5));
    }
};

class MarkerItem : public QGraphicsItem {
public:
    MarkerItem(QPointF at, const Finding& f) : error_(f.severity == Finding::Error)
    {
        setPos(at);
        setData(RoleKey, DecorationRole);
        setToolTip(f.message);
        setZValue(5);
    }
    QRectF boundingRect() const override { return {-9, -9, 18, 18}; }
    void paint(QPainter* p, const QStyleOptionGraphicsItem*, QWidget*) override
    {
        const Theme& t = Theme::current();
        p->setPen(QPen(t.canvas, 1));
        p->setBrush(error_ ? t.error : t.warning);
        if (error_) p->drawRect(QRectF(-7, -7, 14, 14));
        else p->drawPolygon(QPolygonF{{0, -8}, {8, 7}, {-8, 7}});
        p->setPen(t.canvas);
        p->setFont(Theme::uiFont(11, QFont::Bold));
        p->drawText(QRectF(-8, error_ ? -8 : -6, 16, 15), Qt::AlignCenter, QStringLiteral("!"));
    }

private:
    bool error_;
};

QSizeF textSize(const QString& s, const QFont& f)
{
    const QFontMetricsF m(f);
    return {std::ceil(m.horizontalAdvance(s)), std::ceil(m.height())};
}

class Layout {
public:
    explicit Layout(const Document& doc)
    {
        for (const Wire& w : doc.wires)
            for (int i = 1; i < w.points.size(); ++i)
                put(QRectF(QPointF(w.points[i - 1]), QPointF(w.points[i])).normalized().adjusted(-3, -3, 3, 3), 4);
        for (const Component& c : doc.components) put(SymbolPainter::sceneBounds(c), 4);
    }
    double cost(const QRectF& r) const
    {
        double sum = 0;
        each(r, [&](const QPoint& cell) {
            const auto found = cells_.constFind(cell);
            if (found == cells_.cend()) return;
            for (const Taken& o : *found) {
                // Birden çok hücreye yayılan dikdörtgen parça parça sayılır.
                const QRectF x = r.intersected(o.rect).intersected(QRectF(QPointF(cell) * kCell, QSizeF(kCell, kCell)));
                if (!x.isEmpty()) sum += o.weight * x.width() * x.height();
            }
        });
        return sum;
    }
    void occupy(const QRectF& r) { put(r, 5); }
    // Küçük sıra cezası, eşit durumda ilk adayın seçilmesini sağlar.
    int best(const QVector<QVector<QRectF>>& candidates) const
    {
        int at = 0;
        double lowest = 1e300;
        for (int i = 0; i < candidates.size(); ++i) {
            double c = i * 0.5;
            for (const QRectF& r : candidates[i]) c += cost(r);
            if (c < lowest) {
                lowest = c;
                at = i;
            }
        }
        return at;
    }

private:
    struct Taken {
        QRectF rect;
        double weight;
    };
    static constexpr int kCell = 96;
    template <typename F>
    static void each(const QRectF& r, F f)
    {
        for (int y = int(std::floor(r.top() / kCell)); y <= int(std::floor(r.bottom() / kCell)); ++y)
            for (int x = int(std::floor(r.left() / kCell)); x <= int(std::floor(r.right() / kCell)); ++x) f(QPoint(x, y));
    }
    void put(const QRectF& r, double weight)
    {
        each(r, [&](const QPoint& cell) { cells_[cell] << Taken{r, weight}; });
    }

    QHash<QPoint, QVector<Taken>> cells_;
};

struct Line {
    QString text;
    QFont font;
    QColor color;
    Role role;
};

QVector<QRectF> stacked(const QVector<QSizeF>& sizes, QPointF anchor, qreal alignX, qreal alignY)
{
    qreal total = 0;
    for (const QSizeF& s : sizes) total += s.height() - 1;
    QVector<QRectF> out;
    qreal y = anchor.y() - total * alignY;
    for (const QSizeF& s : sizes) {
        out << QRectF(QPointF(anchor.x() - s.width() * alignX, y), s);
        y += s.height() - 1;
    }
    return out;
}

void addLabels(QGraphicsScene& scene, Layout& layout, const Session& session, const Component& c, const Options& options)
{
    const Theme& t = Theme::current();
    const PartDef* def = Library::part(c.libraryId);
    const bool current = session.state() == Session::Current;
    const QColor readingColor = current ? t.wire : t.inkMuted;
    QFont readingFont = Theme::uiFont(kLabelPixels, QFont::DemiBold);
    readingFont.setItalic(!current);

    if (def && def->spice == PartDef::NetLabel) {
        const QFont f = Theme::uiFont(kLabelPixels, QFont::DemiBold);
        const QString text = Library::valueLabel(c);
        const QSizeF s = textSize(text, f);
        const QPointF d = c.toScene({10, 0});
        QRectF r;
        if (d.x() > c.pos.x()) r = QRectF(d + QPointF(3, -s.height() / 2), s);
        else if (d.x() < c.pos.x()) r = QRectF(d + QPointF(-3 - s.width(), -s.height() / 2), s);
        else r = QRectF(d + QPointF(-s.width() / 2, d.y() > c.pos.y() ? 1 : -s.height() - 1), s);
        auto* item = new TextItem(text, r, t.wire, f, ValueRole, c.id);
        item->setPlate(t.canvas, t.wire);
        scene.addItem(item);
        layout.occupy(r);
        return;
    }
    if (def && def->spice == PartDef::None) {
        const QFont f = Theme::uiFont(13);
        const QString text = Library::valueLabel(c);
        const QRectF r(QPointF(c.pos) + QPointF(0, -8), textSize(text, f));
        scene.addItem(new TextItem(text, r, t.ink, f, ValueRole, c.id));
        layout.occupy(r);
        return;
    }

    QVector<Line> lines;
    if (!c.refdes.isEmpty() && !(def && def->spice == PartDef::Rail)) lines << Line{c.refdes, Theme::uiFont(kLabelPixels, QFont::DemiBold), t.ink, ReferenceRole};
    const bool meter = def && (def->spice == PartDef::Voltmeter || def->spice == PartDef::Ammeter);
    if (meter) {
        const QString reading = session.componentReading(c);
        lines << Line{reading.isEmpty() ? QStringLiteral("Çözüm yok") : reading,
                      reading.isEmpty() ? Theme::uiFont(kLabelPixels) : readingFont,
                      reading.isEmpty() ? t.inkMuted : readingColor, ValueRole};
    } else if (const QString v = Library::valueLabel(c); !v.isEmpty()) {
        lines << Line{v, Theme::uiFont(kLabelPixels), t.ink, ValueRole};
    }
    if (options.currents && !meter)
        if (QString i = session.componentReading(c); !i.isEmpty()) {
            if (def && def->pins.size() == 2) {
                // Akım birinci uçtan girdiğinde artıdır, ok gerçek yönü gösterir.
                QPoint d = c.toScene(def->pins[1].pos) - c.toScene(def->pins[0].pos);
                if (i.startsWith(u'-')) {
                    i.remove(0, 1);
                    d = -d;
                }
                i = (std::abs(d.x()) > std::abs(d.y()) ? (d.x() > 0 ? QStringLiteral("→ ") : QStringLiteral("← ")) : d.y() > 0 ? QStringLiteral("↓ ") : QStringLiteral("↑ ")) + i;
            }
            lines << Line{i, readingFont, readingColor, DecorationRole};
        }
    if (lines.isEmpty()) return;

    QVector<QSizeF> sizes;
    for (const Line& l : lines) sizes << textSize(l.text, l.font);
    const QRectF b = SymbolPainter::sceneBounds(c);
    const QPointF m = b.center();
    QVector<QVector<QRectF>> candidates;
    if (def && def->spice == PartDef::Rail) {
        // Besleme değeri çizginin dış tarafında durur.
        const QPointF tip = c.toScene({0, -12}) - QPointF(c.pos);
        const qreal x = tip.x() ? (tip.x() > 0 ? b.right() + 5 : b.left() - 5) : m.x(), y = tip.y() ? (tip.y() > 0 ? b.bottom() + 1 : b.top() - 1) : m.y();
        const auto at = stacked(sizes, {x, y}, tip.x() ? (tip.x() > 0 ? 0 : 1) : 0.5, tip.y() ? (tip.y() > 0 ? 0 : 1) : 0.5);
        for (int i = 0; i < lines.size(); ++i) {
            scene.addItem(new TextItem(lines[i].text, at[i], lines[i].color, lines[i].font, lines[i].role, c.id));
            layout.occupy(at[i]);
        }
        return;
    }
    const bool horizontal = b.width() > b.height() * 1.4;
    const auto above = stacked(sizes, {m.x(), b.top() - 3}, 0.5, 1), below = stacked(sizes, {m.x(), b.bottom() + 3}, 0.5, 0);
    const auto right = stacked(sizes, {b.right() + 9, m.y()}, 0, 0.5), left = stacked(sizes, {b.left() - 9, m.y()}, 1, 0.5);
    if (horizontal) {
        if (lines.size() >= 2) {
            QVector<QRectF> split = stacked(sizes.mid(0, 1), {m.x(), b.top() - 3}, 0.5, 1);
            split += stacked(sizes.mid(1), {m.x(), b.bottom() + 3}, 0.5, 0);
            candidates << split;
        }
        candidates << above << below << right << left;
    } else {
        candidates << right << left << above << below;
    }
    if (def && def->pins.size() > 2)
        // Uzak aday, pine takılı besleme değerinin yanından geçer.
        for (double away : {10.0, 28.0})
            for (double y : {b.top() + 4, b.bottom() - 4})
                for (double side : {1.0, -1.0})
                    candidates << stacked(sizes, {m.x() + side * (b.width() / 2 > 40 ? b.width() / 2 + away - 1 : away), y}, side > 0 ? 0 : 1, y < m.y() ? 1 : 0);
    const QVector<QRectF> chosen = candidates[layout.best(candidates)];
    for (int i = 0; i < lines.size(); ++i) {
        QRectF r = chosen[i];
        if (lines[i].role == ReferenceRole && c.refMoved) r.moveTopLeft(c.pos + c.refOffset);
        if (lines[i].role == ValueRole && c.valueMoved) r.moveTopLeft(c.pos + c.valueOffset);
        scene.addItem(new TextItem(lines[i].text, r, lines[i].color, lines[i].font, lines[i].role, c.id));
        layout.occupy(r);
    }
}

void addNetReadings(QGraphicsScene& scene, Layout& layout, const Session& session, const Document& doc)
{
    const Theme& t = Theme::current();
    const bool current = session.state() == Session::Current;
    QFont f = Theme::uiFont(11, QFont::DemiBold);
    f.setItalic(!current);
    const NetMap& nets = session.netlist().nets;
    QSet<int> rails;
    for (const Component& c : doc.components)
        if (const PartDef* def = Library::part(c.libraryId); def && def->spice == PartDef::Rail) rails << nets.netOf(c.id, 0);
    for (int n = 0; n < nets.nets.size(); ++n) {
        const QString text = session.netReading(n);
        if (text.isEmpty() || rails.contains(n)) continue;
        const QSizeF s = textSize(text, f);
        QVector<QVector<QRectF>> candidates;
        for (const QString& id : nets.nets[n].wireIds) {
            const Wire* w = doc.findWire(id);
            if (!w) continue;
            for (int i = 1; i < w->points.size(); ++i) {
                const QPointF a = w->points[i - 1], b = w->points[i], m = (a + b) / 2;
                if (a.y() == b.y())
                    candidates << QVector<QRectF>{QRectF(m + QPointF(-s.width() / 2, -s.height() - 5), s)}
                               << QVector<QRectF>{QRectF(m + QPointF(-s.width() / 2, 5), s)};
                else
                    candidates << QVector<QRectF>{QRectF(m + QPointF(8, -s.height() / 2), s)}
                               << QVector<QRectF>{QRectF(m + QPointF(-s.width() - 8, -s.height() / 2), s)};
            }
        }
        if (candidates.isEmpty()) {
            const QPointF a = nets.nets[n].anchor;
            for (double dy : {-s.height() - 6, 6.0, -s.height() - 28, 28.0})
                for (double dx : {6.0, -s.width() / 2, -s.width() - 6}) candidates << QVector<QRectF>{QRectF(a + QPointF(dx, dy), s)};
        }
        const QRectF r = candidates[layout.best(candidates)].first();
        auto* item = new TextItem(text, r, current ? t.wire : t.inkMuted, f, DecorationRole);
        item->setPlate(t.canvas, t.gridMajor);
        scene.addItem(item);
        layout.occupy(r);
    }
}

}

void SceneItems::highlight(QGraphicsScene& scene, const NetMap& nets, int net)
{
    const auto items = scene.items();
    for (QGraphicsItem* i : items)
        if (auto* w = dynamic_cast<WireItem*>(i)) w->setHighlighted(net >= 0 && nets.byWire.value(w->data(IdKey).toString(), -1) == net);
}

void SceneItems::populate(QGraphicsScene& scene, const Session& session, const Document& doc, const QSet<QString>& selection,
                          const Options& options)
{
    scene.clear();
    const NetMap& nets = session.netlist().nets;
    for (const Wire& w : doc.wires)
        scene.addItem(new WireItem(w, selection.contains(w.id),
                                   options.highlightNet >= 0 && nets.byWire.value(w.id, -1) == options.highlightNet));

    QSet<QPoint> wireEnds;
    for (const Wire& w : doc.wires) wireEnds << w.points.first() << w.points.last();
    QHash<QPoint, int> pinCount;
    for (const QPoint& p : WireOps::allPins(doc)) ++pinCount[p];

    Layout layout(doc);
    for (const Component& c : doc.components) scene.addItem(new ComponentItem(c, selection.contains(c.id)));
    auto fixed = [](const Component& c) {
        const PartDef* def = Library::part(c.libraryId);
        return def && (def->spice == PartDef::Rail || def->spice == PartDef::NetLabel);
    };
    for (bool first : {true, false})
        for (const Component& c : doc.components)
            if (fixed(c) == first) addLabels(scene, layout, session, c, options);
    if (options.voltages) addNetReadings(scene, layout, session, doc);

    if (options.decorations)
        for (auto it = pinCount.cbegin(); it != pinCount.cend(); ++it)
            if (it.value() == 1 && !wireEnds.contains(it.key())) scene.addItem(new PinItem(it.key()));
    for (const QPoint& p : WireOps::junctions(doc)) scene.addItem(new DotItem(p));

    if (!options.decorations) return;
    QSet<QString> marked;
    for (const Finding& f : session.findings()) {
        if (!f.hasPosition || (!f.componentId.isEmpty() && marked.contains(f.componentId))) continue;
        marked.insert(f.componentId);
        QPointF at = f.position;
        if (const Component* c = doc.find(f.componentId)) at = SymbolPainter::sceneBounds(*c).topLeft() - QPointF(6, 6);
        else at += QPointF(-12, -12);
        scene.addItem(new MarkerItem(at, f));
    }
}
