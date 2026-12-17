#include "domain/DisjointSet.h"
#include "library/Library.h"
#include "spice/Netlist.h"

namespace {

Finding at(Finding::Severity severity, const QString& message, const Component& c)
{
    return {severity, message, c.id, c.pos, true};
}

Finding general(const QString& message) { return {Finding::Error, message, {}, {}, false}; }

}

QVector<Finding> RuleCheck::run(const Document& doc, const NetMap& map)
{
    QVector<Finding> out;
    const int netCount = int(map.nets.size());
    int ground = -1;
    for (int i = 0; i < netCount; ++i)
        if (map.nets[i].ground) ground = i;

    const AnalysisSettings& a = doc.analysis;
    const bool sweep = a.type == AnalysisSettings::DcSweep;
    QStringList needed;
    if (sweep || a.type == AnalysisSettings::Ac) needed << Library::sweepSource(doc);
    if (sweep && a.family) needed << Library::familySource(doc);

    bool hasDevice = false;
    QSet<QString> refs;
    DisjointSet dc(netCount);
    DisjointSet loops(netCount);
    QVector<bool> used(netCount, false);
    QHash<int, double> rails;

    for (const Component& c : doc.components) {
        const PartDef* def = Library::part(c.libraryId);
        if (!def) {
            out << at(Finding::Error, QStringLiteral("\"%1\" türü bu sürümün kütüphanesinde yok, eleman çözüme giremez.").arg(c.libraryId), c);
            continue;
        }
        if (!def->prefix.isEmpty()) {
            const QString folded = c.refdes.toLower();
            if (c.refdes.isEmpty())
                out << at(Finding::Error, QStringLiteral("Referansı boş eleman var."), c);
            else if (refs.contains(folded))
                out << at(Finding::Error, QStringLiteral("%1 referansı birden fazla elemanda kullanılıyor.").arg(c.refdes), c);
            refs.insert(folded);
        }
        if (def->spice == PartDef::NetLabel && c.text(QStringLiteral("ad")).trimmed().isEmpty())
            out << at(Finding::Warning, QStringLiteral("Net etiketinin adı boş."), c);
        if (def->pins.isEmpty()) continue;

        if (def->spice == PartDef::NetLabel || def->spice == PartDef::Probe || def->spice == PartDef::Ground) {
            if (map.nets[map.netOf(c.id, 0)].pins.isEmpty())
                out << at(Finding::Warning, QStringLiteral("%1 hiçbir elemana bağlı değil.").arg(c.refdes.isEmpty() ? def->name : c.refdes), c);
            continue;
        }

        QStringList open;
        for (int i = 0; i < def->pins.size(); ++i) {
            const Net& n = map.nets[map.netOf(c.id, i)];
            if (n.pins.size() == 1 && !n.ground) open << def->pins[i].name;
        }
        if (open.size() == def->pins.size()) {
            if (needed.contains(c.id))
                out << at(Finding::Error, QStringLiteral("%1 analizin giriş kaynağı ama devreye bağlı değil.").arg(c.refdes), c);
            else
                out << at(Finding::Warning, QStringLiteral("%1 devreye bağlı değil, çözüme katılmıyor.").arg(c.refdes), c);
            continue;
        }
        if (!open.isEmpty())
            out << at(Finding::Warning, QStringLiteral("%1 elemanında açık uç: %2").arg(c.refdes, open.join(QStringLiteral(", "))), c);

        const QString type = Library::modelTypeOf(*def);
        if (!type.isEmpty()) {
            const QString name = c.text(QStringLiteral("model"));
            const auto m = Library::findModel(doc, name);
            if (!m)
                out << at(Finding::Error, QStringLiteral("%1 için \"%2\" modeli bulunamadı. Modeli içe alın veya başka model seçin.").arg(c.refdes, name), c);
            else if (m->type != type)
                out << at(Finding::Error, QStringLiteral("%1 için \"%2\" modeli uygun türde değil (%3 bekleniyor).").arg(c.refdes, name, type), c);
        }
        if (def->spice == PartDef::VPulse) {
            const double busy = c.number(QStringLiteral("yukselme")) + c.number(QStringLiteral("dusme"))
                                + c.number(QStringLiteral("genislik"));
            if (c.number(QStringLiteral("periyot")) < busy)
                out << at(Finding::Error, QStringLiteral("%1 periyodu, darbe süresi ile yükselme ve düşme toplamından kısa.").arg(c.refdes), c);
        }
        if (def->spice == PartDef::Voltmeter) continue;

        hasDevice = true;
        for (int i = 0; i < def->pins.size(); ++i) used[map.netOf(c.id, i)] = true;
        const int a = map.netOf(c.id, 0);
        const int b = def->pins.size() > 1 ? map.netOf(c.id, 1) : -1;
        auto pin = [&](int i) { return map.netOf(c.id, i); };
        auto joinAll = [&] {
            for (int i = 1; i < def->pins.size(); ++i) dc.join(a, pin(i));
        };
        auto ideal = [&](int x, int y) {
            dc.join(x, y);
            if (!loops.join(x, y)) out << at(Finding::Error, QStringLiteral("%1 kısa devre: ideal kaynak, dirençsiz bir çevrim içinde.").arg(c.refdes), c);
        };
        switch (def->spice) {
        case PartDef::Resistor:
        case PartDef::Switch:
        case PartDef::Diode:
        case PartDef::Zener: dc.join(a, b); break;
        case PartDef::VDc:
        case PartDef::VSin:
        case PartDef::VPulse:
        case PartDef::Generator:
        case PartDef::Mains:
        case PartDef::Ammeter:
        case PartDef::Inductor:
            dc.join(a, b);
            if (!loops.join(a, b)) {
                const bool source = def->spice != PartDef::Ammeter && def->spice != PartDef::Inductor;
                out << at(Finding::Error,
                          source ? QStringLiteral("%1 kısa devre: ideal kaynak, dirençsiz bir çevrim içinde.").arg(c.refdes)
                                 : QStringLiteral("%1 dirençsiz bir çevrim oluşturuyor (ideal kaynak, bobin veya ampermetre ile paralel).").arg(c.refdes), c);
            }
            break;
        case PartDef::Bjt:
            dc.join(a, b);
            dc.join(b, map.netOf(c.id, 2));
            break;
        case PartDef::Mosfet:
        case PartDef::PowerMosfet: dc.join(a, pin(2)); break;
        case PartDef::Lamp:
        case PartDef::Thermistor:
        case PartDef::Photoresistor:
        case PartDef::Battery:
        case PartDef::Photodiode:
        case PartDef::TimedSwitch:
        case PartDef::VoltageSwitch: dc.join(a, b); break;
        case PartDef::Potentiometer:
        case PartDef::Bridge:
        case PartDef::Jfet: joinAll(); break;
        case PartDef::Transformer:
        case PartDef::TappedTransformer:
            dc.join(a, b);
            for (int i = 3; i < def->pins.size(); ++i) dc.join(pin(2), pin(i));
            break;
        case PartDef::Vcvs: ideal(a, b); break;
        case PartDef::Cccs: ideal(pin(2), pin(3)); break;
        case PartDef::Ccvs:
            ideal(a, b);
            ideal(pin(2), pin(3));
            break;
        case PartDef::Rail: {
            const double volts = c.number(QStringLiteral("gerilim"));
            if (rails.contains(a)) {
                if (rails[a] != volts) out << at(Finding::Error, QStringLiteral("%1: aynı nete farklı gerilimde iki besleme hattı bağlı.").arg(c.refdes), c);
                break;
            }
            rails.insert(a, volts);
            if (ground >= 0) ideal(a, ground);
            break;
        }
        case PartDef::IdealOpamp:
            if (ground >= 0) ideal(pin(2), ground);
            break;
        case PartDef::Block:
            if (type == u"OPAMP" || type == u"KARSILASTIRICI") {
                dc.join(a, b);
                dc.join(pin(2), pin(3));
                dc.join(pin(4), pin(3));
                if (map.nets[pin(2)].pins.size() == 1 || (map.nets[pin(3)].pins.size() == 1 && !map.nets[pin(3)].ground))
                    out << at(Finding::Error, QStringLiteral("%1 beslemesiz. V+ ve V− uçlarını bir kaynağa, besleme hattına veya toprağa bağlayın.").arg(c.refdes), c);
            } else if (type == u"OPTOKUPLOR") {
                dc.join(a, b);
                dc.join(pin(2), pin(3));
            } else {
                joinAll();
            }
            break;
        default: break;
        }
    }

    if (!hasDevice) {
        out << general(QStringLiteral("Çözülecek bağlı eleman yok."));
        return out;
    }
    if (needed.value(0, QStringLiteral("-")).isEmpty())
        out << general(sweep ? QStringLiteral("DC tarama için devrede gerilim veya akım kaynağı olmalı.")
                             : QStringLiteral("Frekans analizi için devrede giriş olacak bir kaynak olmalı."));
    else if (needed.contains(QString()))
        out << general(QStringLiteral("Eğri ailesi için taranandan başka bir kaynak daha gerekir."));
    if (ground < 0) {
        out << general(QStringLiteral("Referans toprağı yok. Devreye bir Toprak elemanı bağlayın."));
        return out;
    }

    QSet<int> reported;
    for (int i = 0; i < netCount; ++i) {
        const int island = dc.root(i);
        if (!used[i] || island == dc.root(ground) || reported.contains(island)) continue;
        reported.insert(island);
        out << Finding{Finding::Error,
                       QStringLiteral("%1 netinin toprağa DC yolu yok (yüzen düğüm). Kondansatör ve akım kaynağı DC yolu sayılmaz.").arg(map.nets[i].name),
                       {}, map.nets[i].anchor, true};
    }
    return out;
}

bool RuleCheck::blocksSimulation(const QVector<Finding>& findings)
{
    for (const Finding& f : findings)
        if (f.severity == Finding::Error) return true;
    return false;
}
