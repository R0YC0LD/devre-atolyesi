// Kütüphane ağacının satırları: genel elemanlar, parça numaralı modeller ve hazır değerli kaynaklar.
#include "domain/Units.h"
#include "library/Library.h"

namespace {

struct Preset {
    const char* spec;
    const char* name;
    const char* value;
    const char* note;
};

// Model türü "D" birden çok elemana uyduğundan diyotlar elle eşlenir.
const Preset kPresets[] = {
    {"diode|model=1N4148", "1N4148", "", ""},
    {"diode|model=1N4001", "1N4001", "", ""},
    {"diode|model=1N4002", "1N4002", "", ""},
    {"diode|model=1N4004", "1N4004", "", ""},
    {"diode|model=1N4007", "1N4007", "", ""},
    {"diode|model=1N5408", "1N5408", "", ""},
    {"diode|model=UF4007", "UF4007", "", ""},
    {"diode|model=1N34A", "1N34A germanyum", "", ""},
    {"schottky|model=1N5817", "1N5817 Schottky", "", ""},
    {"schottky|model=1N5818", "1N5818 Schottky", "", ""},
    {"schottky|model=1N5819", "1N5819 Schottky", "", ""},
    {"schottky|model=1N5822", "1N5822 Schottky", "", ""},
    {"schottky|model=BAT85", "BAT85 Schottky", "", ""},
    {"schottky|model=BAT54", "BAT54 Schottky", "", ""},
    {"kopru|model=1N5408", "Köprü diyot, 3 A", "", ""},

    {"led|model=LED_WP7113ID", "LED kırmızı", "1,9 V", ""},
    {"led|model=LED_WP7113GD", "LED yeşil", "2,0 V", ""},
    {"led|model=LED_WP7113YD", "LED sarı", "1,95 V", ""},
    {"led|model=LED_MAVI", "LED mavi", "3,2 V", ""},
    {"led|model=LED_BEYAZ", "LED beyaz", "3,1 V", ""},
    {"led|model=LED_WP7113F3C", "LED kızılötesi", "1,2 V", ""},

    {"zener|vz=3.3;iz=0.076;rz=10;parca=1N4728A", "1N4728A", "3,3 V", "1 W Zener, test akımı 76 mA"},
    {"zener|vz=3.6;iz=0.069;rz=10;parca=1N4729A", "1N4729A", "3,6 V", "1 W Zener, test akımı 69 mA"},
    {"zener|vz=3.9;iz=0.064;rz=9;parca=1N4730A", "1N4730A", "3,9 V", "1 W Zener, test akımı 64 mA"},
    {"zener|vz=4.3;iz=0.058;rz=9;parca=1N4731A", "1N4731A", "4,3 V", "1 W Zener, test akımı 58 mA"},
    {"zener|vz=4.7;iz=0.053;rz=8;parca=1N4732A", "1N4732A", "4,7 V", "1 W Zener, test akımı 53 mA"},
    {"zener|vz=5.1;iz=0.049;rz=7;parca=1N4733A", "1N4733A", "5,1 V", "1 W Zener, test akımı 49 mA"},
    {"zener|vz=5.6;iz=0.045;rz=5;parca=1N4734A", "1N4734A", "5,6 V", "1 W Zener, test akımı 45 mA"},
    {"zener|vz=6.2;iz=0.041;rz=2;parca=1N4735A", "1N4735A", "6,2 V", "1 W Zener, test akımı 41 mA"},
    {"zener|vz=6.8;iz=0.037;rz=3.5;parca=1N4736A", "1N4736A", "6,8 V", "1 W Zener, test akımı 37 mA"},
    {"zener|vz=7.5;iz=0.034;rz=4;parca=1N4737A", "1N4737A", "7,5 V", "1 W Zener, test akımı 34 mA"},
    {"zener|vz=8.2;iz=0.031;rz=4.5;parca=1N4738A", "1N4738A", "8,2 V", "1 W Zener, test akımı 31 mA"},
    {"zener|vz=9.1;iz=0.028;rz=5;parca=1N4739A", "1N4739A", "9,1 V", "1 W Zener, test akımı 28 mA"},
    {"zener|vz=10;iz=0.025;rz=7;parca=1N4740A", "1N4740A", "10 V", "1 W Zener, test akımı 25 mA"},
    {"zener|vz=11;iz=0.023;rz=8;parca=1N4741A", "1N4741A", "11 V", "1 W Zener, test akımı 23 mA"},
    {"zener|vz=12;iz=0.021;rz=9;parca=1N4742A", "1N4742A", "12 V", "1 W Zener, test akımı 21 mA"},
    {"zener|vz=13;iz=0.019;rz=10;parca=1N4743A", "1N4743A", "13 V", "1 W Zener, test akımı 19 mA"},
    {"zener|vz=15;iz=0.017;rz=14;parca=1N4744A", "1N4744A", "15 V", "1 W Zener, test akımı 17 mA"},
    {"zener|vz=16;iz=0.0155;rz=16;parca=1N4745A", "1N4745A", "16 V", "1 W Zener, test akımı 15,5 mA"},
    {"zener|vz=18;iz=0.014;rz=20;parca=1N4746A", "1N4746A", "18 V", "1 W Zener, test akımı 14 mA"},
    {"zener|vz=20;iz=0.0125;rz=22;parca=1N4747A", "1N4747A", "20 V", "1 W Zener, test akımı 12,5 mA"},
    {"zener|vz=22;iz=0.0115;rz=23;parca=1N4748A", "1N4748A", "22 V", "1 W Zener, test akımı 11,5 mA"},
    {"zener|vz=24;iz=0.0105;rz=25;parca=1N4749A", "1N4749A", "24 V", "1 W Zener, test akımı 10,5 mA"},
    {"zener|vz=27;iz=0.0095;rz=35;parca=1N4750A", "1N4750A", "27 V", "1 W Zener, test akımı 9,5 mA"},
    {"zener|vz=30;iz=0.0085;rz=40;parca=1N4751A", "1N4751A", "30 V", "1 W Zener, test akımı 8,5 mA"},
    {"zener|vz=33;iz=0.0075;rz=45;parca=1N4752A", "1N4752A", "33 V", "1 W Zener, test akımı 7,5 mA"},
    {"zener|vz=3.3;iz=0.005;rz=85;parca=BZX55C3V3", "BZX55C3V3", "3,3 V", "0,5 W Zener, test akımı 5 mA. Dinamik direnç üst sınırdır"},
    {"zener|vz=5.1;iz=0.005;rz=35;parca=BZX55C5V1", "BZX55C5V1", "5,1 V", "0,5 W Zener, test akımı 5 mA. Dinamik direnç üst sınırdır"},
    {"zener|vz=6.2;iz=0.005;rz=10;parca=BZX55C6V2", "BZX55C6V2", "6,2 V", "0,5 W Zener, test akımı 5 mA. Dinamik direnç üst sınırdır"},
    {"zener|vz=9.1;iz=0.005;rz=10;parca=BZX55C9V1", "BZX55C9V1", "9,1 V", "0,5 W Zener, test akımı 5 mA. Dinamik direnç üst sınırdır"},
    {"zener|vz=12;iz=0.005;rz=20;parca=BZX55C12", "BZX55C12", "12 V", "0,5 W Zener, test akımı 5 mA. Dinamik direnç üst sınırdır"},
    {"zener|vz=15;iz=0.005;rz=30;parca=BZX55C15", "BZX55C15", "15 V", "0,5 W Zener, test akımı 5 mA. Dinamik direnç üst sınırdır"},
    {"zener|vz=24;iz=0.005;rz=80;parca=BZX55C24", "BZX55C24", "24 V", "0,5 W Zener, test akımı 5 mA. Dinamik direnç üst sınırdır"},

    {"besleme|gerilim=5", "Besleme +5 V", "", ""},
    {"besleme|gerilim=15", "Besleme +15 V", "", ""},
    {"besleme|gerilim=-12", "Besleme −12 V", "", ""},
    {"besleme|gerilim=-15", "Besleme −15 V", "", ""},
    {"sebeke|etkin=12", "AC kaynak 12 V", "50 Hz", "Trafo sekonderi yerine kullanılabilir. Tepe değer yaklaşık 17 V"},
    {"pil|gerilim=1.5;ic=0.2", "Kalem pil", "1,5 V", ""},
    {"uretec|dalga=kare", "Kare dalga", "1 kHz", ""},
    {"uretec|dalga=ucgen", "Üçgen dalga", "1 kHz", ""},
    {"uretec|dalga=testere", "Testere dişi dalga", "1 kHz", ""},
};

const char* const kOrder[] = {"Pasif elemanlar", "Kaynaklar", "Ölçüm ve bağlantı", "Diyotlar", "Zener diyotlar", "LED ve optik", "Bipolar transistörler",
                              "MOSFET", "JFET", "Opamp ve karşılaştırıcı", "Regülatör ve tümdevre", "Anahtar ve denetimli kaynak"};

const ModelInfo* builtIn(const QString& name)
{
    for (const ModelInfo& m : Library::builtInModels())
        if (m.name == name) return &m;
    return nullptr;
}

QString modelInitial(const PartDef& def)
{
    const PropertyDef* p = def.prop(QStringLiteral("model"));
    return p ? p->initial.text : QString();
}

// Model adı satıra sığmaz, ipucunda gösterilir.
QString shortValue(const PartDef& def)
{
    if (!modelInitial(def).isEmpty()) return {};
    switch (def.spice) {
    case PartDef::VSin: return QStringLiteral("5 V");
    case PartDef::VPulse: return QStringLiteral("0/5 V");
    case PartDef::Generator: return QStringLiteral("1 kHz");
    case PartDef::Mains: return QStringLiteral("230 V");
    case PartDef::ISin: return QStringLiteral("1 mA");
    case PartDef::Potentiometer: return QStringLiteral("10 kΩ");
    case PartDef::Lamp: return QStringLiteral("12 V");
    case PartDef::TimedSwitch:
    case PartDef::VoltageSwitch:
    case PartDef::IdealOpamp: return {};
    default: return Library::defaultValueLabel(def);
    }
}

LibraryItem modelItem(const PartDef& def, const QString& spec, const QString& name, const ModelInfo& m)
{
    QString kind;
    if (m.type == u"NPN" || m.type.endsWith(QStringLiteral("_NPN"))) kind = QStringLiteral("NPN");
    else if (m.type == u"PNP" || m.type.endsWith(QStringLiteral("_PNP"))) kind = QStringLiteral("PNP");
    else if (m.type == u"VDMOSN" || m.type == u"NJF") kind = QStringLiteral("N kanal");
    else if (m.type == u"VDMOSP" || m.type == u"PJF") kind = QStringLiteral("P kanal");
    return {spec, name, def.category, kind, def.name + u' ' + m.name + u' ' + m.notes, m.notes};
}

QVector<LibraryItem> build()
{
    QVector<LibraryItem> all;
    for (const PartDef& def : Library::parts()) {
        const QString initial = modelInitial(def);
        const ModelInfo* own = initial.isEmpty() ? nullptr : builtIn(initial);
        if (!own || own->genericPart || def.spice == PartDef::Bridge)
            all << LibraryItem{def.id, def.name, def.category, shortValue(def), def.prefix, def.note};
        if (!own || def.modelType == u"D") continue;
        for (const ModelInfo& m : Library::builtInModels())
            if (m.type == def.modelType && !m.genericPart) all << modelItem(def, def.id + QStringLiteral("|model=") + m.name, m.name, m);
    }
    for (const Preset& p : kPresets) {
        const QString spec = QString::fromUtf8(p.spec), name = QString::fromUtf8(p.name);
        const PartDef* def = Library::part(spec);
        const QString model = spec.contains(QStringLiteral("|model=")) ? spec.section(u'=', 1) : QString();
        LibraryItem item{spec, name, def->category, QString::fromUtf8(p.value), def->name, QString::fromUtf8(p.note)};
        if (const ModelInfo* m = builtIn(model)) {
            item.note = m->notes;
            item.keywords += u' ' + m->name + u' ' + m->notes;
        }
        if (item.note.isEmpty()) item.note = def->note;
        all << item;
    }
    QVector<LibraryItem> sorted;
    for (const char* category : kOrder)
        for (const LibraryItem& i : all)
            if (i.category == QString::fromUtf8(category)) sorted << i;
    return sorted;
}

}

const QVector<LibraryItem>& Library::items()
{
    static const QVector<LibraryItem> all = build();
    return all;
}
