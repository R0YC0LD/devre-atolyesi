#pragma once
#include "editor/Session.h"

#include <QGraphicsItem>
#include <QGraphicsScene>

namespace SceneItems {

enum DataKey { IdKey, RoleKey };
enum Role { ComponentRole = 1, WireRole, ReferenceRole, ValueRole, DecorationRole };

struct Options {
    bool decorations = true;  // seçim, kural işaretleri
    bool voltages = true;
    bool currents = false;
    int highlightNet = -1;
};

// Sahneyi modelden yeniden kurar. Etiketler tellere ve diğer gövdelere çarpmayacak biçimde yerleşir.
void highlight(QGraphicsScene& scene, const NetMap& nets, int net);
void populate(QGraphicsScene& scene, const Session& session, const Document& doc, const QSet<QString>& selection,
              const Options& options);

}
