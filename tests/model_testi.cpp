// Kütüphanedeki parçaların veri sayfası sınırları ve devre davranışları, uygulamanın kendi netlisti ve çözücüsüyle.
#include "domain/Units.h"
#include "library/Library.h"
#include "sim/Solver.h"
#include "spice/Netlist.h"

#include <QCoreApplication>
#include <QElapsedTimer>
#include <QEventLoop>
#include <cmath>
#include <cstdio>

namespace {

int passed = 0, failed = 0;

QString s(const char* text) { return QString::fromUtf8(text); }

void check(bool ok, const QString& what)
{
    ok ? ++passed : ++failed;
    if (!ok) std::printf("HATA  %s\n", what.toUtf8().constData());
}

void within(const QString& what, double value, double low, double high)
{
    const bool ok = value >= low && value <= high;
    check(ok, QStringLiteral("%1 = %2, aralık %3 ile %4").arg(what).arg(value).arg(low).arg(high));
    if (ok) std::printf("  %-44s %11.5g   [%g, %g]\n", what.toUtf8().constData(), value, low, high);
}

// Uçlar tel yerine net etiketiyle bağlanır. "0" toprak demektir.
struct Bench {
    Document doc;
    int column = 0;
    Netlist netlist;
    SimulationResult out;
    QString ref;

