// Arayüzsüz doğrulama: birimler, bağlantı kuralları, netlist, dosya biçimi ve gerçek ngspice sonuçları.
#include "domain/Units.h"
#include "domain/WireOps.h"
#include "library/Library.h"
#include "persist/ProjectFile.h"
#include "sim/Measurement.h"
#include "sim/Solver.h"

#include <QCoreApplication>
#include <QDir>
#include <QEventLoop>
#include <cmath>
#include <cstdio>

namespace {

int passed = 0;
int failed = 0;

void check(bool ok, const QString& what)
{
    ok ? ++passed : ++failed;
    if (!ok) std::printf("HATA  %s\n", what.toUtf8().constData());
}

void near(double actual, double expected, double tolerance, const QString& what)
{
    const bool ok = std::fabs(actual - expected) <= tolerance;
    check(ok, QStringLiteral("%1: beklenen %2, bulunan %3").arg(what).arg(expected).arg(actual));
    if (ok) std::printf("  %s = %.6g (beklenen %.6g)\n", what.toUtf8().constData(), actual, expected);
}

void section(const char* name) { std::printf("\n[%s]\n", name); }

QString s(const char* text) { return QString::fromUtf8(text); }

struct Circuit {
    Document doc;
    QString add(const char* part, QPoint grid, int rotation = 0)
    {
        Component c = Library::create(doc, s(part), grid * kGrid);
        c.rotation = rotation;
        doc.components << c;
        return c.id;
    }
    void set(const QString& id, const char* key, double v) { doc.find(id)->props[s(key)] = PropertyValue::num(v); }
    void set(const QString& id, const char* key, const char* v) { doc.find(id)->props[s(key)] = PropertyValue::str(s(v)); }
    void wire(std::initializer_list<QPoint> grid)
    {
        Wire w{doc.nextId(QLatin1Char('w')), {}};
        for (QPoint p : grid) w.points << p * kGrid;
        doc.wires << w;
        WireOps::normalize(doc);
    }
};

SimulationResult solve(const Netlist& n, const AnalysisSettings& a)
{
    Solver solver;
    SimulationResult out;
    QEventLoop loop;
    solver.start(n, a, 1, {}, [&](SimulationResult r) {
        out = std::move(r);
        loop.quit();
    });
    if (solver.running()) loop.exec();
    return out;
}

Circuit divider(double r1 = 10e3, double r2 = 10e3)
{
    Circuit c;
    const QString v = c.add("vdc", {0, 6}), a = c.add("res", {6, 0}), b = c.add("res", {12, 6}, 1);
    c.add("gnd", {0, 12});
    c.set(v, "deger", 12.0);
    c.set(a, "deger", r1);
    c.set(b, "deger", r2);
    c.wire({{0, 3}, {0, 0}, {3, 0}});
    c.wire({{9, 0}, {12, 0}, {12, 3}});
    c.wire({{0, 9}, {0, 12}});
    c.wire({{12, 9}, {12, 12}, {0, 12}});
    c.set(c.add("netlabel", {12, 0}), "ad", "OUT");
    WireOps::normalize(c.doc);
    return c;
}

void units()
{
    section("Birimler");
    const QString ohm = s("Ω");
    const struct {
        const char* text;
        const char* unit;
        double value;
    } cases[] = {{"10k", "Ω", 1e4},    {"4,7 kΩ", "Ω", 4700}, {"4k7", "Ω", 4700},  {"1M", "Ω", 1e6},
                 {"1Meg", "Ω", 1e6},   {"1m", "Ω", 1e-3},     {"100n", "F", 1e-7}, {"100 nF", "F", 1e-7},
                 {"1 µF", "F", 1e-6},  {"1u", "F", 1e-6},     {"1F", "F", 1},      {"50 Hz", "Hz", 50},
                 {"-3.3", "V", -3.3},  {"1e3", "Ω", 1000},    {"5 %", "%", 5},     {"2R2", "Ω", 2.2},
                 {"10 ms", "s", 0.01}, {"3 mH", "H", 3e-3},   {"10 kohm", "Ω", 1e4}};
    for (const auto& c : cases) {
        const auto v = Units::parse(s(c.text), s(c.unit));
        check(v && std::fabs(*v - c.value) <= std::fabs(c.value) * 1e-12, s("ayrıştırma: ") + s(c.text));
    }
    for (const char* bad : {"", "abc", "10 kV", "1,2,3", "k", "10 x"})
        check(!Units::parse(s(bad), ohm), s("geçersiz kabul edilmemeli: ") + s(bad));
    check(Units::format(1e4, ohm) == s("10 kΩ"), s("biçim 10 kΩ"));
    check(Units::format(1e-6, s("F")) == s("1 µF"), s("biçim 1 µF: ") + Units::format(1e-6, s("F")));
    check(Units::format(1e6, ohm) == s("1 MΩ") && Units::format(1e-3, ohm) == s("1 mΩ"), s("m ve M ayrımı"));
    check(Units::format(4700, ohm) == s("4,7 kΩ"), s("ondalık virgül"));
    check(Units::formatReading(4.5454, s("V")) == s("4,545 V"), s("okuma biçimi"));
    check(Units::formatReading(0.99999, s("V")) == s("1,000 V"), s("okuma yuvarlama: ") + Units::formatReading(0.99999, s("V")));
}

void connectivity()
{
    section("Bağlantı");
    const Circuit c = divider();
    NetMap n = Connectivity::extract(c.doc);
    const QString r1 = c.doc.components[1].id, r2 = c.doc.components[2].id;
    check(n.nets.size() == 3, s("bölücüde 3 net"));
    check(n.netOf(r1, 1) == n.netOf(r2, 0), s("R1.2 ile R2.1 aynı net"));
    check(n.nets[n.netOf(r1, 1)].name == s("OUT"), s("etiket adı"));
    check(n.nets[n.netOf(r2, 1)].ground, s("R2 alt ucu toprakta"));

    Circuit x;
    const QString a = x.add("res", {-3, 0}), b = x.add("res", {9, 0});
    const QString d = x.add("res", {3, -6}, 1), e = x.add("res", {3, 6}, 1);
    x.wire({{0, 0}, {6, 0}});
    x.wire({{3, -3}, {3, 3}});
    n = Connectivity::extract(x.doc);
    check(n.netOf(a, 1) == n.netOf(b, 0) && n.netOf(d, 1) == n.netOf(e, 0), s("kesişen teller kendi netinde"));
    check(n.netOf(a, 1) != n.netOf(d, 1), s("bağlanmamış kesişme ayrı net kalır"));
    check(WireOps::isPlainCrossing(x.doc, QPoint(3, 0) * kGrid), s("kesişme algılanır"));
    WireOps::normalize(x.doc, {QPoint(3, 0) * kGrid});
    n = Connectivity::extract(x.doc);
    check(n.netOf(a, 1) == n.netOf(d, 1), s("bağla komutu netleri birleştirir"));
    check(WireOps::junctions(x.doc).size() == 1, s("eklem işareti"));

    Circuit m = divider();
    const QString before = NetlistBuilder::build(m.doc).text;
    for (const QPoint step : {QPoint(0, 3), QPoint(2, 0), QPoint(-2, -3), QPoint(5, 5)}) {
        WireOps::moveSelection(m.doc, {m.doc.components[2].id}, step * kGrid);
        check(NetlistBuilder::build(m.doc).text == before, s("taşıma bağlantıyı korur"));
    }
    for (int i = 0; i < 4; ++i) {
        WireOps::rotateSelection(m.doc, {m.doc.components[1].id});
        check(NetlistBuilder::build(m.doc).text == before, s("döndürme bağlantıyı korur"));
    }
    for (const Wire& w : m.doc.wires)
        for (int i = 1; i < w.points.size(); ++i)
            check(w.points[i].x() == w.points[i - 1].x() || w.points[i].y() == w.points[i - 1].y(), s("teller eksene paralel"));

    Circuit t;
    const QString p = t.add("res", {0, 0}), q = t.add("res", {12, 0});
    t.set(t.add("netlabel", {3, 0}), "ad", "çıkış");
    t.set(t.add("netlabel", {9, 0}), "ad", "ÇIKIŞ");
    n = Connectivity::extract(t.doc);
    check(n.netOf(p, 1) == n.netOf(q, 0), s("aynı adlı etiketler bağlıdır"));
}

void persistence()
{
    section("Proje dosyası");
    Circuit c = divider(4700, 1e6);
    c.doc.title = s("Deneme İĞÜŞÖÇ");
    c.doc.components[1].unknownFields[s("gelecekAlan")] = 42;
    c.doc.components[1].props[s("bilinmeyen")] = PropertyValue::num(7);
    c.doc.traces << TraceSpec{TraceSpec::Current, c.doc.components[1].id, 0};
    QString error;
    QStringList warnings;
    const QByteArray first = ProjectFile::serialize(c.doc);
    const auto again = ProjectFile::deserialize(first, &error, &warnings);
    check(again.has_value(), s("okunabilir: ") + error);
    check(warnings.size() == 1, s("bilinmeyen parametre uyarısı"));
    const QByteArray second = again ? ProjectFile::serialize(*again) : QByteArray();
    check(second == first, s("kaydet-aç-kaydet birebir aynı"));
    const auto a = first.split('\n'), b = second.split('\n');
    for (int i = 0; i < qMin(a.size(), b.size()); ++i)
        if (a[i] != b[i]) {
            std::printf("  satır %d: %s <> %s\n", i + 1, a[i].constData(), b[i].constData());
            break;
        }
    check(again && NetlistBuilder::build(*again).text == NetlistBuilder::build(c.doc).text, s("netlist aynı kalır"));
    check(!ProjectFile::deserialize("{bozuk", &error, &warnings) && !error.isEmpty(), s("bozuk dosya reddedilir"));
    check(!ProjectFile::deserialize("{\"schemaVersion\":99}", &error, &warnings), s("yeni şema reddedilir"));
}

QString errors(const Document& d)
{
    QStringList out;
    for (const Finding& f : RuleCheck::run(d, Connectivity::extract(d)))
        if (f.severity == Finding::Error) out << f.message;
    return out.join(QLatin1Char('|'));
}

Circuit parallelSources()
{
    Circuit k;
    k.add("vdc", {0, 0});
    k.set(k.add("vdc", {6, 0}), "deger", 6.0);
    k.add("gnd", {0, 3});
    k.wire({{0, -3}, {6, -3}});
    k.wire({{0, 3}, {6, 3}});
    return k;
}

void rules()
{
    section("Kural denetimi");
    check(errors(divider().doc).isEmpty(), s("sağlam bölücüde hata yok: ") + errors(divider().doc));

    Circuit g = divider();
    g.doc.components.removeIf([](const Component& x) { return x.libraryId == s("gnd"); });
    check(errors(g.doc).contains(s("toprağı yok")), s("toprak eksikliği"));
    check(errors(parallelSources().doc).contains(s("kısa devre")), s("paralel ideal kaynaklar"));

    Circuit y;
    y.add("vdc", {0, 0});
    y.add("gnd", {0, 3});
    y.add("cap", {3, -3});
    y.add("res", {9, -3});
    check(errors(y.doc).contains(s("yüzen")), s("yüzen düğüm: ") + errors(y.doc));

    Circuit q = divider();
    const QString d = q.add("diode", {12, 20}, 1);
    q.wire({{12, 17}, {12, 12}});
    q.set(d, "model", "OLMAYAN");
    check(errors(q.doc).contains(s("OLMAYAN")), s("eksik model"));

    Circuit r = divider();
    r.doc.components[2].refdes = s("r1");
    check(errors(r.doc).contains(s("birden fazla")), s("çakışan referans"));
}

void operatingPoint()
{
    section("DC çalışma noktası (ngspice)");
    for (double r2 : {10e3, 20e3}) {
        const Circuit c = divider(10e3, r2);
        const Netlist n = NetlistBuilder::build(c.doc);
        const SimulationResult r = solve(n, c.doc.analysis);
        check(r.ok, s("bölücü çözüldü: ") + r.error);
        if (!r.ok) continue;
        near(r.voltage(n.nets.find(s("OUT"))).value(0), 12 * r2 / (10e3 + r2), 1e-5, s("V(OUT), R2 = ") + Units::format(r2, s("Ω")));
        near(r.current(c.doc.components[1].id).value(0), 12 / (10e3 + r2), 1e-9, s("I(R1)"));
    }

    const Circuit c = divider();
    const NetMap nets = Connectivity::extract(c.doc);
    const int out = nets.find(s("OUT")), gnd = nets.find(s("GND"));
    const SimulationResult ohm = solve(NetlistBuilder::buildResistance(c.doc, out, gnd), {});
    check(ohm.ok, s("direnç ölçümü: ") + ohm.error);
    near(ohm.voltage(out).value(0) / NetlistBuilder::kTestCurrent, 5000, 0.01, s("OUT-GND direnci, 10k || 10k"));

    const SimulationResult f = solve(NetlistBuilder::build(parallelSources().doc), {});
    check(!f.ok && !f.error.isEmpty() && f.vectors.isEmpty(), s("çözümsüz devre sayı üretmez"));
    std::printf("  hata iletisi: %s\n", f.error.toUtf8().constData());
}

void transient()
{
    section("Geçici rejim (ngspice)");
    const struct {
        double r, c;
    } cases[] = {{1e3, 1e-6}, {1e3, 2e-6}, {2e3, 1e-6}};
    for (const auto& k : cases) {
        Circuit c;
        const QString v = c.add("vpulse", {0, 6}), r1 = c.add("res", {6, 0});
        const QString cap = c.add("cap", {12, 6}, 1), load = c.add("res", {18, 6}, 1);
        c.add("gnd", {0, 12});
        c.set(v, "genislik", 1.0);
        c.set(v, "periyot", 2.0);
        c.set(r1, "deger", k.r);
        c.set(cap, "deger", k.c);
        c.set(load, "deger", 10e3);
        c.wire({{0, 3}, {0, 0}, {3, 0}});
        c.wire({{9, 0}, {18, 0}, {18, 3}});
        c.wire({{12, 0}, {12, 3}});
        c.wire({{0, 9}, {0, 12}, {18, 12}, {18, 9}});
        c.wire({{12, 9}, {12, 12}});
        c.doc.analysis = {AnalysisSettings::Transient, 20e-3, 10e-6, false};
        const Netlist n = NetlistBuilder::build(c.doc);
        const SimulationResult r = solve(n, c.doc.analysis);
        check(r.ok, s("RC çözüldü: ") + r.error);
        if (!r.ok) continue;
        const QVector<double> y = r.voltage(n.nets.netOf(cap, 0));
        const double tau = k.r * 10e3 / (k.r + 10e3) * k.c, final = 5 * 10e3 / (k.r + 10e3);
        near(Measurement::valueAt(r.axis, y, 1e-6 + tau), final * (1 - std::exp(-1.0)), 5e-3,
             s("V(C), t = tau = ") + Units::format(tau, s("s"), 3));
        near(y.last(), final, 2e-3, s("son değer"));
    }

    Circuit a;
    const QString v = a.add("vsin", {0, 0}), load = a.add("res", {6, 0}, 1);
    a.add("gnd", {0, 3});
    a.wire({{0, -3}, {6, -3}});
    a.wire({{0, 3}, {6, 3}});
    a.set(v, "genlik", 10.0);
    a.set(v, "frekans", 50.0);
    a.set(v, "ofset", 2.0);
    a.doc.analysis = {AnalysisSettings::Transient, 40e-3, 20e-6, false};
    const Netlist n = NetlistBuilder::build(a.doc);
    const SimulationResult r = solve(n, a.doc.analysis);
    const QVector<double> y = r.voltage(n.nets.netOf(load, 0));
    near(Measurement::rms(r.axis, y, 0.02, 0.04), std::sqrt(50.0 + 4.0), 2e-3, s("RMS, 10 V tepe + 2 V ofset"));
    near(Measurement::mean(r.axis, y, 0.02, 0.04), 2.0, 2e-3, s("ortalama"));
}

void frequency()
{
    section("Frekans analizi (ngspice)");
    Circuit c;
    const QString v = c.add("vsin", {0, 6}), r1 = c.add("res", {6, 0}), cap = c.add("cap", {12, 6}, 1);
    c.add("gnd", {0, 12});
    c.set(r1, "deger", 1e3);
    c.set(cap, "deger", 100e-9);
    c.wire({{0, 3}, {0, 0}, {3, 0}});
    c.wire({{9, 0}, {12, 0}, {12, 3}});
    c.wire({{0, 9}, {0, 12}, {12, 12}, {12, 9}});
    c.doc.analysis.type = AnalysisSettings::Ac;
    const Netlist n = NetlistBuilder::build(c.doc);
    const SimulationResult r = solve(n, c.doc.analysis);
    check(r.ok, s("RC süzgeci çözüldü: ") + r.error);
    if (!r.ok) return;
    check(r.axis.size() == 251 && std::fabs(r.axis.first() - 10) < 1e-9, s("dekat başına 50 nokta"));
    const Wave out = r.voltageWave(n.nets.netOf(cap, 0));
    QVector<double> x = r.axis;
    for (double& f : x) f = std::log10(f);
    const double fc = 1 / (2 * std::acos(-1.0) * 1e3 * 100e-9);
    const Measurement::Band b = Measurement::halfPower(x, Measurement::decibel(out));
    near(b.peak, 0, 1e-3, s("geçirme bandı kazancı, dB"));
    check(std::isnan(b.low), s("alt kesim yok"));
    near(std::pow(10.0, b.high), fc, 3, s("kesim frekansı, Hz"));
    near(Measurement::valueAt(x, Measurement::phase(out), std::log10(fc)), -45, 0.05, s("kesimde faz"));
    const QVector<double> i = r.current(r1), ic = r.current(cap), iv = r.current(v);
    for (int k : {0, 100, 250}) {
        const double w = 2 * std::acos(-1.0) * r.axis[k] * 100e-9, z = std::hypot(1e3, 1 / w);
        near(i.value(k), 1 / z, 1e-9, s("|I(R1)|"));
        near(ic.value(k), 1 / z, 1e-9, s("|I(C1)|"));
        near(iv.value(k), 1 / z, 1e-9, s("|I(V1)|"));
    }
    near(r.voltageBetween(n.nets.netOf(r1, 0), n.nets.netOf(r1, 1)).value(250), i.value(250) * 1e3, 1e-6, s("R1 üstündeki genlik"));

    Circuit none;
    none.add("res", {0, 0}, 1);
    none.add("gnd", {0, 3});
    none.wire({{0, -3}, {4, -3}, {4, 3}, {0, 3}});
    none.doc.analysis.type = AnalysisSettings::Ac;
    check(errors(none.doc).contains(s("giriş olacak bir kaynak")), s("kaynaksız frekans analizi: ") + errors(none.doc));
}

void sweeps()
{
    section("DC tarama (ngspice)");
    Circuit d;
    const QString v = d.add("vdc", {0, 0}), diode = d.add("diode", {6, 0}, 1);
    d.add("gnd", {0, 3});
    d.wire({{0, -3}, {6, -3}});
    d.wire({{0, 3}, {6, 3}});
    AnalysisSettings& a = d.doc.analysis;
    a.type = AnalysisSettings::DcSweep;
    a.sweepStart = -1;
    a.sweepStop = 0.7;
    a.sweepStep = 0.01;
    const SimulationResult r = solve(NetlistBuilder::build(d.doc), a);
    check(r.ok && r.steps.isEmpty(), s("diyot tarandı: ") + r.error);
    check(r.axis.size() == 171 && std::fabs(r.axis.first() + 1) < 1e-12, s("tarama noktaları"));
    const QVector<double> i = r.current(diode);
    check(Measurement::valueAt(r.axis, i, -0.5) < 0 && i.value(0) > -1e-6, s("ters yönde yalnız sızıntı"));
    // V = n Vt ln(I/IS + 1) + I RS
    const double at = i.value(i.size() - 1);
    near(1.8 * 0.0258649 * std::log(at / 2e-9 + 1) + at * 0.5, 0.7, 1e-3, s("diyot denklemi, V"));

    Circuit q;
    const QString t = q.add("npn", {0, 0}), vce = q.add("vdc", {10, 0}), ib = q.add("idc", {-10, 3}, 2);
    q.add("gnd", {-10, 6});
    auto label = [&](QPoint p, const char* name) { q.set(q.add("netlabel", p), "ad", name); };
    const PartDef* def = Library::part(s("npn"));
    label(q.doc.find(t)->toScene(def->pins[0].pos) / kGrid, "C");
    label({10, -3}, "C");
    label(q.doc.find(t)->toScene(def->pins[1].pos) / kGrid, "B");
    label({-10, 0}, "B");
    label(q.doc.find(t)->toScene(def->pins[2].pos) / kGrid, "GND");
    label({10, 3}, "GND");
    AnalysisSettings& f = q.doc.analysis;
    f.type = AnalysisSettings::DcSweep;
    f.sweepSource = vce;
    f.sweepStop = 10;
    f.sweepStep = 0.1;
    f.family = true;
    f.familyStart = 10e-6;
    f.familyStop = 30e-6;
    f.familyStep = 10e-6;
    check(errors(q.doc).isEmpty(), s("eğri ailesi kuralları: ") + errors(q.doc));
    check(Library::familySource(q.doc) == ib, s("ikinci kaynak kendiliğinden seçildi"));
    const SimulationResult g = solve(NetlistBuilder::build(q.doc), f);
    check(g.ok && g.steps.size() == 3 && g.axis.size() == 101, s("üç eğri: ") + g.error);
    for (int k = 0; k < g.steps.size(); ++k) {
        // Gummel-Poon: BF = 100, VAF = 100 V, IKF = 0,1 A, VBE yaklaşık 0,7 V
        const double highInjection = (1 + std::sqrt(1 + 4 * 100 * g.steps[k] / 0.1)) / 2;
        near(Measurement::valueAt(g.axis, g.current(t, 0, k), 5.0) / g.steps[k], 100 * (1 + (5 - 0.7) / 100) / highInjection, 0.1, s("IC / IB, VCE = 5 V"));
    }

    q.doc.components.removeIf([&](const Component& c) { return c.id == ib; });
    check(errors(q.doc).contains(s("başka bir kaynak")), s("ikinci kaynak eksikliği"));

    QString error;
    QStringList warnings;
    const QByteArray saved = ProjectFile::serialize(d.doc);
    const auto back = ProjectFile::deserialize(saved, &error, &warnings);
    check(back && ProjectFile::serialize(*back) == saved && back->analysis.sweepStart == -1, s("tarama ayarı dosyada korunur"));
    const auto old = ProjectFile::deserialize("{\"schemaVersion\":1,\"analysis\":{\"type\":\"tran\",\"stopTime\":{\"value\":0.5}}}", &error, &warnings);
    check(old && old->analysis.type == AnalysisSettings::Transient && old->analysis.stopTime == 0.5 && old->analysis.sweepStop == 5, s("1. şema dosyası açılır"));
    const auto bad = ProjectFile::deserialize("{\"schemaVersion\":2,\"analysis\":{\"type\":\"dc\",\"sweep\":{\"start\":0,\"stop\":1,\"step\":1e-12}}}", &error, &warnings);
    check(bad && bad->analysis.sweepStep == 0.05, s("aşırı nokta isteyen aralık alınmaz"));
}

void models()
{
    section("Modeller");
    QStringList rejected;
    const auto list = Library::parseModelText(
        s("* test\n.model D1N D(IS=1n\n+ RS=1)\n.subckt X 1 2\n.ends\n.model J1 NJF(VTO=-2)\n.model SW1 SW(VT=1)\n"), &rejected);
    check(list.size() == 2 && list[1].type == s("NJF") && list[0].text.contains(s("RS=1")), s("devam satırlı model okunur"));
    check(rejected.size() == 3, s("desteklenmeyenler raporlanır"));

    // Üç uçlu elemanlar: kontrol ucu ve yük aynı besleme hattına dirençle bağlanır.
    for (const char* id : {"npn", "pnp", "nmos", "pmos"}) {
        const bool mos = s(id).endsWith(s("mos"));
        const bool pType = s(id).startsWith(QLatin1Char('p'));
        Circuit c;
        const QString q = c.add(id, {0, 0}), v = c.add("vdc", {-20, 0});
        const QString load = c.add("res", {10, 0}, 1), drive = c.add("res", {-9, 0});
        c.set(v, "deger", pType ? -10.0 : 10.0);
        c.set(drive, "deger", mos ? 1e3 : 1e6);
        c.add("gnd", {-20, 3});
        const PartDef* def = Library::part(s(id));
        const QPoint out = c.doc.find(q)->toScene(def->pins[0].pos) / kGrid;
        const QPoint common = c.doc.find(q)->toScene(def->pins[2].pos) / kGrid;
        auto label = [&](QPoint at, const char* name) { c.set(c.add("netlabel", at), "ad", name); };
        label(out, "cikis");
        label({10, 3}, "cikis");
        label(common, "GND");
        label({10, -3}, "besleme");
        label({-20, -3}, "besleme");
        label({-12, 0}, "besleme");
        c.wire({{-6, 0}, {-3, 0}});
        check(errors(c.doc).isEmpty(), s(id) + s(" kural hatası: ") + errors(c.doc));
        const SimulationResult r = solve(NetlistBuilder::build(c.doc), {});
        const double i = r.current(load).value(0);
        check(r.ok && std::fabs(i) > 1e-4 && std::fabs(i) < 1.01e-2, s(id) + s(" iletimde olmalı: ") + r.error);
        std::printf("  %-5s yük akımı %s\n", id, Units::format(i, s("A"), 4).toUtf8().constData());
    }

    Circuit z;
    const QString v = z.add("vdc", {0, 6}), rs = z.add("res", {6, 0}), dz = z.add("zener", {12, 6}, 3);
    z.add("gnd", {0, 12});
    z.set(v, "deger", 12.0);
    z.set(rs, "deger", 1380.0);
    z.wire({{0, 3}, {0, 0}, {3, 0}});
    z.wire({{9, 0}, {12, 0}, {12, 3}});
    z.wire({{0, 9}, {0, 12}, {12, 12}, {12, 9}});
    const Netlist n = NetlistBuilder::build(z.doc);
    const SimulationResult r = solve(n, {});
    near(r.voltage(n.nets.netOf(dz, 1)).value(0), 5.1, 0.05, s("Zener gerilimi, 5 mA"));
}

void messages()
{
    section("Çözücü iletileri");
    const Netlist n;
    auto has = [&](const char* log, const char* expected) {
        const QString text = SolverMessages::explain({s(log)}, n);
        check(text.contains(s(expected)), s(log) + s(" -> ") + text);
    };
    has("Warning: singular matrix:  check node out", "tek bir çözümü yok");
    has("doAnalyses: TRAN:  Timestep too small; time = 1e-5", "zaman adımı");
    has("doAnalyses: iteration limit reached", "Başlangıç çalışma noktası");
}

void examples()
{
    section("Örnek projeler");
    const auto files = QDir(s(ORNEK_KLASORU)).entryInfoList({s("*.devreatolyesi")}, QDir::Files, QDir::Name);
    for (const QFileInfo& f : files) {
        QString error;
        QStringList warnings;
        const auto d = ProjectFile::load(f.filePath(), &error, &warnings);
        check(d && warnings.isEmpty(), f.fileName() + s(": ") + error + warnings.join(QLatin1Char(' ')));
        if (!d) continue;
        const Netlist n = NetlistBuilder::build(*d);
        for (const Finding& x : RuleCheck::run(*d, n.nets)) check(false, f.fileName() + s(": ") + x.message);
        check(!d->lesson.isEmpty(), f.fileName() + s(": ders notu var"));
        const SimulationResult r = solve(n, d->analysis);
        check(r.ok, f.fileName() + s(": ") + r.error);
        const QVector<double> y = r.voltage(n.nets.find(s(n.nets.find(s("OUT")) >= 0 ? "OUT" : "ARTI")));
        check(!y.isEmpty(), f.fileName() + s(": çıkış neti var"));
        if (!y.isEmpty())
            std::printf("  %-40s V(OUT) son = %s\n", f.fileName().toUtf8().constData(),
                        Units::formatReading(y.last(), s("V")).toUtf8().constData());
    }
}

}

int main(int argc, char** argv)
{
    QCoreApplication app(argc, argv);
    units();
    connectivity();
    persistence();
    rules();
    operatingPoint();
    transient();
    frequency();
    sweeps();
    models();
    messages();
    examples();
    std::printf("\n%d geçti, %d kaldı\n", passed, failed);
    return failed ? 1 : 0;
}
