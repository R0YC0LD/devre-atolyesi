#include "domain/Units.h"
#include "library/Library.h"
#include "spice/Netlist.h"

#include <functional>
#include <cmath>

namespace {

QString key(const char* s) { return QString::fromLatin1(s); }

struct Writer {
    const Document& doc;
    Netlist& out;
    QStringList lines;
    QStringList saves;
    QStringList models;
    QSet<QString> names;

    Writer(const Document& d, Netlist& o) : doc(d), out(o) {}

    QString deviceName(QChar letter, const Component& c)
    {
        QString base;
        for (const QChar ch : c.refdes) base += ch.unicode() < 128 && ch.isLetterOrNumber() ? ch : QChar(u'_');
        if (!base.startsWith(letter, Qt::CaseInsensitive)) base = letter + QLatin1Char('_') + base;
        QString name = base;
        for (int n = 2; names.contains(name.toLower()); ++n) name = base + QLatin1Char('_') + QString::number(n);
        names.insert(name.toLower());
        out.deviceOf.insert(name.toLower(), c.id);
        return name;
    }

    void addModel(const QString& name)
    {
        if (const auto m = Library::findModel(doc, name); m && !models.contains(m->text)) models << m->text;
    }

    void current(const Component& c, const QString& label, const QString& vector)
    {
        out.currents[c.id] << CurrentVector{label, vector};
        if (vector.startsWith(QLatin1Char('@')) && doc.analysis.type != AnalysisSettings::Ac) saves << vector;
    }

    void internal(const Component& c, const QString& device, std::initializer_list<const char*> names)
    {
        if (doc.analysis.type == AnalysisSettings::Ac) return;
        for (const char* n : names) {
            const QString v = QStringLiteral("@%1[%2]").arg(device.toLower(), QLatin1String(n));
            out.internals[c.id].insert(QLatin1String(n), v);
            saves << v;
        }
    }

    // Ucu 0 V'luk bir kaynakla seri bağlar, böylece akım her analizde okunur. Pozitif yön uçtan içeridir.
    QString metered(const Component& c, const QString& device, int pin, const QString& node, const QString& label, bool outward = false)
    {
        const QString inner = QStringLiteral("%1_u%2").arg(device.toLower()).arg(pin), name = QStringLiteral("V%1").arg(inner);
        lines << (outward ? QStringLiteral("%1 %3 %2 0") : QStringLiteral("%1 %2 %3 0")).arg(name, node, inner);
        out.deviceOf.insert(name.toLower(), c.id);
        current(c, label, name.toLower() + QStringLiteral("#branch"));
        return inner;
    }

