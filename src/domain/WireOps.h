// Tel geometrisi işlemleri. Elektriksel bağlantı kuralı:
//  - Bir telin ucu veya bir pin başka bir telin üzerine gelirse bağlanır.
//  - Yalnızca kesişen iki tel bağlı değildir; "bağla" komutu telleri o noktada böler.
#pragma once
#include "domain/Document.h"

namespace WireOps {

QVector<QPoint> allPins(const Document& doc);
// Telleri bağlantı noktalarında böler, gereksiz parçaları birleştirir.
void normalize(Document& doc, const QVector<QPoint>& extraSplits = {});

void moveSelection(Document& doc, const QSet<QString>& ids, QPoint delta);
void rotateSelection(Document& doc, const QSet<QString>& ids);
void mirrorSelection(Document& doc, const QSet<QString>& ids);
void removeSelection(Document& doc, const QSet<QString>& ids);

// Üç veya daha çok tel ucu/pinin buluştuğu, işaretle gösterilecek noktalar.
QVector<QPoint> junctions(const Document& doc);
// Kesişen fakat bağlı olmayan iki telin ortak noktası.
bool isPlainCrossing(const Document& doc, QPoint p);
bool onSegment(QPoint a, QPoint b, QPoint p);
QPoint snap(QPointF p);

}
