// README ve kılavuz görsellerini gerçek pencereden üretir. Kullanım: tanitim_gorseli <klasör>
#include "app/MainWindow.h"
#include "app/Ornekler.h"
#include "app/Rapor.h"
#include "app/Splash.h"
#include "ui/BottomPanel.h"
#include "ui/Theme.h"

#include <QApplication>
#include <QFileInfo>
#include <QLocale>
#include <QStandardPaths>
#include <QStyleFactory>
#include <QTabBar>
#include <QtTest/QTest>
#include <tuple>

namespace {

QString klasor;

void cek(QWidget& w, const QString& ad)
{
    QTest::qWait(120);
    w.grab().save(klasor + u'/' + ad + QStringLiteral(".png"));
}

bool coz(MainWindow& w)
{
    w.session()->run();
    return QTest::qWaitFor([&] { return w.session()->state() != Session::Running; }, 20000) && w.session()->state() == Session::Current;
}

void ac(MainWindow& w, int no, bool calistir = true)
{
    w.resize(1280, 720);
    w.show();
    for (const Ornekler::Ornek& o : Ornekler::liste())
        if (QFileInfo(o.dosya).fileName().startsWith(QString::number(no) + u'-')) w.openExample(o.dosya);
    QTest::qWait(150);
    w.view()->zoomToFit();
    if (calistir && !coz(w)) qWarning("devre %d çözülemedi", no);
}

QString kimlik(MainWindow& w, const char* ref)
{
    for (const Component& c : w.session()->doc().components)
        if (c.refdes == QLatin1String(ref)) return c.id;
    return {};
}

void ornek(int no, const QString& ad)
{
    MainWindow w;
    ac(w, no);
    cek(w, ad);
}

// Devre eleman eleman kurulur, sonra teller ve çözüm gelir.
void kurulum()
{
    MainWindow w;
    ac(w, 14, false);
    const Document tam = w.session()->doc();
    Document d = tam;
    d.components.clear();
    d.wires.clear();
    int kare = 0;
    auto cekKare = [&] { cek(w, QStringLiteral("kare-%1").arg(kare++, 2, 10, QLatin1Char('0'))); };
    auto uygula = [&] {
        w.session()->commit(QStringLiteral("Çiz"), d);
        cekKare();
    };
    uygula();
    for (const Component& c : tam.components) {
        d.components << c;
        uygula();
    }
    for (const Wire& t : tam.wires) {
        d.wires << t;
        uygula();
    }
    coz(w);
    cekKare();
}

}

int main(int argc, char** argv)
{
    QStandardPaths::setTestModeEnabled(true);
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("DevreAtolyesiTanitim"));
    QApplication::setStyle(QStyleFactory::create(QStringLiteral("Fusion")));
    QApplication::setFont(Theme::uiFont());
    QLocale::setDefault(QLocale(QLocale::Turkish, QLocale::Turkey));
    if (argc < 2) return 1;
    klasor = QString::fromLocal8Bit(argv[1]);

    ornek(16, QStringLiteral("ana-pencere"));
    ornek(8, QStringLiteral("bode"));
    ornek(10, QStringLiteral("transistor-egrileri"));
    {
        MainWindow w;
        Tercihler t;
        t.tema = Tercihler::Koyu;
        w.applyPreferences(t);
        ac(w, 53);
        cek(w, QStringLiteral("koyu-tema"));
        t.tema = Tercihler::Acik;
        w.applyPreferences(t);
    }
    {
        MainWindow w;
        ac(w, 2);
        w.session()->startSweep(kimlik(w, "R1"), QStringLiteral("deger"), {470, 1000, 2200, 4700});
        QTest::qWaitFor([&] { return !w.session()->sweeping(); }, 20000);
        cek(w, QStringLiteral("deger-tarama"));
    }
    {
        MainWindow w;
        ac(w, 4);
        w.view()->setSelection({kimlik(w, "Q1")});
        cek(w, QStringLiteral("calisma-bolgesi"));
    }
    {
        MainWindow w;
        ac(w, 25);
        for (QTabBar* b : w.findChildren<QTabBar*>(QStringLiteral("kitaplikSekmesi"))) b->setCurrentIndex(1);
        cek(w, QStringLiteral("hazir-devreler"));
        Rapor::yaz(w.session(), {{}, QStringLiteral("İki zener ters yönde seri olduğundan çıkış her iki yönde zener gerilimi artı bir diyot düşümünde kırpılır."),
                                 MainWindow::schematicImage(w.view()), w.bottom()->measurements()}, klasor + QStringLiteral("/rapor.pdf"));
    }
    for (const auto& [no, ref, ad] : {std::tuple{4, "Q1", "hesap-transistor"}, std::tuple{53, "U1", "hesap-555"}}) {
        MainWindow w;
        ac(w, no);
        w.resize(1440, 900);
        w.view()->zoomToFit();
        w.view()->setSelection({kimlik(w, ref)});
        w.bottom()->setCurrentIndex(BottomPanel::Calc);
        cek(w, QString::fromLatin1(ad));
    }
    {
        // Açılış kendi adımlarını gerçekten çalıştırır; görüntü bütün adımlar bittikten sonra alınır.
        Splash s(false);
        s.standartAdimlar(Tercihler(), [] {});
        s.start([] {});
        QTest::qWait(9300);
        cek(s, QStringLiteral("acilis"));
    }
    kurulum();
    return 0;
}
