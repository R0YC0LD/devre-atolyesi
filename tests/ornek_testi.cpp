// Hazır devrelerin her biri çözülür ve çıkışları elle hesaplanan aralıklarla karşılaştırılır.
// Klasör verilirse şemaların görüntüsü de yazılır: ornek_testi [klasör]
#include "app/MainWindow.h"
#include "domain/Units.h"
#include "app/Ornekler.h"
#include "sim/Measurement.h"
#include "sim/Solver.h"
#include "spice/Netlist.h"
#include "ui/Theme.h"

#include <QApplication>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QFileInfo>
#include <QStyleFactory>
#include <cmath>
#include <cstdio>

namespace {

int passed = 0, failed = 0;

void check(bool ok, const QString& what)
{
    ok ? ++passed : ++failed;
    if (!ok) std::printf("HATA  %s\n", what.toUtf8().constData());
}

enum Reading { Max, Min, Mean, Rms, Ripple, Frequency, Last };
struct Beklenen {
    int no;
    const char* net;
    Reading okuma;
    double low, high;
};
const Beklenen kBeklenen[] = {
    {1, "OUT", Last, 5.99, 6.01},
    {3, "OUT", Max, 11, 11.6}, {3, "OUT", Min, -0.02, 0},
    {11, "OUT", Min, -11.6, -11}, {11, "OUT", Max, 0, 0.02}, {11, "OUT", Mean, -3.8, -3.2},
    {12, "OUT", Ripple, 0.4, 1.1}, {12, "OUT", Frequency, 49, 51},
    {13, "OUT", Max, 15.5, 17.5}, {13, "OUT", Frequency, 98, 102},
    {14, "OUT", Max, 14.5, 17}, {14, "OUT", Frequency, 98, 102},
    {15, "OUT", Min, -17, -14.5}, {15, "OUT", Max, -0.1, 0.1},
    {16, "ARTI", Last, 14, 17}, {16, "EKSI", Last, -17, -14},
    {17, "OUT", Last, 21, 23},
    {18, "OUT", Max, -0.01, 0.05}, {18, "OUT", Min, -9.6, -9.1},
    {19, "OUT", Min, -0.05, 0.01}, {19, "OUT", Max, 9.1, 9.6},
    {20, "OUT", Max, 0.6, 0.85}, {20, "OUT", Min, -9.2, -9},
    {21, "OUT", Min, -0.85, -0.6}, {21, "OUT", Max, 9, 9.2},
    {22, "OUT", Max, 3.5, 3.85}, {22, "OUT", Min, -9.2, -9},
    {23, "OUT", Min, -3.85, -3.5}, {23, "OUT", Max, 9, 9.2},
    {24, "OUT", Max, 3.5, 3.85}, {24, "OUT", Min, -3.85, -3.5},
    {25, "OUT", Max, 5.5, 6.1}, {25, "OUT", Min, -6.1, -5.5},
    {26, "OUT", Min, -0.9, -0.3}, {26, "OUT", Max, 18.8, 19.8},
    {27, "OUT", Max, 0.3, 0.9}, {27, "OUT", Min, -19.8, -18.8},
    {28, "OUT", Min, 2.1, 2.7}, {29, "OUT", Max, 3.3, 3.9},
    {30, "OUT", Max, 4.85, 5.1}, {30, "OUT", Min, -5.1, -4.85},
    {31, "OUT", Max, 5.3, 5.6}, {31, "OUT", Min, -5.6, -5.3},
    {32, "OUT", Max, 1.97, 2.02}, {32, "OUT", Min, -2.02, -1.97},
    {33, "OUT", Max, -1.1, -0.9}, {33, "OUT", Min, -3.1, -2.9},
    {34, "OUT", Last, 2.98, 3.02},
    {35, "OUT", Ripple, 4.6, 5.2}, {36, "OUT", Max, 1.7, 2.1}, {36, "OUT", Min, -2.1, -1.7},
    {37, "OUT", Max, 4.9, 5.01}, {37, "OUT", Min, 0, 0.4}, {37, "OUT", Frequency, 980, 1020},
    {38, "OUT", Max, 12.5, 15}, {38, "OUT", Min, -15, -12.5}, {38, "OUT", Frequency, 98, 102},
    {39, "OUT", Max, 0.19, 0.205}, {39, "OUT", Min, -0.01, 0.01},
    {43, "OUT", Max, 4.8, 5.2}, {43, "OUT", Min, 4.8, 5.2},
    {44, "OUT", Last, 7.3, 7.8}, {45, "OUT", Last, 10.9, 11.7},
    {46, "OUT", Max, 0.9, 1.02}, {47, "OUT", Max, 0.3, 1},
    {48, "OUT", Max, 12.4, 14}, {48, "OUT", Min, -0.1, 0.1},
    {49, "OUT", Max, 11.5, 12.01}, {49, "OUT", Min, 0.5, 1.3},
    {50, "OUT", Last, 5.8, 7.2}, {51, "OUT", Ripple, 0.5, 2},
    {52, "OUT", Max, 4.95, 5.01}, {52, "OUT", Min, -0.01, 0.05},
    {53, "OUT", Frequency, 130, 148}, {53, "OUT", Max, 7, 9},
    {54, "OUT", Max, 7, 9}, {54, "OUT", Min, -0.1, 0.3},
    {55, "OUT", Max, 8, 34}, {56, "OUT", Max, 11, 12.05}, {56, "OUT", Min, 0, 0.5},
};

double oku(Reading okuma, const SimulationResult& r, const QVector<double>& y)
{
    if (y.isEmpty()) return std::nan("");
    const bool zaman = r.analysis.type == AnalysisSettings::Transient;
    const double son = zaman ? r.axis.last() : 0;
    // Uç değerler geçici rejim geçtikten sonra, sürenin son yarısında okunur.
    QVector<double> t, v;
    for (int i = 0; i < y.size(); ++i)
        if (!zaman || r.axis[i] >= son * 0.45) {
            t << (r.axis.isEmpty() ? 0 : r.axis[i]);
            v << y[i];
        }
    const auto [low, high] = std::minmax_element(v.begin(), v.end());
    const Measurement::Cycles c = zaman ? Measurement::cycles(r.axis, y) : Measurement::Cycles{std::nan(""), 0, 0};
    switch (okuma) {
    case Max: return *high;
    case Min: return *low;
    case Ripple: return *high - *low;
    case Mean: return Measurement::mean(r.axis, y, c.from, c.to);
    case Rms: return Measurement::rms(r.axis, y, c.from, c.to);
    case Frequency: return c.frequency;
    case Last: return y.last();
    }
    return std::nan("");
}

}

