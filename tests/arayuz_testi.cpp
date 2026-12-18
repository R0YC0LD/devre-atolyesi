// Gerçek pencereyi fare ve klavye olaylarıyla sürer. Kullanım: arayuz_testi [görüntü klasörü]
#include "app/Kurtarma.h"
#include "app/MainWindow.h"
#include "app/Ornekler.h"
#include "app/Pencereler.h"
#include "app/Rapor.h"
#include "app/Splash.h"
#include "domain/WireOps.h"
#include "library/Library.h"
#include "persist/ProjectFile.h"
#include "sim/Measurement.h"
#include "ui/BottomPanel.h"
#include "ui/InstrumentPanel.h"
#include "ui/Theme.h"

#include <QApplication>
#include <QDir>
#include <QLineEdit>
#include <QMenu>
#include <QMessageBox>
#include <QProcess>
#include <QPushButton>
#include <QScrollBar>
#include <QStandardPaths>
#include <QStyleFactory>
#include <QTemporaryDir>
#include <QToolButton>
#include <QTreeWidget>
#include <QtTest/QTest>
#include <cmath>
#include <cstdio>

namespace {

int gecti = 0, kaldi = 0;
QString goruntuler;

void kontrol(bool tamam, const char* ad)
{
    (tamam ? gecti : kaldi)++;
    std::printf("  %s %s\n", tamam ? "tamam" : "HATA ", ad);
    std::fflush(stdout);
}

void cek(QWidget* w, const char* ad)
{
    QTest::qWait(60);
    if (!goruntuler.isEmpty()) w->grab().save(goruntuler + u'/' + QString::fromLatin1(ad) + QStringLiteral(".png"));
}

bool bekle(const std::function<bool()>& kosul, int ms = 15000)
{
    return QTest::qWaitFor([&] { return kosul(); }, ms);
}

bool cozuldu(Session* s)
{
    return bekle([s] { return s->state() != Session::Running && s->state() != Session::Stale; }) && s->state() == Session::Current;
}

QPoint ekran(SchematicView* v, int gx, int gy) { return v->mapFromScene(QPointF(gx, gy) * kGrid); }

void tikla(SchematicView* v, int gx, int gy, Qt::KeyboardModifiers m = {})
{
    QTest::mouseMove(v->viewport(), ekran(v, gx, gy));
    QTest::mouseClick(v->viewport(), Qt::LeftButton, m, ekran(v, gx, gy));
}

void surukle(SchematicView* v, QPoint a, QPoint b)
{
    const QPoint p = ekran(v, a.x(), a.y()), q = ekran(v, b.x(), b.y());
    QTest::mouseMove(v->viewport(), p);
    QTest::mousePress(v->viewport(), Qt::LeftButton, {}, p);
    for (int i = 1; i <= 6; ++i) {
        const QPoint at = p + (q - p) * i / 6;
        QMouseEvent e(QEvent::MouseMove, at, v->viewport()->mapToGlobal(at), Qt::NoButton, Qt::LeftButton, Qt::NoModifier);
        QApplication::sendEvent(v->viewport(), &e);
    }
    QTest::mouseRelease(v->viewport(), Qt::LeftButton, {}, q);
}

// Kısayollar etkin pencere ister. Windows odağı başka programa verdiğinde de test sürsün diye pencere Qt içinde etkinleştirilir.
void tusla(MainWindow& w, Qt::Key tus, Qt::KeyboardModifiers m = {})
{
    QT_WARNING_PUSH
    QT_WARNING_DISABLE_DEPRECATED
    QApplication::setActiveWindow(&w);
    QT_WARNING_POP
    QTest::keyClick(&w, tus, m);
}

double sonGerilim(Session* s, const char* net)
{
    const auto v = s->result().voltage(s->result().netlist.nets.find(QString::fromLatin1(net)));
    return v.isEmpty() ? std::nan("") : v.last();
}

QLineEdit* degerAlani(MainWindow& w) { return dynamic_cast<QLineEdit*>(w.focusWidget()); }

void cizimAkisi(MainWindow& w)
{
    std::printf("\n[Fareyle çizim, geri alma, kaydetme]\n");
    w.newDocument();
    QTest::qWait(50);
    SchematicView* v = w.view();
    Session* s = w.session();
    auto koy = [&](const char* id, int x, int y, int donus = 0) {
        v->setTool(SchematicView::Place, QString::fromLatin1(id));
        for (int i = 0; i < donus; ++i) tusla(w, Qt::Key_R);
        tikla(v, x, y);
        QTest::keyClick(v, Qt::Key_Escape);
    };
    koy("vdc", 24, 20);
    koy("res", 33, 14);
    koy("res", 42, 20, 1);
    koy("gnd", 33, 26);
    kontrol(s->doc().components.size() == 4, "dört eleman fareyle yerleşti");
    kontrol(s->doc().components[2].rotation == 1, "R tuşu yerleştirirken döndürdü");
    kontrol(s->doc().components[1].refdes == u"R1" && s->doc().components[2].refdes == u"R2", "referanslar sırayla verildi");

    auto tel = [&](QPoint a, QPoint b) {
        tusla(w, Qt::Key_W);
        tikla(v, a.x(), a.y());
        tikla(v, b.x(), b.y());
        QTest::keyClick(v, Qt::Key_Escape);
        QTest::keyClick(v, Qt::Key_Escape);
    };
    tel({24, 17}, {30, 14});
    tel({36, 14}, {42, 17});
    tel({24, 23}, {33, 26});
    tel({42, 23}, {33, 26});
    const NetMap& nets = s->netlist().nets;
    const QString v1 = s->doc().components[0].id, r1 = s->doc().components[1].id, r2 = s->doc().components[2].id;
    kontrol(nets.netOf(v1, 0) == nets.netOf(r1, 0) && nets.netOf(r1, 1) == nets.netOf(r2, 0) && nets.netOf(v1, 1) == nets.netOf(r2, 1),
            "teller doğru pinleri bağladı");
    kontrol(s->findings().isEmpty(), "bağlı devrede bulgu yok");
    cek(&w, "asama1-cizim");

    s->run();
    kontrol(cozuldu(s) && std::abs(sonGerilim(s, nets.nets[nets.netOf(r2, 0)].name.toLatin1().constData()) - 2.5) < 1e-6, "5 V / 1k / 1k bölücü 2,5 V verdi");

    const QString once = s->netlist().text;
    surukle(v, {33, 14}, {35, 10});
    kontrol(s->doc().components[1].pos == QPoint(35, 10) * kGrid, "eleman sürüklenince taşındı");
    kontrol(s->netlist().text == once, "taşıma bağlantıları bozmadı");
    cek(&w, "asama1-tasindi");
    tusla(w, Qt::Key_Z, Qt::ControlModifier);
    kontrol(s->doc().components[1].pos == QPoint(33, 14) * kGrid, "Ctrl+Z taşımayı geri aldı");
    tusla(w, Qt::Key_Y, Qt::ControlModifier);
    kontrol(s->doc().components[1].pos == QPoint(35, 10) * kGrid, "Ctrl+Y yineledi");
    tusla(w, Qt::Key_R);
    kontrol(s->doc().components[1].rotation == 1 && s->netlist().nets.netOf(r1, 1) != s->netlist().nets.netOf(r1, 0), "R seçiliyi döndürdü");
    tusla(w, Qt::Key_Z, Qt::ControlModifier);
    tusla(w, Qt::Key_Delete);
    kontrol(s->doc().components.size() == 3, "Delete sildi");
    tusla(w, Qt::Key_Z, Qt::ControlModifier);

    tikla(v, 24, 20);
    tikla(v, 42, 20, Qt::ControlModifier);
    kontrol(v->selection().size() == 2, "Ctrl+tıklama seçime ekledi");
    surukle(v, {14, 5}, {60, 32});
    kontrol(v->selection().size() == s->doc().components.size() + s->doc().wires.size(), "çerçeve seçimi hepsini aldı");

    BottomPanel* alt = nullptr;
    for (QTabWidget* t : w.findChildren<QTabWidget*>())
        if (auto* b = dynamic_cast<BottomPanel*>(t)) alt = b;
    QTemporaryDir dir;
    const QString yol = dir.filePath(QStringLiteral("deneme.devreatolyesi"));
    QString hata;
    const QString netlist = s->netlist().text;
    kontrol(ProjectFile::save(s->doc(), yol, &hata) && w.openFile(yol) && w.session()->netlist().text == netlist, "kaydedip açınca netlist aynı");
    kontrol(!w.session()->modified(), "açılan proje değişmemiş sayılıyor");
}

// Araç değiştirmeden, pinden pine tel çekme.
void pindenTelAkisi(MainWindow& w)
{
    std::printf("\n[Pinden tel çekme]\n");
    w.newDocument();
    QTest::qWait(50);
    SchematicView* v = w.view();
    Session* s = w.session();
    auto koy = [&](const char* id, int x, int y, int donus = 0) {
        v->setTool(SchematicView::Place, QString::fromLatin1(id));
        for (int i = 0; i < donus; ++i) tusla(w, Qt::Key_R);
        tikla(v, x, y);
        QTest::keyClick(v, Qt::Key_Escape);
    };
    koy("vdc", 24, 20);
    koy("res", 33, 14);
    koy("res", 42, 20, 1);
    koy("gnd", 33, 28);
    v->setTool(SchematicView::Select);
    auto id = [&](int i) { return s->doc().components[i].id; };
    auto bagli = [&](int a, int pa, int b, int pb) { return s->netlist().nets.netOf(id(a), pa) == s->netlist().nets.netOf(id(b), pb); };

    surukle(v, {24, 17}, {30, 14});
    kontrol(s->doc().wires.size() == 1 && bagli(0, 0, 1, 0), "pinden pine sürükleyince tel çekildi");
    tikla(v, 36, 14);
    kontrol(v->wiring(), "pine tıklayınca tel başladı");
    cek(&w, "tel-cekme");
    tikla(v, 42, 17);
    kontrol(!v->wiring() && bagli(1, 1, 2, 0), "ikinci pine tıklayınca tel bitti");
    tikla(v, 42, 23);
    tikla(v, 33, 28);
    kontrol(bagli(2, 1, 3, 0), "pinden toprağa bağlandı");
    const int once = int(s->doc().wires.size());
    tikla(v, 24, 23);
    QTest::keyClick(v, Qt::Key_Escape);
    kontrol(!v->wiring() && s->doc().wires.size() == once, "Esc yarım teli bıraktı");
    tikla(v, 24, 23);
    tikla(v, 33, 29);
    kontrol(!v->wiring() && bagli(0, 1, 3, 0), "gövdeye tıklayınca en yakın boş uca bağlandı");
    kontrol(s->findings().isEmpty(), "devre eksiksiz");
    s->run();
    kontrol(cozuldu(s), "çekilen devre çözüldü");
    surukle(v, {33, 14}, {33, 10});
    kontrol(s->doc().components[1].pos == QPoint(33, 10) * kGrid && s->doc().wires.size() >= 3, "gövdeden sürüklemek elemanı taşıyor");
}

// 400 dirençli merdiven: çizim, taşıma ve uzun geçici rejim akıcı kalmalı.
void buyukDevreAkisi(MainWindow& w)
{
    std::printf("\n[Büyük devre]\n");
    w.newDocument();
    Document d;
    auto ekle = [&](const char* tur, int x, int y, int yon) {
        d.components << Library::create(d, QString::fromLatin1(tur), QPoint(x, y) * kGrid);
        d.components.last().rotation = yon;
    };
    ekle("vsin|genlik=10;frekans=1000", 0, 6, 0);
    ekle("gnd", 0, 9, 0);
    auto tel = [&](QPoint a, QPoint b) {
        Wire t;
        t.id = d.nextId(QLatin1Char('w'));
        t.points = {a * kGrid, b * kGrid};
        d.wires << t;
    };
    for (int satir = 0; satir < 10; ++satir)
        for (int i = 0; i < 20; ++i) {
            const int x = 6 + 10 * i, y = 20 * satir;
            ekle("res|deger=1000", x, y, 0);
            ekle(i % 4 == 3 ? "diode|model=1N4148" : "cap|deger=1e-9", x + 5, y + 5, 1);
            ekle("gnd", x + 5, y + 8, 0);
            tel({x + 3, y}, {x + 7, y});
            tel({x + 5, y}, {x + 5, y + 2});
        }
    for (int satir = 0; satir < 10; ++satir) tel({0, satir ? 20 * (satir - 1) : 3}, {0, 20 * satir});
    for (int satir = 0; satir < 10; ++satir) tel({0, 20 * satir}, {3, 20 * satir});
    d.components[0].pos = QPoint(-10, 6) * kGrid;
    d.components[1].pos = QPoint(-10, 9) * kGrid;
    d.wires[d.wires.size() - 20].points = {QPoint(-10, 3) * kGrid, QPoint(0, 3) * kGrid, QPoint(0, 0)};
    WireOps::normalize(d);
    d.analysis.type = AnalysisSettings::Transient;
    d.analysis.stopTime = 20e-3;
    d.analysis.maxStep = 1e-6;
    QTemporaryDir dir;
    QString hata;
    const QString yol = dir.filePath(QStringLiteral("buyuk.devreatolyesi"));
    ProjectFile::save(d, yol, &hata);
    QElapsedTimer sure;
    sure.start();
    w.openFile(yol);
    QApplication::processEvents();
    std::printf("  açma %lld ms, %d eleman\n", sure.elapsed(), int(d.components.size()));
    SchematicView* v = w.view();
    Session* s = w.session();
    kontrol(s->findings().isEmpty(), "büyük devrede bağlantı bulgusu yok");
    v->zoomToFit();
    QElapsedTimer arayuz;
    arayuz.start();
    qint64 enUzun = 0;
    sure.restart();
    s->run();
    const bool tamam = bekle([&] {
        enUzun = qMax(enUzun, arayuz.restart());
        return s->state() != Session::Running && s->state() != Session::Stale;
    }, 120000) && s->state() == Session::Current;
    std::printf("  çözüm %lld ms, %d nokta, arayüzün en uzun beklemesi %lld ms\n", sure.elapsed(), int(s->result().axis.size()), enUzun);
    kontrol(tamam, "büyük geçici rejim çözüldü");
    kontrol(enUzun < 1500, "çözüm sürerken arayüz donmadı");
    sure.restart();
    w.bottom()->setCurrentIndex(BottomPanel::Values);
    QApplication::processEvents();
    std::printf("  ölçüm tablosu %lld ms\n", sure.elapsed());
    kontrol(sure.elapsed() < 3000, "ölçüm tablosu makul sürede doldu");
    cek(&w, "buyuk-olcum");
    w.bottom()->setCurrentIndex(BottomPanel::Plot);
    cek(&w, "buyuk-devre");
    const QPoint bas = d.components[2].pos / kGrid;
    sure.restart();
    surukle(v, bas, bas + QPoint(0, -2));
    std::printf("  sürükleme %lld ms (7 kare)\n", sure.elapsed());
    kontrol(sure.elapsed() < 2500, "eleman sürükleme akıcı");
    sure.restart();
    for (int i = 0; i < 20; ++i) QTest::mouseMove(v->viewport(), QPoint(40 + i * 20, 60 + i * 8));
    std::printf("  20 fare hareketi %lld ms\n", sure.elapsed());
    kontrol(sure.elapsed() < 500, "fare gezdirme akıcı");
}

void degerAkisi(MainWindow& w)
{
    std::printf("\n[Değer düzenleme ve güncellik]\n");
    w.openExample(Ornekler::liste()[0].dosya);
    Session* s = w.session();
    SchematicView* v = w.view();
    QTest::qWait(80);
    cek(&w, "asama3-cozum-yok");
    kontrol(s->state() == Session::NoResult, "açılışta çözüm yok durumu");
    kontrol(s->meterReading().text.contains(u'-'), "çözüm yokken multimetre sayı göstermiyor");
    tusla(w, Qt::Key_F5);
    kontrol(cozuldu(s), "F5 çalışma noktasını çözdü");
    kontrol(s->meterReading().text == QStringLiteral("6,000 V"), "multimetre 6,000 V");
    const QString r2 = [&] { for (const Component& c : s->doc().components) if (c.refdes == u"R2") return c.id; return QString(); }();
    v->setSelection({r2});
    cek(&w, "asama3-guncel");
    tusla(w, Qt::Key_E);
    QLineEdit* e = degerAlani(w);
    kontrol(e && e->text() == QStringLiteral("10 kΩ"), "E tuşu değer alanına geçti");
    if (!e) return;
    e->selectAll();
    QTest::keyClicks(e, QStringLiteral("20k"));
    kontrol(Library::valueLabel(*s->doc().find(r2)) == QStringLiteral("20 kΩ"), "etiket yazarken değişti");
    kontrol(s->state() == Session::Stale || s->state() == Session::Running, "eski sonuç güncel sayılmadı");
    cek(&w, "asama3-guncel-degil");
    kontrol(cozuldu(s) && s->meterReading().text == QStringLiteral("8,000 V"), "yeniden çözüm 8,000 V");
    e->selectAll();
    QTest::keyClicks(e, QStringLiteral("abc"));
    cek(&w, "asama2-gecersiz-deger");
    kontrol(s->doc().find(r2)->number(QStringLiteral("deger")) == 20e3, "geçersiz metin modele yazılmadı");
    QTest::keyClick(e, Qt::Key_Return);
    kontrol(e->text() == QStringLiteral("20 kΩ"), "geçersiz metin geri alındı");

    s->meter.mode = MeterSettings::Resistance;
    s->measureResistance();
    kontrol(bekle([s] { return s->meterReading().valid; }) && std::abs(s->meterReading().raw - 20000.0 / 3) < 1, "direnç modu 6,667 kΩ");
    s->meter.mode = MeterSettings::DcCurrent;
    for (const Component& c : s->doc().components)
        if (c.refdes == u"R1") s->meter.currentComponent = c.id;
    kontrol(std::abs(s->meterReading().raw - 0.4e-3) < 1e-9, "I(R1) 400 µA");
    s->meter.mode = MeterSettings::DcVoltage;

    Document bozuk = s->doc();
    for (int i = 0; i < bozuk.components.size(); ++i)
        if (bozuk.components[i].libraryId == u"gnd") bozuk.components.remove(i--);
    s->commit(QStringLiteral("Toprağı sil"), bozuk);
    tusla(w, Qt::Key_F5);
    bekle([s] { return s->state() == Session::Blocked; }, 2000);
    kontrol(s->state() == Session::Blocked, "topraksız devre çözülmedi, mesaj üretti");
    cek(&w, "asama3-hata");
    s->undoStack().undo();
    kontrol(cozuldu(s) || (s->run(), cozuldu(s)), "toprak geri gelince yeniden çözüldü");
}

void grafikAkisi(MainWindow& w)
{
    std::printf("\n[Geçici rejim ve grafik]\n");
    w.openExample(Ornekler::liste()[1].dosya);
    Session* s = w.session();
    QTest::qWait(80);
    tusla(w, Qt::Key_F5);
    kontrol(cozuldu(s), "RC örneği çözüldü");
    kontrol(std::abs(sonGerilim(s, "OUT") - 4.545) < 0.002, "V(OUT) son değeri 4,545 V");
    cek(&w, "asama4-rc");
    w.action("imlec")->trigger();
    cek(&w, "asama4-rc-imlec");
    const QByteArray csv = PlotWidget::csv(*s);
    kontrol(csv.contains("zaman (s);") && csv.contains("V(OUT) (V)"), "CSV başlığında birimler var");
    kontrol(csv.count('\n') == s->result().axis.size() + 1, "CSV satır sayısı çözümle aynı");
    w.action("imlec")->trigger();

    tusla(w, Qt::Key_F5);
    s->stop();
    const int run = s->result().runId;
    QTest::qWait(600);
    kontrol(s->result().runId == run, "durdurulan çözüm eski sonucu ezmedi");

    Document d = s->doc();
    d.analysis.maxStep = 50e-9;
    d.analysis.stopTime = 80e-3;
    s->commit(QStringLiteral("Uzun çözüm"), d);
    s->run();
    QTest::qWait(150);
    kontrol(s->state() == Session::Running, "uzun çözüm arka planda sürüyor");
    QElapsedTimer t;
    t.start();
    w.view()->zoomBy(1.1);
    QApplication::processEvents();
    kontrol(t.elapsed() < 200, "çözüm sürerken arayüz yanıt veriyor");
    cek(&w, "asama4-hesaplaniyor");
    s->stop();
    s->undoStack().undo();

    w.openExample(Ornekler::liste()[2].dosya);
    s = w.session();
    QTest::qWait(80);
    s->run();
    kontrol(cozuldu(s), "doğrultucu çözüldü");
    s->meter.mode = MeterSettings::AcVoltage;
    s->meter.from = 20e-3;
    s->meter.to = 60e-3;
    const double rms = s->meterReading().raw;
    std::printf("        V(OUT) RMS = %.4f V\n", rms);
    kontrol(rms > 5.2 && rms < 6.0, "yarım dalga RMS değeri 12/2 = 6 V'un biraz altında");
    cek(&w, "asama4-dogrultucu");
}

void digerleri(MainWindow& w)
{
    std::printf("\n[Örnekler, pencereler, tema, dışa aktarma]\n");
    for (int i = 3; i < Ornekler::liste().size(); ++i) {
        w.openExample(Ornekler::liste()[i].dosya);
        QTest::qWait(80);
        w.session()->run();
        kontrol(cozuldu(w.session()), qPrintable(Ornekler::liste()[i].baslik));
        if (i == 3) w.bottom()->setCurrentIndex(BottomPanel::LessonNote);
        cek(&w, qPrintable(QStringLiteral("asama5-ornek-%1").arg(i + 1)));
    }
    QTemporaryDir dir;
    const QString hedef = goruntuler.isEmpty() ? dir.path() : goruntuler;
    kontrol(MainWindow::writePng(w.view(), hedef + QStringLiteral("/disa-aktarim.png")), "PNG yazıldı");
    kontrol(MainWindow::writeSvg(w.view(), hedef + QStringLiteral("/disa-aktarim.svg")), "SVG yazıldı");
    kontrol(MainWindow::writePdf(w.view(), hedef + QStringLiteral("/disa-aktarim.pdf")) && QFileInfo(hedef + QStringLiteral("/disa-aktarim.pdf")).size() > 2000, "PDF yazıldı");

    auto goster = [&](QDialog& d, const char* ad) {
        d.show();
        cek(&d, ad);
        d.close();
    };
    BaslangicPenceresi b(QStringLiteral("C:/Belgeler/RC deneyi.devreatolyesi"), &w);
    goster(b, "pencere-baslangic");
    OrnekPenceresi o(&w);
    goster(o, "pencere-ornekler");
    HakkindaPenceresi h(&w);
    goster(h, "pencere-hakkinda");
    KisayolPenceresi k(&w);
    goster(k, "pencere-kisayollar");
    AyarPenceresi a(Tercihler{}, &w);
    goster(a, "pencere-ayarlar");
    ModelPenceresi m(w.session(), QStringLiteral("EDU_NMOS"), &w);
    goster(m, "pencere-modeller");

    Tercihler t;
    t.tema = Tercihler::Koyu;
    w.applyPreferences(t);
    cek(&w, "koyu-tema");
    w.resize(1920, 1040);
    QTest::qWait(150);
    w.view()->zoomToFit();
    cek(&w, "koyu-1920");
    t.tema = Tercihler::Acik;
    w.applyPreferences(t);
    cek(&w, "acik-1920");
    w.resize(1280, 720);
    QTest::qWait(150);
    w.view()->zoomToFit();
    cek(&w, "acik-1280");

    for (QTabBar* sekme : w.findChildren<QTabBar*>(QStringLiteral("kitaplikSekmesi"))) {
        sekme->setCurrentIndex(1);
        cek(&w, "hazir-devreler");
        sekme->setCurrentIndex(0);
    }
    for (QLineEdit* e : w.findChildren<QLineEdit*>())
        if (e->placeholderText().startsWith(QStringLiteral("Ad, parça"))) {
            e->setText(QStringLiteral("transistör"));
            cek(&w, "kutuphane-arama");
            e->clear();
        }
    QTest::mouseMove(w.bottom()->plot(), QPoint(300, 70));
    cek(&w, "grafik-okuma");

    Splash s(false);
    bool bitti = false;
    s.start([&] { bitti = true; });
    QTest::qWait(3500);
    cek(&s, "acilis-cizim");
    QTest::qWait(4500);
    cek(&s, "acilis");
    kontrol(!bitti, "açılış ekranı 8 saniye sonra hâlâ açık");
    kontrol(bekle([&] { return bitti; }, 3000), "açılış ekranı 10 saniyede kendiliğinden kapandı");
    Splash gec(false);
    bool gecildi = false;
    gec.start([&] { gecildi = true; });
    QTest::keyClick(&gec, Qt::Key_Escape);
    kontrol(gecildi, "Esc açılış ekranını geçti");
}

// Açılan sıradaki pencerede yazısı verilen düğmeye basar.
void analizAkisi(MainWindow& w)
{
    std::printf("\n[Frekans analizi ve DC tarama]\n");
    const auto ornekler = Ornekler::liste();
    kontrol(ornekler.size() == 60, "60 hazır devre okundu");
    QSet<QString> gorulen;
    bool toplu = true;
    for (int i = 0; i < ornekler.size(); ++i) {
        if (i && ornekler[i].grup != ornekler[i - 1].grup && gorulen.contains(ornekler[i].grup)) toplu = false;
        gorulen.insert(ornekler[i].grup);
    }
    kontrol(toplu, "devreler başlıklarına göre toplu");
    auto ac = [&](int i) {
        for (const Ornekler::Ornek& o : ornekler)
            if (QFileInfo(o.dosya).fileName().startsWith(QString::number(i + 1) + u'-')) w.openExample(o.dosya);
        QTest::qWait(80);
        w.session()->run();
        return cozuldu(w.session());
    };
    auto iz = [&](const QString& ad) {
        for (const Trace& t : w.session()->traces())
            if (t.name == ad) return t;
        return Trace{};
    };

    kontrol(ac(6), "alçak geçiren filtre çözüldü");
    Session* s = w.session();
    kontrol(iz(QStringLiteral("V(OUT)")).unit == u"dB" && iz(QStringLiteral("Faz V(OUT)")).unit == u"°", "kazanç ve faz izleri");
    cek(&w, "ac-filtre");
    w.action("imlec")->trigger();
    cek(&w, "ac-filtre-imlec");
    const QByteArray bode = PlotWidget::csv(*s);
    kontrol(bode.contains("frekans (Hz);") && bode.contains("(dB)"), "CSV frekans başlığı");
    s->setReadPoint(1591.55);
    s->meter.mode = MeterSettings::AcVoltage;
    kontrol(std::abs(s->meterReading().raw - std::sqrt(0.5)) < 1e-3, "multimetre kesimde 0,707 gösteriyor");
    s->meter.mode = MeterSettings::DcVoltage;
    kontrol(s->meterReading().detail.contains(QStringLiteral("AC modunu")), "DC modunda açıklama var");
    w.action("imlec")->trigger();

    auto yaz = [&](const QString& eski, const QString& yeni, const char* goruntu = nullptr) {
        for (QLineEdit* e : w.findChildren<QLineEdit*>()) {
            if (!e->isVisible() || e->text() != eski) continue;
            e->setFocus();
            e->selectAll();
            QTest::keyClicks(e, yeni);
            if (goruntu) cek(&w, goruntu);
            QTest::keyClick(e, Qt::Key_Return);
            return true;
        }
        return false;
    };
    kontrol(yaz(QStringLiteral("1 MHz"), QStringLiteral("10k")) && s->doc().analysis.acStop == 10e3, "bant bitişi panelden değişti");
    kontrol(yaz(QStringLiteral("10 kHz"), QStringLiteral("5"), "ac-gecersiz-bant") && s->doc().analysis.acStop == 10e3, "başlangıçtan küçük bitiş alınmadı");
    s->undoStack().undo();
    kontrol(s->doc().analysis.acStop == 1e6, "bant geri alındı");

    kontrol(ac(7), "yükselteç çözüldü");
    const Trace kazanc = iz(QStringLiteral("V(OUT)"));
    const double tepe = *std::max_element(kazanc.values.begin(), kazanc.values.end());
    std::printf("        tepe kazanç = %.2f dB\n", tepe);
    kontrol(tepe > 38 && tepe < 45, "orta bant kazancı beklenen aralıkta");
    cek(&w, "ac-yukseltec");

    // Akım izini gerçek sağ tık menüsünden ekler.
    auto akimEkle = [&](int x, int y) {
        QTimer::singleShot(200, [&w] {
            auto* menu = qobject_cast<QMenu*>(QApplication::activePopupWidget());
            if (!menu) return;
            cek(menu, "akim-menusu");
            for (QAction* a : menu->actions())
                if (a->text().contains(QStringLiteral("akımını grafiğe"))) {
                    a->trigger();
                    break;
                }
            menu->close();
        });
        const QPoint p = ekran(w.view(), x, y);
        QContextMenuEvent e(QContextMenuEvent::Mouse, p, w.view()->viewport()->mapToGlobal(p));
        QApplication::sendEvent(w.view()->viewport(), &e);
    };
    akimEkle(44, 12);
    kontrol(!iz(QStringLiteral("I(RC)")).values.isEmpty(), "direnç akımı menüden grafiğe eklendi");
    akimEkle(42, 20);
    kontrol(iz(QStringLiteral("IC(Q1) (bu analizde yok)")).values.isEmpty() && w.session()->traces().size() == 5, "okunamayan akım açıkça yazıyor");
    cek(&w, "ac-akim-izleri");

    kontrol(ac(8), "diyot eğrisi çözüldü");
    kontrol(iz(QStringLiteral("Yük doğrusu")).calculated, "yük doğrusu çizildi");
    cek(&w, "dc-diyot");

    kontrol(ac(9), "transistör eğrileri çözüldü");
    s = w.session();
    kontrol(s->result().steps.size() == 5 && s->traces().size() == 6, "beş eğri ve yük doğrusu");
    kontrol(PlotWidget::csv(*s).startsWith("\xEF\xBB\xBFVCE (V);") || PlotWidget::csv(*s).startsWith("VCE (V);"), "CSV taranan kaynağı yazıyor");
    cek(&w, "dc-transistor");
    Tercihler t;
    t.tema = Tercihler::Koyu;
    w.applyPreferences(t);
    cek(&w, "dc-transistor-karanlik");
    t.tema = Tercihler::Acik;
    w.applyPreferences(t);
    tikla(w.view(), 36, 20);
    cek(&w, "dc-transistor-secili");
    const QSize boyut = w.size();
    w.resize(1280, 720);
    cek(&w, "dc-transistor-1280");
    w.resize(boyut);

    Document d = s->doc();
    d.analysis.type = AnalysisSettings::Transient;
    s->commit(QStringLiteral("Analiz"), d);
    kontrol(s->state() == Session::Stale || s->state() == Session::Running, "analiz değişince eski çözüm güncel sayılmıyor");
    s->undoStack().undo();
}

void dugmeyeBas(const QString& yazi, const char* goruntu = nullptr)
{
    QTimer::singleShot(400, [yazi, goruntu] {
        QWidget* d = QApplication::activeModalWidget();
        if (!d) return;
        if (goruntu) cek(d, goruntu);
        for (QPushButton* b : d->findChildren<QPushButton*>())
            if (b->text() == yazi) return b->click();
        d->close();
    });
}

void ornekAc(MainWindow& w, int no)
{
    for (const Ornekler::Ornek& o : Ornekler::liste())
        if (QFileInfo(o.dosya).fileName().startsWith(QString::number(no) + u'-')) w.openExample(o.dosya);
    QTest::qWait(80);
}

const Component* parca(Session* s, const char* ref)
{
    for (const Component& c : s->doc().components)
        if (c.refdes == QLatin1String(ref)) return &c;
    return nullptr;
}

void karsilastirmaAkisi(MainWindow& w)
{
    std::printf("\n[Değer tarama, gerilim farkı, çalışma bölgesi, pano, rapor]\n");
    ornekAc(w, 2);
    Session* s = w.session();
    auto basliklar = w.findChildren<QToolButton*>(QStringLiteral("bolumBasligi"));
    kontrol(basliklar.size() == 2, "multimetre ve çözücü başlıkları düğme");
    if (basliklar.size() == 2) {
        QTest::mouseClick(basliklar[1], Qt::LeftButton);
        cek(&w, "bolum-kapali");
        auto* alet = dynamic_cast<InstrumentPanel*>(basliklar[1]->parentWidget());
        kontrol(alet && alet->openSections() == 1, "çözücü bölümü tıklamayla kapandı");
        QTest::mouseClick(basliklar[1], Qt::LeftButton);
        kontrol(alet && alet->openSections() == 3, "yeniden açıldı");
    }
    s->run();
    kontrol(cozuldu(s), "RC örneği çözüldü");
    const QByteArray once = ProjectFile::serialize(s->doc());
    const int izSayisi = s->traces().size();
    const Component* r = parca(s, "R1");
    const double r0 = r->number(QStringLiteral("deger"));
    const QString rId = r->id;
    QString tarama = QStringLiteral("bitmedi");
    s->sweepFinished = [&](const QString& hata) { tarama = hata; };
    kontrol(s->startSweep(rId, QStringLiteral("deger"), {r0 / 2, r0, r0 * 4}).isEmpty() && s->sweeping(), "tarama başladı");
    kontrol(bekle([&] { return tarama != u"bitmedi"; }) && tarama.isEmpty(), "üç değer çözüldü");
    kontrol(ProjectFile::serialize(s->doc()) == once && !s->sweeping(), "tarama şemayı değiştirmedi");
    QVector<Trace> cikis;
    for (const Trace& t : s->traces())
        if (t.kept && t.name.startsWith(u"V(OUT)")) cikis << t;
    kontrol(cikis.size() == 3, "V(OUT) için üç eğri saklandı");
    if (cikis.size() == 3) {
        const double an = cikis[0].axis.last() * 0.15;
        const double hizli = Measurement::valueAt(cikis[0].axis, cikis[0].values, an), yavas = Measurement::valueAt(cikis[2].axis, cikis[2].values, an);
        std::printf("        %s: %.3f V, %s: %.3f V\n", cikis[0].name.toUtf8().constData(), hizli, cikis[2].name.toUtf8().constData(), yavas);
        kontrol(hizli > yavas + 0.1, "büyük direnç kondansatörü yavaş dolduruyor");
    }
    w.resize(1366, 728);
    cek(&w, "deger-tarama");
    s->clearKept();
    kontrol(s->traces().size() == izSayisi, "saklanan eğriler silindi");
    w.action("sakla")->trigger();
    kontrol(s->hasKept(), "K ile eğri saklandı");
    Document d = s->doc();
    d.find(rId)->props[QStringLiteral("deger")] = PropertyValue::num(r0 * 3);
    s->commit(QStringLiteral("Değer"), d);
    s->run();
    kontrol(cozuldu(s) && s->hasKept() && s->traces().size() == 2 * izSayisi, "değer değişince eski eğri karşılaştırmada kaldı");
    kontrol(PlotWidget::csv(*s).contains("saklanan"), "saklanan eğri CSV dosyasında");
    w.action("saklanansil")->trigger();
    QTimer::singleShot(400, [] {
        auto* t = dynamic_cast<TaramaPenceresi*>(QApplication::activeModalWidget());
        if (!t) return;
        auto* alan = t->findChild<QLineEdit*>();
        alan->setText(QStringLiteral("1k; kırk; 3k"));
        QPushButton* tara = nullptr;
        for (QPushButton* b : t->findChildren<QPushButton*>())
            if (b->text() == u"Tara") tara = b;
        kontrol(tara && !tara->isEnabled(), "okunamayan değer taramayı engelliyor");
        alan->setText(QStringLiteral("1k; 2k2; 4k7"));
        kontrol(tara && tara->isEnabled() && t->degerler().size() == 3 && t->degerler()[1] == 2200, "2k2 yazımı 2200 okundu");
        cek(t, "pencere-tarama");
        t->reject();
    });
    w.action("tara")->trigger();

    const Component* v1 = parca(s, "V1");
    const Component* c1 = parca(s, "C1");
    d = s->doc();
    d.traces << TraceSpec{TraceSpec::Difference, v1->id, 0, c1->id, 0};
    s->commit(QStringLiteral("Fark"), d);
    s->run();
    kontrol(cozuldu(s), "fark iziyle çözüldü");
    Trace fark;
    for (const Trace& t : s->traces())
        if (t.name.contains(u'−')) fark = t;
    const NetMap& n = s->result().netlist.nets;
    const auto a = s->result().voltage(n.netOf(v1->id, 0)), b = s->result().voltage(n.netOf(c1->id, 0));
    bool dogru = !fark.values.isEmpty();
    for (int i = 0; i < fark.values.size(); ++i) dogru = dogru && std::abs(fark.values[i] - (a[i] - b[i])) < 1e-9;
    kontrol(dogru, "fark izi iki gerilimin farkına eşit");
    QString hata;
    QStringList uyari;
    const auto geri = ProjectFile::deserialize(ProjectFile::serialize(s->doc()), &hata, &uyari);
    kontrol(geri && geri->traces == s->doc().traces, "fark izi dosyada korunuyor");

    auto bolge = [&](int no, const char* ref) {
        ornekAc(w, no);
        w.session()->run();
        cozuldu(w.session());
        const Component* c = parca(w.session(), ref);
        const QString metin = c ? w.session()->workingPoint(*c) : QString();
        std::printf("        %d %s: %s\n", no, ref, QString(metin).replace(u'\n', QStringLiteral(" | ")).toUtf8().constData());
        return metin;
    };
    kontrol(bolge(4, "Q1").startsWith(u"Aktif bölge"), "kutuplanmış BJT aktif bölgede");
    w.view()->setSelection({parca(w.session(), "Q1")->id});
    cek(&w, "calisma-bolgesi");
    w.bottom()->setCurrentIndex(BottomPanel::Calc);
    auto* hesap = dynamic_cast<QTextBrowser*>(w.bottom()->widget(BottomPanel::Calc));
    const QString hesapMetni = hesap ? hesap->toPlainText() : QString();
    kontrol(hesapMetni.contains(QStringLiteral("Baz-emetör gerilimi")) && hesapMetni.contains(QStringLiteral("VBE = VB − VE")), "hesap sekmesinde VBE formülü");
    kontrol(hesapMetni.contains(QStringLiteral("Thevenin gerilimi")), "gerilim bölücü kutuplama hesabı");
    cek(&w, "hesap-bjt");
    w.view()->setSelection({});
    kontrol(hesap && hesap->toPlainText().contains(QStringLiteral("eleman seçin")), "seçim yokken hesap sekmesi yol gösteriyor");
    kontrol(bolge(5, "D1").startsWith(u"Kırılma"), "zener kırılma bölgesinde");
    bolge(6, "M1");
    s = w.session();
    const Component* m1 = parca(s, "M1");
    const auto kapi = s->result().voltage(s->result().netlist.nets.netOf(m1->id, 1));
    s->setReadPoint(s->result().axis[std::min_element(kapi.begin(), kapi.end()) - kapi.begin()]);
    kontrol(s->workingPoint(*m1).startsWith(u"Kesim"), "kapı gerilimi yokken NMOS kesimde");
    s->setReadPoint(s->result().axis[std::max_element(kapi.begin(), kapi.end()) - kapi.begin()] + 1e-4);
    kontrol(s->workingPoint(*m1).startsWith(u"Doğrusal"), "kapı sürülünce NMOS doğrusal bölgede");
    s->setReadPoint(std::nan(""));

    ornekAc(w, 4);
    const int eleman = w.session()->doc().components.size(), telSayisi = w.session()->doc().wires.size();
    w.view()->setFocus();
    w.action("tumu")->trigger();
    w.action("kopyala")->trigger();
    w.newDocument();
    w.action("yapistir")->trigger();
    kontrol(w.session()->doc().components.size() == eleman && w.session()->doc().wires.size() == telSayisi, "devre başka sekmeye yapıştı");
    kontrol(NetlistBuilder::build(w.session()->doc()).nets.nets.size() > 2, "yapışan bağlantılar korundu");
    w.action("yapistir")->trigger();
    QSet<QString> adlar;
    int adli = 0;
    for (const Component& c : w.session()->doc().components)
        if (Library::part(c.libraryId)->spice != PartDef::NetLabel && Library::part(c.libraryId)->spice != PartDef::Rail && !c.refdes.isEmpty()) {
            ++adli;
            adlar.insert(c.refdes);
        }
    kontrol(adli == adlar.size(), "ikinci yapıştırmada referanslar çakışmadı");
    w.action("kes")->trigger();
    kontrol(w.session()->doc().components.size() == eleman, "kes yalnız son yapışanı sildi");

    ornekAc(w, 3);
    w.session()->run();
    cozuldu(w.session());
    QTest::qWait(60);
    kontrol(!PlotWidget::image(w.session(), {900, 380}, 2).isNull(), "grafik görseli üretildi");
    BottomPanel* alt = nullptr;
    for (QTabWidget* t : w.findChildren<QTabWidget*>())
        if (auto* b = dynamic_cast<BottomPanel*>(t)) alt = b;
    QTemporaryDir dir;
    const QString yol = (goruntuler.isEmpty() ? dir.path() : goruntuler) + QStringLiteral("/rapor.pdf");
    const Rapor::Icerik icerik{QStringLiteral("Deneme Öğrencisi"), QStringLiteral("Tepe değer, kaynak tepesinden bir diyot düşümü küçüktür."),
                               MainWindow::schematicImage(w.view()), alt ? alt->measurements() : QVector<QStringList>()};
    kontrol(Rapor::yaz(w.session(), icerik, yol) && QFileInfo(yol).size() > 20000, "PDF rapor yazıldı");
    kontrol(icerik.olcumler.size() > 2, "rapor ölçüm tablosu içeriyor");
    QTimer::singleShot(400, [] {
        QWidget* p = QApplication::activeModalWidget();
        if (!p) return;
        cek(p, "pencere-rapor");
        p->close();
    });
    w.action("rapor")->trigger();
}

void modelAkisi(MainWindow& w)
{
    std::printf("\n[Model içe alma]\n");
    QTemporaryDir dir;
    QFile f(dir.filePath(QStringLiteral("deneme.lib")));
    kontrol(f.open(QIODevice::WriteOnly), "deneme dosyası");
    f.write("* deneme\n.model DTEST D(IS=1e-14\n+ N=1.2)\n.model DEDU D(IS=2e-14)\n.subckt X 1 2\nR1 1 2 1k\n.ends\n");
    f.close();
    const int once = w.session()->doc().userModels.size();
    ModelPenceresi m(w.session(), {}, &w);
    dugmeyeBas(QStringLiteral("Projeye ekle"), "pencere-model-ice-al");
    QTimer::singleShot(1000, [] { dugmeyeBas(QStringLiteral("DEDU_2 adıyla ekle"), "pencere-model-cakisma"); });
    m.iceAl(f.fileName());
    const auto& modeller = w.session()->doc().userModels;
    kontrol(modeller.size() == once + 2, "iki model eklendi, alt devre atlandı");
    kontrol(Library::findModel(w.session()->doc(), QStringLiteral("DTEST")).has_value(), "DTEST bulundu");
    kontrol(Library::findModel(w.session()->doc(), QStringLiteral("DEDU_2")).has_value(), "çakışan ad DEDU_2 oldu");
}

void kurtarmaAkisi()
{
    std::printf("\n[Beklenmedik kapanma]\n");
    QProcess p;
    p.start(QApplication::applicationFilePath(), {QStringLiteral("--cok")});
    kontrol(p.waitForFinished(20000) && p.exitCode() == 3, "diğer program kaydetmeden sonlandı");
    MainWindow w;
    w.show();
    dugmeyeBas(QStringLiteral("Geri getir"), "pencere-kurtarma");
    w.begin({});
    kontrol(w.session()->doc().components.size() == 1 && w.session()->modified(), "çizim geri geldi ve kaydedilmemiş sayılıyor");
    Kurtarma k;
    kontrol(k.oncekiler().isEmpty(), "eski kayıt temizlendi");
}

// Kurtarma kaydı yazıldıktan sonra süreci temizlik yapmadan bitirir.
void cok()
{
    MainWindow w;
    Document d = w.session()->doc();
    const Component r = Library::create(d, QStringLiteral("res"), QPoint(20, 20) * kGrid);
    d.components << r;
    w.session()->commit(QStringLiteral("Ekle"), d);
    w.writeRecovery();
    _Exit(3);
}

}

int main(int argc, char** argv)
{
    QStandardPaths::setTestModeEnabled(true);
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("DevreAtolyesiTest"));
    QApplication::setStyle(QStyleFactory::create(QStringLiteral("Fusion")));
    QApplication::setFont(Theme::uiFont());
    QLocale::setDefault(QLocale(QLocale::Turkish, QLocale::Turkey));
    if (argc > 1 && qstrcmp(argv[1], "--cok") == 0) cok();
    if (argc > 1) goruntuler = QString::fromLocal8Bit(argv[1]);
    QFile::remove(Tercihler::klasor() + QStringLiteral("/ayarlar.ini"));

    MainWindow w;
    w.resize(1366, 728);
    w.show();
    w.activateWindow();
    QTest::qWait(300);
    cek(&w, "bos-devre");
    cizimAkisi(w);
    pindenTelAkisi(w);
    buyukDevreAkisi(w);
    degerAkisi(w);
    grafikAkisi(w);
    analizAkisi(w);
    karsilastirmaAkisi(w);
    digerleri(w);
    modelAkisi(w);
    kurtarmaAkisi();
    std::printf("\n%d geçti, %d kaldı\n", gecti, kaldi);
    std::fflush(stdout);
    _Exit(kaldi ? 1 : 0);
}
