// Birden çok yerde geçen Türkçe metinler ve komut tanımları. Menü, araç çubuğu ipuçları ve
// kısayol listesi aynı tablodan üretilir.
#pragma once
#include "editor/Session.h"
// Yerel dosya varsa adın yanına öğrenci numarasını da ekler: "Metin::kOgrenci" tanımlar.
#if __has_include("ui/Kunye.yerel.h")
#include "ui/Kunye.yerel.h"
#endif

namespace Metin {

inline const QString kUygulama = QStringLiteral("Devre Atölyesi");
inline const QString kProje = QStringLiteral("Elektronik 1 Proje Ödevi");
#if !__has_include("ui/Kunye.yerel.h")
inline const QString kOgrenci = QStringLiteral("Onur Teryakioğlu");
#endif
inline const QString kUniversite = QStringLiteral("Marmara Üniversitesi");
inline const QString kBolum = QStringLiteral("Elektrik-Elektronik Mühendisliği · 3. dönem projesi");
inline const QString kEgitimNotu = QStringLiteral(
    "Devre Atölyesi bir eğitim simülasyonudur. Sonuçlar gerçek donanım ölçümü ya da güvenlik onayı yerine geçmez.");
inline const QString kBosOkuma = QStringLiteral("- - - -");
inline const QString kDosyaSuzgeci = QStringLiteral("Devre Atölyesi projesi (*.devreatolyesi)");

struct Komut {
    const char* anahtar;
    const char16_t* ad;
    const char* kisayol;
    const char16_t* aciklama;
};

const QVector<Komut>& komutlar();
const Komut& komut(const char* anahtar);

QString durum(Session::SimState state);
QString analiz(AnalysisSettings::Type type);

}
