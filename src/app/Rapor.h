// Deney raporu: şema, eleman listesi, grafik, ölçümler ve yorum tek PDF belgesinde.
#pragma once
#include "editor/Session.h"

#include <QImage>

namespace Rapor {

struct Icerik {
    QString hazirlayan;
    QString yorum;
    QImage sema;
    QVector<QStringList> olcumler;  // ilk satır başlık
};

bool yaz(Session* session, const Icerik& icerik, const QString& yol);

}
