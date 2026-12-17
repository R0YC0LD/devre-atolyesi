#include "domain/Document.h"

QPoint Component::toScene(QPoint p) const
{
    if (mirrored) p.setX(-p.x());
    for (int i = 0; i < rotation; ++i) p = QPoint(-p.y(), p.x());
    return pos + p;
}

Component* Document::find(const QString& id)
{
    for (Component& c : components)
        if (c.id == id) return &c;
    return nullptr;
}

const Component* Document::find(const QString& id) const
{
    return const_cast<Document*>(this)->find(id);
}

const Wire* Document::findWire(const QString& id) const
{
    for (const Wire& w : wires)
        if (w.id == id) return &w;
    return nullptr;
}

QString Document::nextRefdes(const QString& prefix) const
{
    if (prefix.isEmpty()) return {};
    for (int n = 1;; ++n) {
        const QString candidate = prefix + QString::number(n);
        bool used = false;
        for (const Component& c : components)
            used = used || c.refdes.compare(candidate, Qt::CaseInsensitive) == 0;
        if (!used) return candidate;
    }
}
