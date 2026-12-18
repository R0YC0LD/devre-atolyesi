// Seçili elemanın formüllerle hesabı. Değerler son çözümün okuma noktasından gelir, formül sonucu
// simülatörün bulduğu değerle yan yana gösterilir. Formüller ve açıklamalar HTML'dir (alt simge için <sub>).
#pragma once
#include "library/Library.h"

#include <QString>
#include <QStringList>
#include <QVector>

struct HesapSatiri {
    QString ad;
    QString formul;
    QString yerine;  // sayıların yerine konmuş hali
    QString sonuc;
    QString aciklama;
};

struct HesapBolumu {
    QString baslik;
    QVector<HesapSatiri> satirlar;
};

struct Hesap {
    QString baslik;
    QString durum;     // çalışma bölgesi veya devre türü
    QString okuma;     // "t = 5 ms"
    QString bos;       // hesap yapılamıyorsa nedeni
    QVector<HesapBolumu> bolumler;
    QStringList uyarilar;
    QStringList bilgiler;
    const VeriSayfasi* veri = nullptr;
    QString veriKosulu;
};
