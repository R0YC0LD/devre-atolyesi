#pragma once
#include "domain/Document.h"

#include <QHash>

struct PinRef {
    QString componentId;
    int pin = 0;
    bool operator==(const PinRef& o) const { return componentId == o.componentId && pin == o.pin; }
};
inline size_t qHash(const PinRef& p, size_t seed = 0) { return qHash(p.componentId, seed) ^ size_t(p.pin * 7919); }

struct Net {
    QString name;       // Arayüzde görünen ad
    QString spiceName;  // Netlistteki düğüm; referans için "0"
    bool ground = false;
    QVector<PinRef> pins;  // Toprak, etiket ve prob dışındaki uçlar
    QVector<QString> wireIds;
    QPoint anchor;
};

struct NetMap {
    QVector<Net> nets;
    QHash<PinRef, int> byPin;
    QHash<QString, int> byWire;

    int netOf(const QString& componentId, int pin) const { return byPin.value({componentId, pin}, -1); }
    int find(const QString& name) const;
    int at(const Document& doc, QPoint p) const;
};

namespace Connectivity {
NetMap extract(const Document& doc);
}
