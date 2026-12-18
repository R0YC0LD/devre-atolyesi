#include "persist/ProjectFile.h"
#include "domain/Connectivity.h"
#include "domain/Units.h"
#include "domain/WireOps.h"
#include "library/Library.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QSaveFile>
#include <algorithm>
#include <cmath>

namespace {

// AnalysisSettings::Type sırasıyla
constexpr const char* kAnalysisTypes[] = {"op", "tran", "ac", "dc"};

QString k(const char* s) { return QString::fromLatin1(s); }

QJsonArray point(QPoint p) { return {p.x(), p.y()}; }

QPoint toPoint(const QJsonValue& v)
{
    const QJsonArray a = v.toArray();
    return {a.at(0).toInt(), a.at(1).toInt()};
}

QJsonObject without(QJsonObject o, std::initializer_list<const char*> known)
{
    for (const char* key : known) o.remove(k(key));
    return o;
}

QJsonObject componentToJson(const Component& c)
{
    const PartDef* def = Library::part(c.libraryId);
    QJsonObject o = c.unknownFields;
    o[k("id")] = c.id;
    o[k("refdes")] = c.refdes;
    o[k("libraryId")] = c.libraryId;
    o[k("position")] = point(c.pos);
    o[k("rotation")] = c.rotation * 90;
    o[k("mirrored")] = c.mirrored;
    QJsonObject props;
    for (auto it = c.props.cbegin(); it != c.props.cend(); ++it) {
        if (!it->isNumber) {
            props[it.key()] = QJsonObject{{k("text"), it->text}};
            continue;
        }
        const PropertyDef* p = def ? def->prop(it.key()) : nullptr;
        const QString unit = p ? p->unit : QString();
        props[it.key()] = QJsonObject{{k("value"), it->number},
                                      {k("unit"), unit == u"Ω" ? k("ohm") : unit},
                                      {k("display"), Units::format(it->number, unit)}};
    }
    o[k("properties")] = props;
    if (c.refMoved) o[k("refOffset")] = point(c.refOffset);
    if (c.valueMoved) o[k("valueOffset")] = point(c.valueOffset);
    return o;
}

Component componentFromJson(const QJsonObject& o, QStringList* warnings)
{
    Component c;
    c.id = o[k("id")].toString();
    c.refdes = o[k("refdes")].toString();
    c.libraryId = o[k("libraryId")].toString();
    c.pos = toPoint(o[k("position")]);
    c.rotation = ((o[k("rotation")].toInt() / 90) % 4 + 4) % 4;
    c.mirrored = o[k("mirrored")].toBool();
    const QJsonObject props = o[k("properties")].toObject();
    for (auto it = props.begin(); it != props.end(); ++it) {
        const QJsonObject p = it.value().toObject();
        c.props.insert(it.key(), p.contains(k("value")) ? PropertyValue::num(p[k("value")].toDouble())
                                                        : PropertyValue::str(p[k("text")].toString()));
    }
    if (o.contains(k("refOffset"))) {
        c.refMoved = true;
        c.refOffset = toPoint(o[k("refOffset")]);
    }
    if (o.contains(k("valueOffset"))) {
        c.valueMoved = true;
        c.valueOffset = toPoint(o[k("valueOffset")]);
    }
    c.unknownFields = without(o, {"id", "refdes", "libraryId", "position", "rotation", "mirrored", "properties",
                                  "refOffset", "valueOffset"});

    const PartDef* def = Library::part(c.libraryId);
    const QString who = c.refdes.isEmpty() ? c.id : c.refdes;
    if (!def) {
        *warnings << QStringLiteral("%1: \"%2\" türü bilinmiyor. Eleman korunuyor fakat çözüme giremez.").arg(who, c.libraryId);
        return c;
    }
    // 1.2'den önceki dosyalarda dinamik direnç yoktu, 0 eski modeli korur.
    if (def->spice == PartDef::Zener && !c.props.contains(k("rz"))) c.props.insert(k("rz"), PropertyValue::num(0));
    // 1.3'te eklenen parça numarası boş kalabilir; eski dosyalar için uyarı gerekmez.
    if (def->spice == PartDef::Zener && !c.props.contains(k("parca"))) c.props.insert(k("parca"), PropertyValue::str(QString()));
    for (const PropertyDef& p : def->props)
        if (!c.props.contains(p.key)) {
            c.props.insert(p.key, p.initial);
            *warnings << QStringLiteral("%1: \"%2\" alanı dosyada yok, varsayılan değer kullanıldı.").arg(who, p.label);
        }
    for (auto it = c.props.cbegin(); it != c.props.cend(); ++it)
        if (!def->prop(it.key()))
            *warnings << QStringLiteral("%1: \"%2\" parametresi bilinmiyor. Korunuyor fakat kullanılmıyor.").arg(who, it.key());
    return c;
}

bool isLabel(const Component& c) { return c.libraryId == u"netlabel"; }
bool isProbe(const Component& c) { return c.libraryId == u"probe"; }

}