    void admittance(const Component& c, double conductance, double capacitance, int from = 0, int to = 1)
    {
        CurrentVector& v = out.currents[c.id].last();
        v.from = out.nets.netOf(c.id, from);
        v.to = out.nets.netOf(c.id, to);
        v.conductance = conductance;
        v.capacitance = capacitance;
    }
};

QString generator(const Component& c)
{
    using Units::spice;
    const double a = c.number(key("genlik")), offset = c.number(key("ofset")), f = c.number(key("frekans")), period = 1 / f;
    const QString shape = c.text(key("dalga"));
    if (shape == u"sinus") return QStringLiteral("SIN(%1 %2 %3)").arg(spice(offset), spice(a), spice(f));
    double rise = period / 1000, fall = rise, width = period * c.number(key("doluluk")) / 100 - rise;
    if (shape == u"ucgen") {
        width = period * 1e-5;
        rise = fall = period / 2 - width;
    } else if (shape == u"testere") {
        width = period * 1e-5;
        rise = period - fall - 2 * width;
    }
    return QStringLiteral("PULSE(%1 %2 0 %3 %4 %5 %6)").arg(spice(offset - a), spice(offset + a), spice(rise), spice(fall), spice(width), spice(period));
}

bool fullyOpen(const NetMap& nets, const Component& c, int pinCount)
{
    for (int i = 0; i < pinCount; ++i) {
        const Net& n = nets.nets[nets.netOf(c.id, i)];
        if (n.pins.size() > 1 || n.ground) return false;
    }
    return true;
}

void writeDevices(Writer& w, const std::function<QString(const QString&, int)>& node, const QString& ground, bool deenergized)
{
    QSet<QString> rails;
    using Units::spice;
    const QString input = w.doc.analysis.type == AnalysisSettings::Ac ? Library::sweepSource(w.doc) : QString();
    auto ac = [&](const Component& c) { return c.id == input ? QStringLiteral("AC 1 ") : QString(); };
    for (const Component& c : w.doc.components) {
        const PartDef* def = Library::part(c.libraryId);
        if (!def || def->pins.isEmpty()) continue;
        if (fullyOpen(w.out.nets, c, int(def->pins.size()))) continue;

        auto n = [&](int pin) { return node(c.id, pin); };
        auto v = [&](const char* k) { return spice(c.number(key(k))); };
        auto twoPin = [&](const QString& name, const QString& rest) {
            w.lines << QStringLiteral("%1 %2 %3 %4").arg(name, n(0), n(1), rest);
        };
        auto initial = [&] { return w.doc.analysis.useInitialConditions ? QStringLiteral(" IC=") + v("ic") : QString(); };
        const QString label = QStringLiteral("I(%1)").arg(c.refdes);
        const QString model = c.text(key("model"));

        switch (def->spice) {
        case PartDef::Resistor: {
            const QString d = w.deviceName(u'R', c);
            twoPin(d, v("deger"));
            w.current(c, label, QStringLiteral("@%1[i]").arg(d.toLower()));
            w.admittance(c, 1 / c.number(key("deger")), 0);
            break;
        }
        case PartDef::Lamp:
        case PartDef::Thermistor:
        case PartDef::Photoresistor: {
            const QString d = w.deviceName(u'R', c);
            const double ohms = Library::resistance(c);
            twoPin(d, spice(ohms));
            w.current(c, label, QStringLiteral("@%1[i]").arg(d.toLower()));
            w.admittance(c, 1 / ohms, 0);
            break;
        }
        case PartDef::Potentiometer: {
            const QString d = w.deviceName(u'R', c);
            const double total = c.number(key("deger")), least = total * 1e-6;
            const double first = qBound(least, total * c.number(key("konum")) / 100, total - least);
            w.lines << QStringLiteral("%1 %2 %3 %4").arg(d, n(0), n(2), spice(first));
            w.current(c, QStringLiteral("I1(%1)").arg(c.refdes), QStringLiteral("@%1[i]").arg(d.toLower()));
            w.admittance(c, 1 / first, 0, 0, 2);
            w.lines << QStringLiteral("%1_2 %2 %3 %4").arg(d, n(1), n(2), spice(total - first));
            w.current(c, QStringLiteral("I2(%1)").arg(c.refdes), QStringLiteral("@%1_2[i]").arg(d.toLower()));
            w.admittance(c, 1 / (total - first), 0, 1, 2);
            break;
        }
        case PartDef::Switch: {
            const QString d = w.deviceName(u'R', c);
            const char* value = c.text(key("durum")) == u"kapali" ? "ron" : "roff";
            twoPin(d, v(value));
            w.current(c, label, QStringLiteral("@%1[i]").arg(d.toLower()));
            w.admittance(c, 1 / c.number(key(value)), 0);
            break;
        }
        case PartDef::Capacitor: {
            const QString d = w.deviceName(u'C', c);
            twoPin(d, v("deger") + initial());
            w.current(c, label, QStringLiteral("@%1[i]").arg(d.toLower()));
            w.admittance(c, 0, c.number(key("deger")));
            break;
        }
        case PartDef::Inductor: {
            const QString d = w.deviceName(u'L', c);
            twoPin(d, v("deger") + initial());
            w.current(c, label, d.toLower() + QStringLiteral("#branch"));
            break;
        }
        case PartDef::VDc:
        case PartDef::VSin:
        case PartDef::VPulse:
        case PartDef::Generator:
        case PartDef::Mains:
        case PartDef::Ammeter: {
            const QString d = w.deviceName(u'V', c);
            QString rest = QStringLiteral("DC 0");
            if (!deenergized && def->spice == PartDef::VDc)
                rest = QStringLiteral("DC ") + v("deger");
            else if (!deenergized && def->spice == PartDef::VSin)
                rest = QStringLiteral("SIN(%1 %2 %3 %4)").arg(v("ofset"), v("genlik"), v("frekans"), v("gecikme"));
            else if (!deenergized && def->spice == PartDef::VPulse)
                rest = QStringLiteral("PULSE(%1 %2 %3 %4 %5 %6 %7)")
                           .arg(v("v1"), v("v2"), v("gecikme"), v("yukselme"), v("dusme"), v("genislik"), v("periyot"));
            else if (!deenergized && def->spice == PartDef::Mains)
                rest = QStringLiteral("SIN(0 %1 %2 0 0 %3)").arg(spice(c.number(key("etkin")) * std::sqrt(2.0)), v("frekans"), v("faz"));
            else if (!deenergized && def->spice == PartDef::Generator)
                rest = generator(c);
            twoPin(d, ac(c) + rest);
            w.current(c, label, d.toLower() + QStringLiteral("#branch"));
            break;
        }
        case PartDef::ISin: {
            if (deenergized) break;
            const QString d = w.deviceName(u'I', c);
            twoPin(d, ac(c) + QStringLiteral("SIN(%1 %2 %3)").arg(v("ofset"), v("genlik"), v("frekans")));
            w.current(c, label, QStringLiteral("@%1[current]").arg(d.toLower()));
            break;
        }
        case PartDef::Battery: {
            const QString d = w.deviceName(u'V', c), inner = d.toLower() + QStringLiteral("_ic");
            w.lines << QStringLiteral("%1 %2 %3 DC %4").arg(d, inner, n(1), deenergized ? QStringLiteral("0") : v("gerilim"))
                    << QStringLiteral("R%1 %2 %3 %4").arg(d, n(0), inner, v("ic"));
            w.current(c, label, d.toLower() + QStringLiteral("#branch"));
            break;
        }
        case PartDef::Rail: {
            if (rails.contains(n(0))) break;
            rails.insert(n(0));
            const QString d = w.deviceName(u'V', c);
            w.lines << QStringLiteral("%1 %2 %3 DC %4").arg(d, n(0), ground, deenergized ? QStringLiteral("0") : v("gerilim"));
            w.current(c, label, d.toLower() + QStringLiteral("#branch"));
            break;
        }
        case PartDef::IDc: {
            if (deenergized) break;
            const QString d = w.deviceName(u'I', c);
            twoPin(d, ac(c) + QStringLiteral("DC ") + v("deger"));
            w.current(c, label, QStringLiteral("@%1[current]").arg(d.toLower()));
            break;
        }
        case PartDef::Diode: {
            const QString d = w.deviceName(u'D', c);
            twoPin(d, model);
            w.addModel(model);
            w.current(c, label, QStringLiteral("@%1[id]").arg(d.toLower()));
            w.internal(c, d, {"gd"});
            break;
        }
        case PartDef::Zener: {
            const QString d = w.deviceName(u'D', c);
            const QString own = QStringLiteral("ZENER_") + d;
            twoPin(d, own);
            const double vz = c.number(key("vz")), iz = c.number(key("iz")), rz = c.number(key("rz"));
            if (rz > 0) {
                // Dinamik direnç, üstel kırılmanın iz'deki eğimi ile seri direncin toplamıdır.
                constexpr double vt = 0.025865;
                const double nbv = qMin(1.0, rz * iz / vt / 2), rs = rz - nbv * vt / iz;
                w.models << QStringLiteral(".model %1 D(IS=1n RS=%4 N=1.8 BV=%2 IBV=%3 NBV=%5)")
                                .arg(own, spice(vz - iz * rs), v("iz"), spice(rs), spice(nbv));
            } else {
                w.models << QStringLiteral(".model %1 D(IS=1n RS=1 N=1.5 BV=%2 IBV=%3)").arg(own, v("vz"), v("iz"));
            }
            w.current(c, label, QStringLiteral("@%1[id]").arg(d.toLower()));
            w.internal(c, d, {"gd"});
            break;
        }
        case PartDef::Bjt: {
            const QString d = w.deviceName(u'Q', c);
            w.lines << QStringLiteral("%1 %2 %3 %4 %5").arg(d, n(0), n(1), n(2), model);
            w.addModel(model);
            for (const QString& t : {QStringLiteral("C"), QStringLiteral("B"), QStringLiteral("E")})
                w.current(c, QStringLiteral("I%1(%2)").arg(t, c.refdes),
                          QStringLiteral("@%1[i%2]").arg(d.toLower(), t.toLower()));
            w.internal(c, d, {"gm", "gpi", "go"});
            break;
        }
        case PartDef::Mosfet: {
            const QString d = w.deviceName(u'M', c);
            w.lines << QStringLiteral("%1 %2 %3 %4 %4 %5 W=%6 L=%7").arg(d, n(0), n(1), n(2), model, v("w"), v("l"));
            w.addModel(model);
            w.current(c, QStringLiteral("ID(%1)").arg(c.refdes), QStringLiteral("@%1[id]").arg(d.toLower()));
            w.internal(c, d, {"gm", "gds", "von", "vdsat"});
            break;
        }
        case PartDef::Jfet:
        case PartDef::PowerMosfet: {
            const QString d = w.deviceName(def->spice == PartDef::Jfet ? u'J' : u'M', c);
            const QString drain = w.metered(c, d, 0, n(0), QStringLiteral("ID(%1)").arg(c.refdes));
            w.lines << QStringLiteral("%1 %2 %3 %4 %5").arg(d, drain, n(1), n(2), model);
            w.addModel(model);
            w.internal(c, d, {"gm", "gds"});
            break;
        }
        case PartDef::Photodiode: {
            const QString d = w.deviceName(u'D', c), anode = w.metered(c, d, 0, n(0), label);
            w.lines << QStringLiteral("%1 %2 %3 %4").arg(d, anode, n(1), model);
            if (!deenergized) w.lines << QStringLiteral("I%1 %2 %3 DC %4").arg(d, n(1), anode, v("isik"));
            w.addModel(model);
            break;
        }
        case PartDef::Bridge: {
            const QString d = w.deviceName(u'D', c), plus = w.metered(c, d, 2, n(2), label, true);
            const QString ends[4][2] = {{n(0), plus}, {n(1), plus}, {n(3), n(0)}, {n(3), n(1)}};
            for (int i = 0; i < 4; ++i) w.lines << QStringLiteral("%1_%2 %3 %4 %5").arg(d).arg(i + 1).arg(ends[i][0], ends[i][1], model);
            w.addModel(model);
            break;
        }
        case PartDef::Transformer:
        case PartDef::TappedTransformer: {
            const QString d = w.deviceName(u'L', c), p = d.toLower() + QStringLiteral("_p"), s = d.toLower() + QStringLiteral("_s");
            const double lp = c.number(key("lp")), ls = lp / std::pow(c.number(key("oran")), 2);
            const bool tapped = def->spice == PartDef::TappedTransformer;
            w.lines << QStringLiteral("R%1_p %2 %3 %4").arg(d, n(0), p, v("rp")) << QStringLiteral("%1 %2 %3 %4").arg(d, p, n(1), v("lp"));
            w.current(c, QStringLiteral("I1(%1)").arg(c.refdes), d.toLower() + QStringLiteral("#branch"));
            const QString out1 = w.metered(c, d, 2, n(2), QStringLiteral("I2(%1)").arg(c.refdes), true);
            w.lines << QStringLiteral("R%1_s %2 %3 %4").arg(d, s, out1, v("rs")) << QStringLiteral("%1_2 %2 %3 %4").arg(d, s, n(3), spice(ls))
                    << QStringLiteral("K%1 %1 %1_2 %2").arg(d, v("kuplaj"));
            if (!tapped) break;
            const QString out2 = w.metered(c, d, 4, n(4), QStringLiteral("I3(%1)").arg(c.refdes), true);
            w.lines << QStringLiteral("R%1_t %2_t %3 %4").arg(d, d.toLower(), out2, v("rs")) << QStringLiteral("%1_3 %2 %3_t %4").arg(d, n(3), d.toLower(), spice(ls))
                    << QStringLiteral("K%1_b %1 %1_3 %2").arg(d, v("kuplaj")) << QStringLiteral("K%1_c %1_2 %1_3 %2").arg(d, v("kuplaj"));
            break;
        }
        case PartDef::TimedSwitch: {
            const QString d = w.deviceName(u'S', c), control = d.toLower() + QStringLiteral("_d");
            const bool closed = c.text(key("durum")) == u"kapali";
            w.lines << QStringLiteral("%1 %2 %3 %4 0 SW_%1").arg(d, w.metered(c, d, 0, n(0), label), n(1), control)
                    << QStringLiteral("V%1 %2 0 PULSE(%3 %4 %5 1u 1u 1e9)").arg(d, control, closed ? QStringLiteral("1") : QStringLiteral("0"), closed ? QStringLiteral("0") : QStringLiteral("1"), v("an"));
            w.models << QStringLiteral(".model SW_%1 SW(VT=0.5 VH=0 RON=%2 ROFF=%3)").arg(d, v("ron"), v("roff"));
            break;
        }
        case PartDef::VoltageSwitch: {
            const QString d = w.deviceName(u'S', c);
            w.lines << QStringLiteral("%1 %2 %3 %4 %5 SW_%1").arg(d, w.metered(c, d, 0, n(0), label), n(1), n(2), n(3));
            w.models << QStringLiteral(".model SW_%1 SW(VT=%2 VH=0 RON=%3 ROFF=%4)").arg(d, v("esik"), v("ron"), v("roff"));
            break;
        }
        case PartDef::Vcvs:
        case PartDef::Vccs:
        case PartDef::Cccs:
        case PartDef::Ccvs: {
            if (deenergized) break;
            const bool byCurrent = def->spice == PartDef::Cccs || def->spice == PartDef::Ccvs;
            const QChar letter = def->spice == PartDef::Vcvs ? u'E' : def->spice == PartDef::Vccs ? u'G' : def->spice == PartDef::Cccs ? u'F' : u'H';
            const QString d = w.deviceName(letter, c);
            const QString top = w.metered(c, d, 0, n(0), label);
            if (byCurrent) w.lines << QStringLiteral("V%1_d %2 %3 0").arg(d, n(2), n(3));
            w.lines << QStringLiteral("%1 %2 %3 %4 %5").arg(d, top, n(1), byCurrent ? QStringLiteral("V%1_d").arg(d) : n(2) + u' ' + n(3), v("kazanc"));
            break;
        }
        case PartDef::IdealOpamp: {
            if (deenergized) break;
            // 10 ns'lik gecikme, geri beslemeli konum değiştirmede çözücünün takılmasını önler.
            const QString d = w.deviceName(u'E', c), x = d.toLower();
            w.lines << QStringLiteral("B%1 %2_a 0 V=%3*tanh(%4*V(%5,%6)/%3)").arg(d, x, v("doyma"), v("kazanc"), n(0), n(1))
                    << QStringLiteral("R%1 %2_a %2_b 1k").arg(d, x) << QStringLiteral("C%1 %2_b 0 10p").arg(d, x)
                    << QStringLiteral("%1 %2 %3 %4_b 0 1").arg(d, w.metered(c, d, 2, n(2), label), ground, x);
            break;
        }
        case PartDef::Block: {
            if (deenergized) break;
            const QString d = w.deviceName(u'X', c);
            QStringList nodes;
            for (int i = 0; i < def->pins.size(); ++i)
                nodes << (def->metered.contains(i) ? w.metered(c, d, i, n(i), QStringLiteral("I%1(%2)").arg(def->pins[i].name, c.refdes)) : n(i));
            w.lines << d + u' ' + nodes.join(u' ') + u' ' + model;
            w.addModel(model);
            break;
        }
        default: break;
        }
    }
}

}