int main(int argc, char** argv)
{
    QApplication app(argc, argv);
    QApplication::setStyle(QStyleFactory::create(QStringLiteral("Fusion")));
    QLocale::setDefault(QLocale(QLocale::Turkish, QLocale::Turkey));
    const char* adlar[] = {"en büyük", "en küçük", "ortalama", "etkin", "tepeden tepeye", "frekans", "son"};
    for (const Ornekler::Ornek& o : Ornekler::liste()) {
        const QString ad = QFileInfo(o.dosya).completeBaseName();
        const Netlist n = NetlistBuilder::build(o.belge);
        for (const Finding& f : RuleCheck::run(o.belge, n.nets)) check(false, ad + QStringLiteral(" kural: ") + f.message);
        Solver solver;
        QEventLoop loop;
        SimulationResult r;
        QElapsedTimer sure;
        sure.start();
        solver.start(n, o.belge.analysis, 1, {}, [&](SimulationResult x) {
            r = std::move(x);
            loop.quit();
        });
        if (solver.running()) loop.exec();
        check(r.ok, ad + QStringLiteral(" çözülemedi: ") + r.error);
        check(!o.belge.lesson.isEmpty(), ad + QStringLiteral(" ders notu yok"));
        std::printf("%-36s %5lld ms %6d nokta", ad.toUtf8().constData(), sure.elapsed(), int(r.axis.size()));
        const int no = ad.section(u'-', 0, 0).toInt();
        for (const Beklenen& b : kBeklenen) {
            if (b.no != no || !r.ok) continue;
            const double x = oku(b.okuma, r, r.voltage(n.nets.find(QString::fromLatin1(b.net))));
            std::printf("  %s=%.4g", adlar[b.okuma], x);
            check(x >= b.low && x <= b.high, QStringLiteral("%1 V(%2) %3 = %4, aralık %5 ile %6").arg(ad, QString::fromLatin1(b.net), QString::fromUtf8(adlar[b.okuma])).arg(x).arg(b.low).arg(b.high));
        }
        std::printf("\n");
        if (argc > 1) {
            MainWindow w;
            w.openExample(o.dosya);
            MainWindow::writePng(w.view(), QString::fromLocal8Bit(argv[1]) + u'/' + ad + QStringLiteral(".png"));
        }
        std::fflush(stdout);
    }
    std::printf("\n%d geçti, %d kaldı\n", passed, failed);
    return failed ? 1 : 0;
}