QByteArray ProjectFile::serialize(const Document& doc)
{
    QJsonArray components, labels, probes, wires, junctions, models, traces, used;
    for (const Component& c : doc.components) (isLabel(c) ? labels : isProbe(c) ? probes : components).append(componentToJson(c));
    for (const Wire& w : doc.wires) {
        QJsonArray pts;
        for (const QPoint& p : w.points) pts.append(point(p));
        wires.append(QJsonObject{{k("id"), w.id}, {k("points"), pts}});
    }
    for (const QPoint& p : WireOps::junctions(doc)) junctions.append(point(p));
    for (const UserModel& m : doc.userModels)
        models.append(QJsonObject{{k("name"), m.name}, {k("modelType"), m.type}, {k("text"), m.text},
                                  {k("sourceFile"), m.sourceFile}, {k("sourceUrl"), m.sourceUrl},
                                  {k("license"), m.license}, {k("verifiedOn"), m.verifiedOn}, {k("notes"), m.notes}});
    for (const TraceSpec& t : doc.traces) {
        QJsonObject o{{k("kind"), t.kind == TraceSpec::Voltage ? k("voltage") : t.kind == TraceSpec::Current ? k("current") : k("difference")},
                      {k("component"), t.componentId}, {k("pin"), t.pin}};
        if (t.kind == TraceSpec::Difference) {
            o[k("minusComponent")] = t.otherId;
            o[k("minusPin")] = t.otherPin;
        }
        traces.append(o);
    }

    QJsonObject root = doc.unknownFields;
    root[k("schemaVersion")] = kSchemaVersion;
    root[k("applicationVersion")] = QStringLiteral(APP_VERSION);
    root[k("title")] = doc.title;
    root[k("sheets")] = QJsonArray{QJsonObject{{k("id"), k("sheet1")}, {k("name"), QStringLiteral("Şema 1")}}};
    root[k("components")] = components;
    root[k("wires")] = wires;
    root[k("junctions")] = junctions;
    root[k("netLabels")] = labels;
    root[k("probes")] = probes;
    root[k("traces")] = traces;
    root[k("analysis")] = QJsonObject{
        {k("type"), k(kAnalysisTypes[doc.analysis.type])},
        {k("stopTime"), QJsonObject{{k("value"), doc.analysis.stopTime}, {k("unit"), k("s")}}},
        {k("maxStep"), QJsonObject{{k("value"), doc.analysis.maxStep}, {k("unit"), k("s")}}},
        {k("useInitialConditions"), doc.analysis.useInitialConditions},
        {k("ac"), QJsonObject{{k("source"), doc.analysis.acSource}, {k("start"), doc.analysis.acStart},
                              {k("stop"), doc.analysis.acStop}, {k("pointsPerDecade"), doc.analysis.acPoints}}},
        {k("sweep"), QJsonObject{{k("source"), doc.analysis.sweepSource}, {k("start"), doc.analysis.sweepStart},
                                 {k("stop"), doc.analysis.sweepStop}, {k("step"), doc.analysis.sweepStep}}},
        {k("family"), QJsonObject{{k("enabled"), doc.analysis.family}, {k("source"), doc.analysis.familySource},
                                  {k("start"), doc.analysis.familyStart}, {k("stop"), doc.analysis.familyStop},
                                  {k("step"), doc.analysis.familyStep}}},
        {k("loadLine"), QJsonObject{{k("enabled"), doc.analysis.loadLine}, {k("voltage"), doc.analysis.loadVoltage},
                                    {k("resistance"), doc.analysis.loadResistance}}}};
    root[k("librarySources")] = models;
    root[k("idCounter")] = doc.idCounter;
    if (!doc.lesson.isEmpty())
        root[k("lesson")] = QJsonObject{{k("group"), doc.lesson.group}, {k("topic"), doc.lesson.topic}, {k("purpose"), doc.lesson.purpose},
                                        {k("steps"), QJsonArray::fromStringList(doc.lesson.steps)}};
    return QJsonDocument(root).toJson(QJsonDocument::Indented);
}

