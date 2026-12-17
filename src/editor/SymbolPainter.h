// Devre sembolleri bu proje için sıfırdan çizilmiştir; dış sembol kütüphanesi kullanılmaz.
#pragma once
#include "domain/Document.h"

#include <QPainter>
#include <QPixmap>

namespace SymbolPainter {

// Painter başlangıç noktası elemanın konumu olmalıdır. Döndürme ve aynalama burada uygulanır,
// harf ve işaretler her yönde dik kalır.
void paint(QPainter& p, const Component& c, const QColor& part, const QColor& wire);
// Sembolün yerel (döndürülmemiş) gövde sınırı, uçlar dahil.
QRectF localBounds(const QString& libraryId);
QRectF sceneBounds(const Component& c);
QPixmap thumbnail(const QString& libraryId, QSize size, qreal ratio);

}