    QString add(const QString& spec, const QStringList& nets)
    {
        Component c = Library::create(doc, spec, QPoint(30 * column++, 0) * kGrid);
        doc.components << c;
        const PartDef* def = Library::part(spec);
        for (int i = 0; i < nets.size(); ++i) {
            const QPoint at = c.toScene(def->pins[i].pos);
            Component l = Library::create(doc, nets[i] == u"0" ? s("gnd") : s("netlabel|ad=") + nets[i], at);
            doc.components << l;
        }
        return c.id;
    }
    QString add(const char* spec, const char* nets) { return add(s(spec), s(nets).split(u' ')); }
    QString source(const char* kind, double value, const char* nets) { return add(s(kind) + s("|deger=") + QString::number(value, 'g', 12), s(nets).split(u' ')); }
    bool run(const QString& what)
    {
        const NetMap map = Connectivity::extract(doc);
        for (const Finding& f : RuleCheck::run(doc, map))
            if (f.severity == Finding::Error) check(false, what + s(" kural: ") + f.message);
        netlist = NetlistBuilder::build(doc);
        Solver solver;
        QEventLoop loop;
        solver.start(netlist, doc.analysis, 1, {}, [&](SimulationResult r) {
            out = std::move(r);
            loop.quit();
        });
        if (solver.running()) loop.exec();
        check(out.ok, what + s(" çözülemedi: ") + out.error);
        if (!out.ok) std::printf("%s\n", netlist.text.toUtf8().constData());
        return out.ok;
    }
    void transient(double stop, double step)
    {
        doc.analysis.type = AnalysisSettings::Transient;
        doc.analysis.stopTime = stop;
        doc.analysis.maxStep = step;
    }
    QVector<double> v(const char* net) const
    {
        for (int i = 0; i < netlist.nets.nets.size(); ++i)
            if (netlist.nets.nets[i].name == s(net)) return out.voltage(i);
        return {};
    }
    double dc(const char* net) const { return v(net).value(0, NAN); }
    double current(const QString& id, int index = 0) const { return out.current(id, index).value(0, NAN); }
};

double highest(const QVector<double>& v, double from = 0)
{
    return v.isEmpty() ? NAN : *std::max_element(v.begin() + int(v.size() * from), v.end());
}
double lowest(const QVector<double>& v, double from = 0)
{
    return v.isEmpty() ? NAN : *std::min_element(v.begin() + int(v.size() * from), v.end());
}

void diodes()
{
    std::printf("\n[Diyotlar: IF, VF aralığı]\n");
    const struct { const char* spec; double i, low, high; } forward[] = {
        {"diode|model=1N4148", 0.01, 0.6, 1}, {"diode|model=1N4001", 1, 0.85, 1.1}, {"diode|model=1N4007", 1, 0.85, 1.1},
        {"diode|model=1N5408", 3, 0.8, 1}, {"diode|model=UF4007", 1, 1, 1.7}, {"diode|model=1N34A", 5e-3, 0.3, 1},
        {"schottky|model=1N5817", 1, 0.38, 0.45}, {"schottky|model=1N5819", 1, 0.4, 0.6}, {"schottky|model=1N5822", 3, 0.4, 0.525},
        {"schottky|model=BAT85", 1e-3, 0.1, 0.32}, {"led|model=LED_WP7113ID", 0.01, 1.85, 1.95}, {"led|model=LED_WP7113GD", 0.01, 1.95, 2.05},
        {"led|model=LED_WP7113YD", 0.01, 1.9, 2}, {"led|model=LED_WP7113F3C", 0.02, 1.15, 1.25}, {"led|model=LED_MAVI", 0.02, 3.1, 3.3},
        {"led|model=LED_BEYAZ", 0.02, 3, 3.2}, {"diode|model=1N4002", 1, 0.85, 1.1}, {"diode|model=1N4004", 1, 0.85, 1.1},
        {"schottky|model=1N5818", 1, 0.45, 0.55}, {"schottky|model=BAT54", 1e-4, 0.18, 0.24}, {"schottky|model=BAT54", 1e-3, 0.26, 0.32},
        {"schottky|model=BAT54", 0.01, 0.33, 0.4}, {"schottky|model=BAT54", 0.1, 0.55, 0.8}};
    for (const auto& f : forward) {
        Bench b;
        b.source("idc", f.i, "0 A");
        b.add(f.spec, "A 0");
        if (b.run(s(f.spec))) within(s(f.spec), b.dc("A"), f.low, f.high);
    }
    std::printf("\n[Zener diyotlar: test akımındaki gerilim]\n");
    for (const LibraryItem& item : Library::items()) {
        if (!item.spec.startsWith(s("zener|"))) continue;
        Bench b;
        Component z = Library::create(b.doc, item.spec, {});
        b.doc = {};
        const double vz = z.number(s("vz")), iz = z.number(s("iz")), rz = z.number(s("rz"));
        b.source("idc", iz, "0 K");
        b.add(item.spec, {s("0"), s("K")});
        if (!b.run(item.name)) continue;
        within(item.name + s(" VZ"), b.dc("K"), vz * 0.99, vz * 1.01);
        b.doc.analysis.type = AnalysisSettings::Ac;
        b.doc.analysis.acStop = 100;
        if (b.run(item.name)) within(item.name + s(" rZ"), b.dc("K"), rz * 0.9, rz * 1.1);
    }
}

void transistors()
{
    std::printf("\n[Bipolar transistörler: hFE]\n");
    const struct { const char* part; const char* model; int sign; double ic, vce, low, high; } gains[] = {
        {"npn", "BC547B", 1, 2e-3, 5, 200, 450}, {"pnp", "BC557B", -1, 2e-3, 5, 200, 450}, {"npn", "BC337-25", 1, 0.1, 1, 160, 400},
        {"pnp", "BC327-25", -1, 0.1, 1, 160, 400}, {"npn", "2N3904", 1, 0.01, 1, 100, 300}, {"pnp", "2N3906", -1, 0.01, 1, 100, 300},
        {"npn", "2N2222A", 1, 0.15, 10, 100, 300}, {"pnp", "2N2907A", -1, 0.15, 10, 100, 300}, {"npn", "BD139-16", 1, 0.15, 2, 100, 250},
        {"pnp", "BD140-16", -1, 0.15, 2, 100, 250}, {"npn", "TIP31C", 1, 1, 4, 25, 100}, {"pnp", "TIP32C", -1, 1, 4, 25, 100},
        {"npn", "2N3055", 1, 4, 4, 20, 70}, {"pnp", "MJ2955", -1, 4, 4, 20, 70}, {"darln", "TIP120", 1, 3, 3, 1000, 20000}, {"darlp", "TIP125", -1, 3, 3, 1000, 20000},
        {"npn", "BC546B", 1, 2e-3, 5, 200, 450}, {"npn", "BC548B", 1, 2e-3, 5, 200, 450}, {"pnp", "BC556B", -1, 2e-3, 5, 200, 450},
        {"pnp", "BC558B", -1, 2e-3, 5, 200, 450}, {"npn", "BD135-16", 1, 0.15, 2, 100, 250}, {"pnp", "BD136-16", -1, 0.15, 2, 100, 250},
        {"darln", "TIP122", 1, 3, 3, 1000, 20000}, {"darlp", "TIP127", -1, 3, 3, 1000, 20000}};
    for (const auto& g : gains) {
        Bench b;
        b.source("vdc", g.sign * g.vce, "C 0");
        b.source("idc", g.sign * g.ic, "E 0");
        const QString q = b.add(s(g.part) + s("|model=") + s(g.model), {s("C"), s("0"), s("E")});
        if (b.run(s(g.model))) within(s(g.model), b.current(q, 0) / b.current(q, 1), g.low, g.high);
    }
    std::printf("\n[MOSFET: iletim direnci ve eşik]\n");
    const struct { const char* part; const char* model; int sign; double vgs, id, most, vthLow, vthHigh, ith; } fets[] = {
        {"nguc", "2N7000", 1, 10, 0.5, 5, 0.8, 3, 1e-3}, {"nguc", "BS170", 1, 10, 0.2, 5, 0.8, 3, 1e-3}, {"nguc", "IRF520", 1, 10, 5.5, 0.27, 2, 4, 250e-6},
        {"nguc", "IRF540N", 1, 10, 33, 0.04, 2, 4, 250e-6}, {"nguc", "IRLZ44", 1, 5, 31, 0.028, 1, 2, 250e-6},
        {"nguc", "2N7002", 1, 10, 0.5, 7.5, 1, 2.5, 250e-6}, {"nguc", "IRFZ44N", 1, 10, 25, 0.0175, 2, 4, 250e-6},
        {"pguc", "BS250", -1, 10, 0.2, 14, 1, 3.5, 1e-3}, {"pguc", "IRF9540", -1, 10, 11, 0.2, 2, 4, 250e-6}};
    for (const auto& f : fets) {
        Bench b;
        const QString spec = s(f.part) + s("|model=") + s(f.model);
        b.source("idc", f.sign * f.id, "0 D");
        b.source("vdc", f.sign * f.vgs, "G 0");
        b.add(spec, {s("D"), s("G"), s("0")});
        b.source("idc", f.sign * f.ith, "0 T");
        b.add(spec, {s("T"), s("T"), s("0")});
        if (!b.run(s(f.model))) continue;
        within(s(f.model) + s(" RDS(on)"), f.sign * b.dc("D") / f.id, f.most / 10, f.most);
        within(s(f.model) + s(" VGS(th)"), f.sign * b.dc("T"), f.vthLow, f.vthHigh);
    }
    std::printf("\n[JFET: IDSS]\n");
    const struct { const char* part; const char* model; int sign; double low, high; } jfets[] = {
        {"njf", "2N3819", 1, 2e-3, 20e-3}, {"njf", "2N5457", 1, 1e-3, 5e-3}, {"njf", "BF245B", 1, 6e-3, 15e-3}, {"njf", "J111", 1, 20e-3, 1}, {"pjf", "2N5460", -1, 1e-3, 5e-3}};
    for (const auto& f : jfets) {
        Bench b;
        b.source("vdc", f.sign * 15, "D 0");
        const QString q = b.add(s(f.part) + s("|model=") + s(f.model), {s("D"), s("0"), s("0")});
        if (b.run(s(f.model))) within(s(f.model), f.sign * b.current(q), f.low, f.high);
    }
}

void opamps()
{
    std::printf("\n[Opamplar: eviren yükselteç, kazanç -10, ±15 V]\n");
    auto supplies = [](Bench& b) {
        b.add("besleme|gerilim=15", "VP");
        b.add("besleme|gerilim=-15", "VN");
        b.add("besleme|gerilim=15", "VP");
    };
    QStringList specs{s("opampi")};
    for (const LibraryItem& i : Library::items())
        if (i.spec.startsWith(s("opamp|"))) specs << i.spec;
    for (const QString& spec : specs) {
        Bench b;
        supplies(b);
        b.source("vdc", 0.5, "GIRIS 0");
        b.add("res|deger=1000", "GIRIS N");
        b.add("res|deger=10000", "N C");
        b.add("res|deger=10000", "C 0");
        b.add(spec, spec == u"opampi" ? QStringList{s("0"), s("N"), s("C")} : QStringList{s("0"), s("N"), s("VP"), s("VN"), s("C")});
        if (b.run(spec)) within(spec, b.dc("C"), -5.06, -4.94);
    }
    {
        Bench b;
        supplies(b);
        b.source("vdc", 1, "P 0");
        b.add("res|deger=1000", "0 N");
        b.add("res|deger=100000", "N C");
        b.add("res|deger=10000", "C 0");
        b.add("opamp|model=LM741", "P N VP VN C");
        if (b.run(s("doyma"))) within(s("LM741 doyma, 10 kΩ"), b.dc("C"), 13, 14.5);
    }
    {
        Bench b;
        supplies(b);
        b.add("vsin|genlik=0.01;frekans=1000", "P 0");
        b.add("res|deger=1000", "0 N");
        b.add("res|deger=99000", "N C");
        b.add("opamp|model=TL072", "P N VP VN C");
        b.doc.analysis.type = AnalysisSettings::Ac;
        b.doc.analysis.acStart = 100;
        b.doc.analysis.acStop = 1e6;
        if (b.run(s("bant genişliği"))) {
            const QVector<double> v = b.v("C"), &f = b.out.axis;
            double corner = 0;
            for (int i = 0; i < v.size() && corner == 0; ++i)
                if (v[i] < v.first() / std::sqrt(2)) corner = f[i];
            within(s("TL072, kazanç 100"), v.value(0) / b.v("P").value(0), 99, 101);
            within(s("TL072 köşe frekansı, kHz"), corner / 1e3, 47, 58);
        }
    }
    {
        Bench b;
        b.add("besleme|gerilim=5", "VP");
        b.source("vdc", 2, "P 0");
        b.source("vdc", 1, "N 0");
        b.add("res|deger=4700", "VP C");
        b.add("res|deger=4700", "VP D");
        b.add("karsilastirici", "P N VP 0 C");
        b.add("karsilastirici", "N P VP 0 D");
        if (b.run(s("LM393"))) {
            within(s("LM393 çıkış yüksek"), b.dc("C"), 4.9, 5.01);
            within(s("LM393 çıkış düşük"), b.dc("D"), 0, 0.4);
        }
    }
}

void blocks()
{
    std::printf("\n[Regülatörler ve tümdevreler]\n");
    const struct { const char* spec; double in, load, out; } regs[] = {
        {"regulator|model=LM7805", 12, 10, 5}, {"regulator|model=LM7812", 18, 24, 12}, {"regulator|model=LM7815", 22, 30, 15}, {"regulator|model=L7809", 14, 18, 9},
        {"negregulator|model=LM7905", -12, 10, -5}, {"negregulator|model=LM7912", -18, 24, -12}};
    for (const auto& r : regs) {
        Bench b;
        b.source("vdc", r.in, "G 0");
        const QString load = b.add(s("res|deger=") + QString::number(r.load), {s("C"), s("0")});
        b.add(r.spec, "G 0 C");
        if (b.run(s(r.spec))) within(s(r.spec), b.dc("C") / r.out, 0.96, 1.04);
    }
    {
        Bench b;
        b.source("vdc", 15, "G 0");
        b.add("ayarli", "G ADJ C");
        b.add("res|deger=240", "C ADJ");
        b.add("res|deger=1200", "ADJ 0");
        b.add("res|deger=100", "C 0");
        if (b.run(s("LM317"))) within(s("LM317, 240 Ω ve 1,2 kΩ"), b.dc("C"), 7.4, 7.7);
    }
    {
        Bench b;
        b.add("besleme|gerilim=9", "VCC");
        b.add("res|deger=1000", "VCC D");
        b.add("res|deger=4700", "D T");
        b.add("cap|deger=1e-6", "T 0");
        b.add("cap|deger=10e-9", "K 0");
        b.add("res|deger=1000", "CIKIS 0");
        b.add("ne555", "0 T CIKIS VCC K T D VCC");
        b.transient(60e-3, 20e-6);
        if (b.run(s("NE555"))) {
            const QVector<double> v = b.v("CIKIS"), &t = b.out.axis;
            QVector<double> rises;
            for (int i = 1; i < v.size(); ++i)
                if (v[i - 1] < 4 && v[i] >= 4) rises << t[i];
            const double period = rises.size() > 2 ? (rises.last() - rises[1]) / double(rises.size() - 2) : 0;
            within(s("NE555 periyodu, ms"), period * 1e3, 7.2 * 0.97, 7.2 * 1.03);
        }
    }
    {
        Bench b;
        b.source("vdc", 5, "A 0");
        b.add("res|deger=380", "A L");
        b.add("opto", "L 0 C 0");
        b.add("res|deger=10000", "A C");
        if (b.run(s("Optokuplör"))) within(s("Optokuplör, doymuş çıkış"), b.dc("C"), 0, 0.3);
    }
    {
        Bench b;
        b.add("sebeke|etkin=12", "A 0");
        b.add("res|deger=100", "A B");
        b.add("vpulse|v2=5;gecikme=5e-3;genislik=1e-4;periyot=20e-3", "T 0");
        b.add("res|deger=470", "T G");
        b.add("tristor", "B G 0");
        b.transient(20e-3, 10e-6);
        if (b.run(s("Tristör"))) {
            const QVector<double> v = b.v("B"), &t = b.out.axis;
            double before = 0, after = 0;
            for (int i = 0; i < t.size(); ++i) {
                if (t[i] < 4.9e-3) before = qMax(before, v[i]);
                if (t[i] > 5.5e-3 && t[i] < 9e-3) after = qMax(after, v[i]);
            }
            within(s("Tristör, tetikten önce"), before, 15, 17.1);
            within(s("Tristör, tetikten sonra"), after, 0.5, 1.5);
        }
    }
}

void passives()
{
    std::printf("\n[Trafo, köprü, denetimli kaynak, anahtar ve diğerleri]\n");
    {
        Bench b;
        b.add("sebeke|etkin=230", "P 0");
        b.add("trafo", "P 0 S 0");
        b.add("res|deger=100", "S 0");
        b.transient(100e-3, 50e-6);
        if (b.run(s("Trafo"))) within(s("Trafo sekonder tepe"), highest(b.v("S"), 0.6), 16.4, 17.2);
    }
    {
        Bench b;
        b.add("sebeke|etkin=230", "P 0");
        b.add("trafo3", "P 0 S1 0 S2");
        b.add("res|deger=1000", "S1 0");
        b.add("res|deger=1000", "S2 0");
        b.transient(40e-3, 50e-6);
        if (b.run(s("Orta uçlu trafo"))) {
            const QVector<double> a = b.v("S1"), c = b.v("S2");
            double sum = 0;
            for (int i = 0; i < a.size(); ++i) sum = qMax(sum, std::fabs(a[i] + c.value(i)));
            within(s("Orta uçlu trafo tepe"), highest(a, 0.5), 16.5, 17.2);
            within(s("Yarım sargılar ters fazlı"), sum, 0, 0.1);
        }
    }
    {
        Bench b;
        b.add("vsin|genlik=17;frekans=50", "A 0");
        const QString bridge = b.add("kopru", "A 0 ARTI EKSI");
        b.add("res|deger=1000", "ARTI EKSI");
        b.transient(40e-3, 50e-6);
        if (b.run(s("Köprü"))) {
            const QVector<double> p = b.v("ARTI"), n = b.v("EKSI");
            double peak = 0;
            for (int i = 0; i < p.size(); ++i) peak = qMax(peak, p[i] - n.value(i));
            within(s("Köprü çıkış tepesi"), peak, 15.4, 16);
            within(s("Köprü akımı tepesi"), highest(b.out.current(bridge)), 15.4e-3, 16e-3);
        }
    }
    {
        Bench b;
        b.source("vdc", 2, "A 0");
        b.add("vcvs|kazanc=3", "E 0 A 0");
        b.add("res|deger=1000", "E 0");
        b.add("vccs|kazanc=0.001", "G 0 A 0");
        b.add("res|deger=1000", "G 0");
        b.add("res|deger=1000", "A X");
        b.add("cccs|kazanc=2", "F 0 X Y");
        b.add("res|deger=1000", "F 0");
        b.add("ccvs|kazanc=500", "H 0 Y 0");
        b.add("res|deger=1000", "H 0");
        b.add("pot|deger=10000;konum=25", "A 0 W");
        b.add("pil|gerilim=9;ic=1", "B 0");
        b.add("res|deger=8", "B 0");
        const QString lamp = b.add("lamba|gerilim=12;guc=6", "L 0");
        b.source("vdc", 12, "L 0");
        b.add("ntc|r25=10000;beta=3950;sicaklik=50", "A N");
        b.add("res|deger=1", "N 0");
        b.add("fotodiyot|isik=2e-5", "0 FD");
        b.add("res|deger=10000", "A FD");
        if (b.run(s("Denetimli kaynaklar"))) {
            within(s("VCVS"), b.dc("E"), 5.999, 6.001);
            within(s("VCCS"), b.dc("G"), -2.001, -1.999);
            within(s("CCCS"), b.dc("F"), -4.001, -3.999);
            within(s("CCVS"), b.dc("H"), 0.999, 1.001);
            within(s("Potansiyometre %25"), b.dc("W"), 1.499, 1.501);
            within(s("Pil, 1 Ω iç direnç"), b.dc("B"), 7.99, 8.01);
            within(s("Lamba akımı"), b.current(lamp), 0.499, 0.501);
            within(s("NTC 50 °C direnci"), 2 / b.dc("N"), 3580, 3610);
            within(s("Fotodiyot akımı"), (2 - b.dc("FD")) / 1e4, 1.95e-5, 2.05e-5);
        }
    }
    {
        Bench b;
        b.source("vdc", 5, "A 0");
        b.add("zanahtar|an=0.002", "A K");
        b.add("res|deger=1000", "K 0");
        b.add("zanahtar|durum=kapali;an=0.003", "A L");
        b.add("res|deger=1000", "L 0");
        b.add("vpulse|v2=5;gecikme=0.001;genislik=0.001;periyot=0.004", "D 0");
        b.add("ganahtar", "A M D 0");
        b.add("res|deger=1000", "M 0");
        b.transient(4e-3, 10e-6);
        if (b.run(s("Anahtarlar"))) {
            const QVector<double>& t = b.out.axis;
            auto at = [&](const char* net, double when) {
                const QVector<double> v = b.v(net);
                for (int i = 0; i < t.size(); ++i)
                    if (t[i] >= when) return v[i];
                return double(NAN);
            };
            within(s("Zamanlı anahtar, önce"), at("K", 1.9e-3), -0.01, 0.01);
            within(s("Zamanlı anahtar, sonra"), at("K", 2.1e-3), 4.9, 5);
            within(s("Açılan anahtar"), at("L", 3.1e-3), -0.01, 0.01);
            within(s("Denetimli anahtar, kapalı"), at("M", 1.5e-3), 4.9, 5);
            within(s("Denetimli anahtar, açık"), at("M", 2.5e-3), -0.01, 0.01);
        }
    }
    for (const char* shape : {"sinus", "kare", "ucgen", "testere"}) {
        Bench b;
        b.add(s("uretec|genlik=2;ofset=1;frekans=1000;dalga=") + s(shape), {s("A"), s("0")});
        b.add("res", "A 0");
        b.transient(5e-3, 2e-6);
        if (!b.run(s(shape))) continue;
        const QVector<double> v = b.v("A"), &t = b.out.axis;
        double area = 0;
        for (int i = 1; i < t.size(); ++i) area += (t[i] - t[i - 1]) * (v[i] + v[i - 1]) / 2;
        within(s("Üreteç ") + s(shape) + s(" ortalama"), area / t.last(), 0.97, 1.03);
        within(s("Üreteç ") + s(shape) + s(" tepe"), highest(v), 2.98, 3.02);
        within(s("Üreteç ") + s(shape) + s(" en düşük"), lowest(v), -1.02, -0.98);
    }
}

// Kütüphanedeki her satır dirençlerle uyarılmış bir devrede hem DC'de hem zamanda çözülmelidir.
void everyItem()
{
    std::printf("\n[Kütüphanedeki tüm satırlar]\n");
    int count = 0;
    for (const LibraryItem& item : Library::items()) {
        const PartDef* def = Library::part(item.spec);
        if (def->pins.size() < 2) continue;
        for (auto type : {AnalysisSettings::OperatingPoint, AnalysisSettings::Transient}) {
            Bench b;
            b.source("vdc", 5, "K 0");
            QStringList nets;
            for (int i = 0; i < def->pins.size(); ++i) {
                nets << QStringLiteral("N%1").arg(i);
                b.add(i % 2 ? "res|deger=2200" : "res|deger=1000", (nets.last() + (i % 2 ? s(" 0") : s(" K"))).toLatin1().constData());
            }
            b.add(item.spec, nets);
            b.transient(1e-3, 10e-6);
            b.doc.analysis.type = type;
            b.run(item.name);
        }
        ++count;
    }
    std::printf("  %d satır çözüldü\n", count);
}

}

void datasheets()
{
    std::printf("\n[Veri sayfası kayıtları]\n");
    int sayi = 0;
    for (const ModelInfo& m : Library::partModels()) {
        if (m.genericPart) continue;
        const VeriSayfasi* v = Library::veriSayfasi(m.name);
        ++sayi;
        const bool tamam = v && v->adres.startsWith(QStringLiteral("https://")) && !v->satirlar.isEmpty() && std::isfinite(v->gerilim);
        tamam ? ++passed : ++failed;
        if (!tamam) std::printf("HATA  %s veri sayfası kaydı yok veya eksik\n", m.name.toUtf8().constData());
    }
    std::printf("  %d parça numaralı modelin veri sayfası kaydı denetlendi\n", sayi);
}

int main(int argc, char** argv)
{
    QCoreApplication app(argc, argv);
    setvbuf(stdout, nullptr, _IONBF, 0);
    diodes();
    transistors();
    opamps();
    blocks();
    passives();
    everyItem();
    datasheets();
    std::printf("\n%d geçti, %d kaldı\n", passed, failed);
    return failed ? 1 : 0;
}