std::optional<Document> ProjectFile::deserialize(const QByteArray& json, QString* error, QStringList* warnings)
{
    QJsonParseError parse;
    const QJsonDocument parsed = QJsonDocument::fromJson(json, &parse);
    if (!parsed.isObject()) {
        *error = QStringLiteral("Dosya geçerli bir proje değil (JSON hatası, konum %1).").arg(parse.offset);
        return std::nullopt;
    }
    const QJsonObject root = parsed.object();
    const int version = root[k("schemaVersion")].toInt(0);
    if (version < 1) {
        *error = QStringLiteral("Dosyada şema sürümü bilgisi yok. Bu bir Devre Atölyesi projesi olmayabilir.");
        return std::nullopt;
    }
    if (version > kSchemaVersion) {
        *error = QStringLiteral("Dosya daha yeni bir sürümle kaydedilmiş (şema %1). Bu sürüm en çok şema %2 açabilir.")
                     .arg(version).arg(kSchemaVersion);
        return std::nullopt;
    }

    Document doc;
    doc.title = root[k("title")].toString();
    doc.idCounter = root[k("idCounter")].toInt();
    for (const char* list : {"components", "netLabels", "probes"})
        for (const QJsonValue& v : root[k(list)].toArray()) doc.components << componentFromJson(v.toObject(), warnings);
    for (const QJsonValue& v : root[k("wires")].toArray()) {
        Wire w;
        w.id = v.toObject()[k("id")].toString();
        for (const QJsonValue& p : v.toObject()[k("points")].toArray()) w.points << toPoint(p);
        if (w.points.size() >= 2) doc.wires << w;
        else *warnings << QStringLiteral("%1 teli en az iki nokta içermediği için atlandı.").arg(w.id);
    }

    QSet<QString> ids;
    auto claim = [&](QString& id, QLatin1Char kind) {
        bool numeric = false;
        doc.idCounter = qMax(doc.idCounter, id.mid(1).toInt(&numeric));
        if (id.isEmpty() || ids.contains(id)) id = doc.nextId(kind);
        ids.insert(id);
    };
    for (Component& c : doc.components) claim(c.id, QLatin1Char('c'));
    for (Wire& w : doc.wires) claim(w.id, QLatin1Char('w'));

    for (const QJsonValue& v : root[k("librarySources")].toArray()) {
        const QJsonObject o = v.toObject();
        doc.userModels << UserModel{o[k("name")].toString(), o[k("modelType")].toString(), o[k("text")].toString(),
                                    o[k("sourceFile")].toString(), o[k("sourceUrl")].toString(),
                                    o[k("license")].toString(), o[k("verifiedOn")].toString(), o[k("notes")].toString()};
    }
    for (const QJsonValue& v : root[k("traces")].toArray()) {
        const QJsonObject o = v.toObject();
        const QString kind = o[k("kind")].toString();
        const TraceSpec t{kind == u"current" ? TraceSpec::Current : kind == u"difference" ? TraceSpec::Difference : TraceSpec::Voltage,
                          o[k("component")].toString(), o[k("pin")].toInt(), o[k("minusComponent")].toString(), o[k("minusPin")].toInt()};
        if (doc.find(t.componentId) && (t.kind != TraceSpec::Difference || doc.find(t.otherId))) doc.traces << t;
    }
    const QJsonObject an = root[k("analysis")].toObject();
    const QString type = an[k("type")].toString(k("op"));
    const int known = int(std::find_if(std::begin(kAnalysisTypes), std::end(kAnalysisTypes), [&](const char* t) { return type == QLatin1String(t); }) - std::begin(kAnalysisTypes));
    if (known < int(std::size(kAnalysisTypes))) doc.analysis.type = AnalysisSettings::Type(known);
    else *warnings << QStringLiteral("Bilinmeyen analiz türü \"%1\", çalışma noktası seçildi.").arg(type);
    const double stop = an[k("stopTime")].toObject()[k("value")].toDouble();
    const double step = an[k("maxStep")].toObject()[k("value")].toDouble();
    if (stop > 0) doc.analysis.stopTime = stop;
    if (step > 0) doc.analysis.maxStep = step;
    doc.analysis.useInitialConditions = an[k("useInitialConditions")].toBool();

    // Çözücüyü kilitleyecek veya boş çıktı verecek aralıklar yerine varsayılan değerler kalır.
    AnalysisSettings& a = doc.analysis;
    const QJsonObject ac = an[k("ac")].toObject(), sweep = an[k("sweep")].toObject(), family = an[k("family")].toObject(), load = an[k("loadLine")].toObject();
    auto num = [](const QJsonObject& o, const char* name) { return o[k(name)].toDouble(); };
    a.acSource = ac[k("source")].toString();
    if (num(ac, "start") > 0 && num(ac, "stop") > num(ac, "start")) {
        a.acStart = num(ac, "start");
        a.acStop = num(ac, "stop");
    }
    if (num(ac, "pointsPerDecade") >= 1) a.acPoints = qMin(1000.0, std::floor(num(ac, "pointsPerDecade")));
    auto range = [&](const QJsonObject& o, double& start, double& stop, double& step, int most) {
        const double from = num(o, "start"), to = num(o, "stop"), by = num(o, "step");
        if (!(to > from && by > 0 && (to - from) / by <= most)) return;
        start = from;
        stop = to;
        step = by;
    };
    a.sweepSource = sweep[k("source")].toString();
    range(sweep, a.sweepStart, a.sweepStop, a.sweepStep, AnalysisSettings::kMostPoints);
    a.family = family[k("enabled")].toBool();
    a.familySource = family[k("source")].toString();
    range(family, a.familyStart, a.familyStop, a.familyStep, AnalysisSettings::kMostCurves - 1);
    a.loadLine = load[k("enabled")].toBool();
    if (load.contains(k("voltage"))) a.loadVoltage = num(load, "voltage");
    if (num(load, "resistance") > 0) a.loadResistance = num(load, "resistance");

    const QJsonObject lesson = root[k("lesson")].toObject();
    doc.lesson.group = lesson[k("group")].toString();
    doc.lesson.topic = lesson[k("topic")].toString();
    doc.lesson.purpose = lesson[k("purpose")].toString();
    for (const QJsonValue& v : lesson[k("steps")].toArray()) doc.lesson.steps << v.toString();

    doc.unknownFields = without(root, {"schemaVersion", "applicationVersion", "title", "sheets", "components", "wires",
                                       "junctions", "netLabels", "probes", "traces", "analysis", "librarySources",
                                       "idCounter", "lesson"});
    WireOps::normalize(doc);
    return doc;
}

bool ProjectFile::save(const Document& doc, const QString& path, QString* error)
{
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly) || file.write(serialize(doc)) < 0 || !file.commit()) {
        *error = QStringLiteral("Dosya kaydedilemedi: %1").arg(file.errorString());
        return false;
    }
    return true;
}

std::optional<Document> ProjectFile::load(const QString& path, QString* error, QStringList* warnings)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        *error = QStringLiteral("Dosya açılamadı: %1").arg(file.errorString());
        return std::nullopt;
    }
    return deserialize(file.readAll(), error, warnings);
}
