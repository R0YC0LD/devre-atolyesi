#pragma once
#include "domain/Document.h"

namespace Router {

// İki nokta arasında, başka pin ve tel uçlarına değmeyen eksene paralel yol arar.
// Mevcut tellerin yalnızca dik geçilmesine izin verir. Yol yoksa boş döner.
QVector<QPoint> route(const Document& doc, QPoint from, QPoint to);

}
