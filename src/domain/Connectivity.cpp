#include "domain/Connectivity.h"
#include "domain/DisjointSet.h"
#include "domain/WireOps.h"
#include "library/Library.h"

namespace {

QString asciiNode(const QString& label)
{
    static const QHash<QChar, QChar> turkish{
        {u'ç', u'c'}, {u'ğ', u'g'}, {u'ı', u'i'}, {u'ö', u'o'}, {u'ş', u's'}, {u'ü', u'u'},
        {u'Ç', u'c'}, {u'Ğ', u'g'}, {u'İ', u'i'}, {u'Ö', u'o'}, {u'Ş', u's'}, {u'Ü', u'u'}};
    QString out;
    for (QChar ch : label) {
        ch = turkish.value(ch, ch);
        out += ch.unicode() < 128 && ch.isLetterOrNumber() ? ch.toLower() : QChar(u'_');
    }
    // Rakamla başlayan ve ngspice'ta özel anlamı olan adlar düğüm adı olarak kullanılamaz.
    static const QSet<QString> reserved{QStringLiteral("time"), QStringLiteral("all"), QStringLiteral("temp")};
    return out.at(0).isDigit() || reserved.contains(out) ? QStringLiteral("n_") + out : out;
}

bool isGroundName(const QString& s) { return s == u"0" || s.compare(u"GND", Qt::CaseInsensitive) == 0; }

}

int NetMap::find(const QString& name) const
{
    for (int i = 0; i < nets.size(); ++i)
        if (nets[i].name.compare(name, Qt::CaseInsensitive) == 0) return i;
    return -1;
}

int NetMap::at(const Document& doc, QPoint p) const
{
    for (const Component& c : doc.components)
        if (const PartDef* def = Library::part(c.libraryId))
            for (int i = 0; i < def->pins.size(); ++i)
                if (c.toScene(def->pins[i].pos) == p) return netOf(c.id, i);
    for (const Wire& w : doc.wires)
        for (int i = 1; i < w.points.size(); ++i)
            if (WireOps::onSegment(w.points[i - 1], w.points[i], p)) return byWire.value(w.id, -1);
    return -1;
}

NetMap Connectivity::extract(const Document& source)
{
    // Bölünmemiş teller de doğru sonuç versin diye kopya üzerinde çalışılır.
    Document doc = source;
    WireOps::normalize(doc);

    DisjointSet sets;
    QHash<QPoint, int> node;
    auto nodeAt = [&](QPoint p) {
        auto it = node.find(p);
        if (it == node.end()) it = node.insert(p, sets.add());
        return *it;
    };

    for (const Wire& w : doc.wires) sets.join(nodeAt(w.points.first()), nodeAt(w.points.last()));

    QHash<QString, int> labelNode;
    int groundNode = -1;
    auto joinGround = [&](int n) {
        if (groundNode < 0) groundNode = n;
        else sets.join(n, groundNode);
    };
    for (const Component& c : doc.components) {
        const PartDef* def = Library::part(c.libraryId);
        if (!def) continue;
        for (const PinDef& pin : def->pins) nodeAt(c.toScene(pin.pos));
        if (def->spice == PartDef::Ground) joinGround(nodeAt(c.pos));
        if (def->spice != PartDef::NetLabel) continue;
        const QString name = c.text(QStringLiteral("ad")).trimmed();
        if (isGroundName(name)) {
            joinGround(nodeAt(c.pos));
        } else if (!name.isEmpty()) {
            const QString folded = asciiNode(name);
            if (labelNode.contains(folded)) sets.join(nodeAt(c.pos), labelNode[folded]);
            else labelNode.insert(folded, nodeAt(c.pos));
        }
    }

    NetMap map;
    QHash<int, int> netOfRoot;
    auto netAt = [&](QPoint p) {
        const int root = sets.root(nodeAt(p));
        auto it = netOfRoot.find(root);
        if (it == netOfRoot.end()) {
            it = netOfRoot.insert(root, int(map.nets.size()));
            Net n;
            n.anchor = p;
            map.nets << n;
        }
        return *it;
    };

    // Önce gerçek elemanlar dolaşılır; net numaraları etiket eklemekten etkilenmez.
    for (int pass = 0; pass < 2; ++pass)
        for (const Component& c : doc.components) {
            const PartDef* def = Library::part(c.libraryId);
            if (!def) continue;
            const bool marker = def->spice == PartDef::NetLabel || def->spice == PartDef::Probe;
            if (marker != (pass == 1)) continue;
            for (int i = 0; i < def->pins.size(); ++i) {
                const int n = netAt(c.toScene(def->pins[i].pos));
                map.byPin.insert({c.id, i}, n);
                if (!marker && def->spice != PartDef::Ground) map.nets[n].pins << PinRef{c.id, i};
                if (def->spice != PartDef::NetLabel || !map.nets[n].name.isEmpty()) continue;
                const QString name = c.text(QStringLiteral("ad")).trimmed();
                if (name.isEmpty() || isGroundName(name)) continue;
                map.nets[n].name = name;
                map.nets[n].spiceName = asciiNode(name);
            }
        }
    for (const Wire& w : doc.wires) netAt(w.points.first());
    for (const Wire& w : source.wires) {
        const int n = netAt(w.points.first());
        map.byWire.insert(w.id, n);
        map.nets[n].wireIds << w.id;
    }

    const int groundRoot = groundNode >= 0 ? sets.root(groundNode) : -1;
    if (netOfRoot.contains(groundRoot)) {
        Net& g = map.nets[netOfRoot[groundRoot]];
        g.ground = true;
        g.name = QStringLiteral("GND");
        g.spiceName = QStringLiteral("0");
    }

    QSet<QString> taken;
    for (const Net& n : map.nets) taken.insert(n.spiceName);
    int counter = 0;
    for (Net& n : map.nets) {
        if (!n.spiceName.isEmpty()) continue;
        do n.spiceName = QStringLiteral("n%1").arg(++counter);
        while (taken.contains(n.spiceName));
        n.name = n.spiceName.toUpper();
    }
    return map;
}
