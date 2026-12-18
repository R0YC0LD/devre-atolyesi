// Hazır devrelerdeki her elemanın hesap sayfası üretilir. Formülle bulunan değer simülatörün değerinden
// fazla saparsa veya sonuç sütununda değer çıkmazsa test kalır. Dosya adı verilirse bütün sayfalar oraya yazılır.
#include "app/MainWindow.h"
#include "app/Ornekler.h"
#include "editor/Session.h"
#include "editor/SchematicView.h"
#include "ui/BottomPanel.h"

#include <QApplication>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QStyleFactory>
#include <QTest>
#include <QTextStream>
#include <cstdio>

namespace {

int gecti = 0, kaldi = 0;

void kontrol(bool tamam, const QString& ad)
{
    (tamam ? gecti : kaldi)++;
    if (!tamam) std::printf("  HATA  %s\n", ad.toUtf8().constData());
}

QString duz(QString s)
{
    s.replace(QRegularExpression(QStringLiteral("<sub>([^<]*)</sub>")), QStringLiteral("\\1"));
    s.replace(QRegularExpression(QStringLiteral("<sup>([^<]*)</sup>")), QStringLiteral("^\\1"));
    return s;
}

// Formülün kendisi yaklaşık olan satırlar (ideal opamp, doğrusal zener modeli, yük doğrusu) için daha geniş pay.
double pay(const QString& bolum, const QString& satir)
{
    if (satir.contains(u"Giriş direnci")) return 0.25;
    if (satir.contains(u"Geçiş iletkenliği") && bolum.contains(u"hibrit")) return 0.15;
    if (bolum.contains(u"Shockley")) return 0.06;
    if (bolum.contains(u"Kutuplama") || bolum.contains(u"Zener değerleri") || satir.contains(u"Çıkış (ideal")) return 0.08;
    if (bolum.contains(u"Kare yasası") || bolum.contains(u"Trafo") || bolum.contains(u"555") || bolum.contains(u"Köprü")) return 0.1;
    if (bolum.contains(u"Kondansatör") || satir.contains(u"Uç gerilimi")) return 0.15;
    return 0.03;
}

}

int main(int argc, char** argv)
{
    QApplication app(argc, argv);
    QApplication::setStyle(QStyleFactory::create(QStringLiteral("Fusion")));
    QLocale::setDefault(QLocale(QLocale::Turkish, QLocale::Turkey));
    QFile dosya(argc > 1 ? QString::fromLocal8Bit(argv[1]) : QString());
    QTextStream yaz(&dosya);
    if (argc > 1) dosya.open(QIODevice::WriteOnly | QIODevice::Text);
    static const QRegularExpression farkRe(QStringLiteral("fark %([0-9]+,?[0-9]*)"));
    int sayfa = 0;
    MainWindow w;
    for (const Ornekler::Ornek& o : Ornekler::liste()) {
        const QString ad = QFileInfo(o.dosya).completeBaseName();
        w.openExample(o.dosya);
        Session* s = w.session();
        s->run();
        (void)QTest::qWaitFor([s] { return s->state() != Session::Running && s->state() != Session::Stale; }, 20000);
        kontrol(s->state() == Session::Current, ad + QStringLiteral(" çözülemedi"));
        if (argc > 1) yaz << "\n######## " << ad << "\n";
        for (const Component& c : s->doc().components) {
            const Hesap h = s->hesap(c);
            if (h.bolumler.isEmpty()) continue;
            ++sayfa;
            if (argc > 1) {
                yaz << "\n== " << h.baslik << " | " << h.durum << " | " << h.okuma << "\n";
                for (const QString& u : h.uyarilar) yaz << "  UYARI " << duz(u) << "\n";
                for (const QString& b : h.bilgiler) yaz << "  BİLGİ " << duz(b) << "\n";
            }
            for (const HesapBolumu& b : h.bolumler) {
                if (argc > 1) yaz << "  [" << b.baslik << "]\n";
                for (const HesapSatiri& r : b.satirlar) {
                    if (argc > 1) yaz << "    " << r.ad << ": " << duz(r.formul) << "  " << duz(r.yerine) << "  => " << duz(r.sonuc) << (r.aciklama.isEmpty() ? QString() : QStringLiteral("  (") + duz(r.aciklama) + u')') << "\n";
                    const QString yer = QStringLiteral("%1 %2 %3: %4").arg(ad, c.refdes, b.baslik, r.ad);
                    kontrol(!r.sonuc.isEmpty() && r.sonuc != u"-" && !r.sonuc.startsWith(u"- ") && !r.sonuc.contains(QStringLiteral("nan")), yer + QStringLiteral(" sonuç yok"));
                    kontrol(!r.yerine.contains(QStringLiteral("nan")) && !r.yerine.contains(QStringLiteral(" - ")), yer + QStringLiteral(" yerine koymada eksik değer: ") + duz(r.yerine));
                    static const QRegularExpression uzun(QStringLiteral("[0-9]{12,}"));
                    kontrol(!uzun.match(r.sonuc + r.yerine + r.aciklama).hasMatch(), yer + QStringLiteral(" anlamsız büyük sayı"));
                    const auto m = farkRe.match(r.aciklama);
                    if (m.hasMatch()) {
                        const double fark = QString(m.captured(1)).replace(u',', u'.').toDouble() / 100;
                        kontrol(fark <= pay(b.baslik, r.ad), yer + QStringLiteral(" formül ile simülatör farkı %") + m.captured(1));
                    }
                }
            }
        }
    }
    // İkinci argüman verilirse Hesap sekmesinin görüntüleri o klasöre yazılır.
    if (argc > 2) {
        const struct { const char* onEk; const char* ref; const char* ad; } kareler[] = {
            {"4-", "Q1", "hesap-bjt"}, {"5-", "D1", "hesap-zener"}, {"31-", "U1", "hesap-opamp"}, {"53-", "U1", "hesap-555"}, {"47-", "J1", "hesap-jfet"}, {"43-", "U1", "hesap-regulator"}};
        w.resize(1600, 1000);
        w.show();
        for (const auto& k : kareler) {
            for (const Ornekler::Ornek& o : Ornekler::liste())
                if (QFileInfo(o.dosya).fileName().startsWith(QString::fromLatin1(k.onEk))) w.openExample(o.dosya);
            Session* s = w.session();
            s->run();
            (void)QTest::qWaitFor([s] { return s->state() != Session::Running && s->state() != Session::Stale; }, 20000);
            for (const Component& c : s->doc().components)
                if (c.refdes == QLatin1String(k.ref)) w.view()->setSelection({c.id});
            w.bottom()->setCollapsed(false);
            w.bottom()->setCurrentIndex(BottomPanel::Calc);
            QTest::qWait(150);
            w.grab().save(QString::fromLocal8Bit(argv[2]) + u'/' + QString::fromLatin1(k.ad) + QStringLiteral(".png"));
        }
    }
    std::printf("%d hesap sayfası\n%d geçti, %d kaldı\n", sayfa, gecti, kaldi);
    return kaldi ? 1 : 0;
}
