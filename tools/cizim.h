// Hazır devre dosyalarını üreten çizim yardımcıları. Koordinatlar ızgara adımıdır.
#pragma once
#include "domain/WireOps.h"
#include "library/Library.h"

#include <utility>
#include <vector>

struct Cizim {
    Document d;
    QString grup = QStringLiteral("Temel devreler");

    Cizim() = default;
    explicit Cizim(const char* baslikGrubu) : grup(QString::fromUtf8(baslikGrubu)) {}

    Component& ekle(const char* tur, int x, int y, int yon = 0)
    {
        d.components << Library::create(d, QString::fromLatin1(tur), QPoint(x, y) * kGrid);
        d.components.last().rotation = yon;
        return d.components.last();
    }
    QString parca(const char* tur, const char* ad, int x, int y, int yon, std::initializer_list<std::pair<const char*, double>> degerler)
    {
        Component& c = ekle(tur, x, y, yon);
        c.refdes = QString::fromLatin1(ad);
        for (const auto& [anahtar, deger] : degerler) c.props[QString::fromLatin1(anahtar)] = PropertyValue::num(deger);
        return c.id;
    }
    void etiket(const char* ad, int x, int y, int yon = 0) { ekle("netlabel", x, y, yon).props[QStringLiteral("ad")] = PropertyValue::str(QString::fromLatin1(ad)); }
    void not_(const QString& metin, int x, int y) { ekle("note", x, y).props[QStringLiteral("metin")] = PropertyValue::str(metin); }
    void tel(std::initializer_list<QPoint> noktalar)
    {
        Wire w;
        w.id = d.nextId(QLatin1Char('w'));
        for (const QPoint& p : noktalar) w.points << p * kGrid;
        d.wires << w;
    }
    void gecici(double sure, double adim)
    {
        d.analysis.type = AnalysisSettings::Transient;
        d.analysis.stopTime = sure;
        d.analysis.maxStep = adim;
    }
    void iz(const QString& id, int pin, TraceSpec::Kind tur = TraceSpec::Voltage) { d.traces << TraceSpec{tur, id, pin}; }
    void ders(const QString& baslik, const QString& konu, const QString& amac, const QStringList& adimlar)
    {
        d.title = baslik;
        d.lesson = {grup, konu, amac, adimlar};
    }
};

// Doğrultucu, kırpıcı, kenetleyici, opamp ve diğer hazır devreler: dosya adı ve çizim.
std::vector<std::pair<const char*, Cizim>> hazirDevreler();