namespace NetlistBuilder {

Netlist build(const Document& doc)
{
    Netlist out;
    out.nets = Connectivity::extract(doc);
    Writer w(doc, out);
    writeDevices(w, [&](const QString& id, int pin) { return out.nets.nets[out.nets.netOf(id, pin)].spiceName; }, QStringLiteral("0"), false);

    QStringList text{QStringLiteral("* Devre Atolyesi")};
    text += w.lines;
    text += w.models;
    text << QStringLiteral(".options itl1=500 itl4=50 trtol=1") << QStringLiteral(".save all");
    for (const QString& s : w.saves) text << QStringLiteral(".save ") + s;
    const AnalysisSettings& a = doc.analysis;
    auto range = [](double start, double stop, double step) {
        return Units::spice(start) + u' ' + Units::spice(stop) + u' ' + Units::spice(step);
    };
    auto refdes = [&](const QString& id) { return doc.find(id) ? doc.find(id)->refdes : QString(); };
    switch (a.type) {
    case AnalysisSettings::OperatingPoint: text << QStringLiteral(".op"); break;
    case AnalysisSettings::Transient:
        text << QStringLiteral(".tran %1 %2 0 %1%3")
                    .arg(Units::spice(a.maxStep), Units::spice(a.stopTime), a.useInitialConditions ? QStringLiteral(" UIC") : QString());
        out.axisName = QStringLiteral("zaman");
        out.axisUnit = QStringLiteral("s");
        break;
    case AnalysisSettings::Ac:
        text << QStringLiteral(".ac dec %1 %2 %3").arg(Units::spice(a.acPoints), Units::spice(a.acStart), Units::spice(a.acStop));
        out.axisName = QStringLiteral("frekans");
        out.axisUnit = QStringLiteral("Hz");
        break;
    case AnalysisSettings::DcSweep: {
        const QString first = Library::sweepSource(doc), second = a.family ? Library::familySource(doc) : QString();
        QString line = QStringLiteral(".dc ") + out.deviceOf.key(first) + u' ' + range(a.sweepStart, a.sweepStop, a.sweepStep);
        if (a.family) line += u' ' + out.deviceOf.key(second) + u' ' + range(a.familyStart, a.familyStop, a.familyStep);
        text << line;
        out.axisName = refdes(first);
        out.axisUnit = Library::sourceUnit(doc, first);
        out.familyName = refdes(second);
        out.familyUnit = Library::sourceUnit(doc, second);
        break;
    }
    }
    text << QStringLiteral(".end");
    out.text = text.join(QLatin1Char('\n')) + QLatin1Char('\n');
    return out;
}

Netlist buildResistance(const Document& source, int positiveNet, int negativeNet)
{
    Document doc = source;
    doc.analysis = {};
    Netlist out;
    out.nets = Connectivity::extract(doc);
    auto nodeName = [&](int net) {
        if (net == negativeNet) return QStringLiteral("0");
        const Net& n = out.nets.nets[net];
        return n.ground ? QStringLiteral("toprak_ref") : n.spiceName;
    };
    QString ground = QStringLiteral("toprak_ref");
    for (int i = 0; i < out.nets.nets.size(); ++i)
        if (out.nets.nets[i].ground) ground = nodeName(i);
    Writer w(doc, out);
    writeDevices(w, [&](const QString& id, int pin) { return nodeName(out.nets.netOf(id, pin)); }, ground, true);

    QStringList text{QStringLiteral("* Devre Atolyesi - direnc olcumu")};
    text += w.lines;
    text << QStringLiteral("I_olcum 0 %1 DC %2").arg(nodeName(positiveNet), Units::spice(kTestCurrent));
    text += w.models;
    text << QStringLiteral(".options rshunt=1e12") << QStringLiteral(".op") << QStringLiteral(".end");
    out.text = text.join(QLatin1Char('\n')) + QLatin1Char('\n');
    return out;
}

}
