#pragma once
#include "domain/Document.h"

// Programla gelen ders devreleri: EXE yanındaki "examples" klasöründen okunur.
namespace Ornekler {

struct Ornek {
    QString dosya;
    QString baslik;
    QString konu;
    QString grup;
    Document belge;
};

QString klasor();
const QVector<Ornek>& liste();

}
