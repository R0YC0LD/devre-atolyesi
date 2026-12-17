#include "editor/Session.h"
#include "domain/Units.h"
#include "library/Library.h"
#include "sim/Measurement.h"

#include <QFileInfo>
#include <QLocale>
#include <QRegularExpression>
#include <QUndoCommand>
#include <algorithm>
#include <cmath>

namespace {
constexpr int kDebounceMs = 200;
constexpr double kOpenCircuit = 1e9;
}

class DocumentCommand : public QUndoCommand {
public:
    DocumentCommand(Session* s, const QString& text, const Document& after, const QString& mergeKey)
        : QUndoCommand(text), session_(s), before_(s->doc_), after_(after), key_(mergeKey) {}
    void undo() override { session_->assign(before_); }
    void redo() override { session_->assign(after_); }
    int id() const override { return key_.isEmpty() ? -1 : 1; }
    bool mergeWith(const QUndoCommand* other) override
    {
        const auto* o = static_cast<const DocumentCommand*>(other);
        if (o->key_ != key_) return false;
        after_ = o->after_;
        return true;
    }

private:
    Session* session_;
    Document before_;
    Document after_;
    QString key_;
};

Session::Session()
{
    debounce_.setSingleShot(true);
    debounce_.setInterval(kDebounceMs);
    QObject::connect(&debounce_, &QTimer::timeout, &debounce_, [this] { solve(); });
    assign(Document());
}

void Session::commit(const QString& text, const Document& next, const QString& mergeKey)
{
    undo_.push(new DocumentCommand(this, text, next, mergeKey));
}

void Session::reset(const Document& doc, const QString& file)
{
    stop();
    path = file;
    result_ = {};
    failure_.clear();
    failedNetlist_.clear();
    log_.clear();
    kept_.clear();
    readPoint_ = std::nan("");
    undo_.clear();
    meter = {};
    assign(doc);

    const NetMap& nets = netlist_.nets;
    auto firstPin = [&](int net) { return net >= 0 && !nets.nets[net].pins.isEmpty() ? nets.nets[net].pins.first() : PinRef{}; };
    meter.positive = firstPin(nets.find(QStringLiteral("OUT")));
    meter.negative = firstPin(nets.find(QStringLiteral("GND")));
}

void Session::assign(const Document& doc)
{
    doc_ = doc;
    Netlist next = NetlistBuilder::build(doc_);
    const bool electrical = next.text != netlist_.text;
    netlist_ = next;
    findings_ = RuleCheck::run(doc_, netlist_.nets);
    if (electrical) {
        ++revision_;
        solver_.cancel();
        sweepSolver_.cancel();
        sweepValues_.clear();
        if (live_ && autoRerun) debounce_.start();
    }
    if (meter.mode == MeterSettings::Resistance) measureResistance();
    if (documentChanged) documentChanged();
    if (electrical && simulationChanged) simulationChanged();
}

void Session::run()
{
    live_ = true;
    solve();
}

void Session::stop()
{
    live_ = false;
    debounce_.stop();
    solver_.cancel();
    sweepSolver_.cancel();
    sweepValues_.clear();
    if (simulationChanged) simulationChanged();
}

void Session::solve()
{
    debounce_.stop();
    solver_.cancel();
    failure_.clear();
    failedNetlist_.clear();
    progress_ = 0.0;
    if (RuleCheck::blocksSimulation(findings_)) {
        failedNetlist_ = netlist_.text;
        if (simulationChanged) simulationChanged();
        return;
    }
    solver_.start(
        netlist_, doc_.analysis, revision_,
        [this](double percent) {
            progress_ = percent;
            if (simulationChanged) simulationChanged();
        },
        [this](SimulationResult r) {
            if (r.revision != revision_) return;
            log_ = r.log;
            if (r.ok) {
                result_ = std::move(r);
                const auto& x = result_.axis;
                if (x.isEmpty() || readPoint_ < x.first() || readPoint_ > x.last()) readPoint_ = std::nan("");
            } else {
                failure_ = r.error;
                failedNetlist_ = r.netlist.text;
            }
            if (simulationChanged) simulationChanged();
        });
    if (simulationChanged) simulationChanged();
}

Session::SimState Session::state() const
{
    if (solver_.running() || debounce_.isActive() || sweeping()) return Running;
    if (!failedNetlist_.isEmpty() && failedNetlist_ == netlist_.text) return failure_.isEmpty() ? Blocked : Failed;
    if (!result_.ok) return NoResult;
    return result_.netlist.text == netlist_.text ? Current : Stale;
}

void Session::toggleTrace(const TraceSpec& spec)
{
    Document next = doc_;
    if (!next.traces.removeOne(spec)) next.traces << spec;
    commit(QStringLiteral("Grafik izini değiştir"), next);
}

QVector<Trace> Session::tracesOf(const Document& doc, const Netlist& netlist, const SimulationResult& result)
{
    QVector<Trace> out;
    const AnalysisSettings::Type type = result.ok ? result.analysis.type : AnalysisSettings::OperatingPoint;
    auto add = [&](Trace t, const std::function<QVector<double>(int)>& real, const std::function<Wave()>& wave) {
        if (type == AnalysisSettings::Ac) {
            const Wave w = wave();
            if (w.isEmpty()) {
                t.unit = QStringLiteral("dB");
                t.name += QStringLiteral(" (bu analizde yok)");
                out << t;
                return;
            }
            t.unit = QStringLiteral("dB");
            t.values = Measurement::decibel(w);
            out << t;
            t.unit = QStringLiteral("°");
            t.values = Measurement::phase(w);
            t.name = QStringLiteral("Faz ") + t.name;
            out << t;
        } else if (!result.steps.isEmpty()) {
            const QString name = t.name;
            for (int i = 0; i < result.steps.size(); ++i) {
                t.name = name + QStringLiteral(" · ") + Units::format(result.steps[i], result.netlist.familyUnit, 4);
                t.values = real(i);
                out << t;
            }
        } else {
            if (type != AnalysisSettings::OperatingPoint) t.values = real(0);
            out << t;
        }
    };
    QSet<int> shownNets;
    auto voltage = [&](const TraceSpec& spec, bool probe) {
        const int net = netlist.nets.netOf(spec.componentId, spec.pin);
        if (net < 0 || shownNets.contains(net)) return;
        shownNets.insert(net);
        Trace t;
        t.spec = spec;
        t.fromProbe = probe;
        t.unit = QStringLiteral("V");
        t.name = QStringLiteral("V(%1)").arg(netlist.nets.nets[net].name);
        const int solved = result.netlist.nets.netOf(spec.componentId, spec.pin);
        add(t, [&](int step) { return result.voltage(solved, step); }, [&] { return result.voltageWave(solved); });
    };
    for (const Component& c : doc.components)
        if (c.libraryId == u"probe" && !netlist.nets.nets[netlist.nets.netOf(c.id, 0)].pins.isEmpty())
            voltage({TraceSpec::Voltage, c.id, 0}, true);
    for (const TraceSpec& spec : doc.traces) {
        if (spec.kind == TraceSpec::Voltage) {
            voltage(spec, false);
            continue;
        }
        if (spec.kind == TraceSpec::Difference) {
            const int plus = netlist.nets.netOf(spec.componentId, spec.pin), minus = netlist.nets.netOf(spec.otherId, spec.otherPin);
            if (plus < 0 || minus < 0) continue;
            Trace t;
            t.spec = spec;
            t.unit = QStringLiteral("V");
            t.name = QStringLiteral("V(%1) − V(%2)").arg(netlist.nets.nets[plus].name, netlist.nets.nets[minus].name);
            const NetMap& solved = result.netlist.nets;
            const int a = solved.netOf(spec.componentId, spec.pin), b = solved.netOf(spec.otherId, spec.otherPin);
            add(t, [&](int step) { return Measurement::difference(result.voltage(a, step), result.voltage(b, step)); },
                [&] {
                    Wave w = result.voltageWave(a);
                    const Wave other = result.voltageWave(b);
                    if (w.size() != other.size()) return Wave();
                    for (qsizetype i = 0; i < w.size(); ++i) w[i] -= other[i];
                    return w;
                });
            continue;
        }
        const auto names = netlist.currents.value(spec.componentId);
        if (spec.pin >= names.size()) continue;
        Trace t;
        t.spec = spec;
        t.unit = QStringLiteral("A");
        t.name = names[spec.pin].label;
        add(t, [&](int step) { return result.current(spec.componentId, spec.pin, step); },
            [&] { return result.currentWave(spec.componentId, spec.pin); });
    }
    if (type == AnalysisSettings::DcSweep && doc.analysis.loadLine && result.netlist.axisUnit == u"V") {
        Trace t;
        t.calculated = true;
        t.unit = QStringLiteral("A");
        t.name = QStringLiteral("Yük doğrusu");
        for (double x : result.axis) {
            if (x > doc.analysis.loadVoltage) break;
            t.values << (doc.analysis.loadVoltage - x) / doc.analysis.loadResistance;
        }
        out << t;
    }
    return out;
}

QVector<Trace> Session::traces() const
{
    QVector<Trace> out = tracesOf(doc_, netlist_, result_);
    if (result_.ok && result_.steps.isEmpty() && result_.analysis.type == keptType_) out += kept_;
    return out;
}

void Session::keepTraces(const QString& tag)
{
    if (!result_.ok || result_.axis.isEmpty() || !result_.steps.isEmpty()) return;
    if (keptType_ != result_.analysis.type) kept_.clear();
    keptType_ = result_.analysis.type;
    const auto now = tracesOf(doc_, result_.netlist, result_);
    for (Trace t : now) {
        if (t.values.isEmpty() || t.calculated) continue;
        t.name += QStringLiteral(" · ") + tag;
        t.kept = true;
        t.axis = result_.axis;
        kept_ << t;
    }
    if (simulationChanged) simulationChanged();
}

void Session::clearKept()
{
    kept_.clear();
    if (simulationChanged) simulationChanged();
}

QString Session::startSweep(const QString& componentId, const QString& key, const QVector<double>& values)
{
    if (doc_.analysis.type == AnalysisSettings::OperatingPoint)
        return QStringLiteral("Çalışma noktasının grafiği yoktur. Önce geçici rejim, frekans analizi veya DC taramayı seçin.");
    if (doc_.analysis.type == AnalysisSettings::DcSweep && doc_.analysis.family)
        return QStringLiteral("Eğri ailesi açıkken değer taranamaz. Çözücü bölümünde ikinci kaynağı kapatın.");
    if (RuleCheck::blocksSimulation(findings_)) return QStringLiteral("Devrede hata var. Mesajlar bölümündeki hataları giderin.");
    if (tracesOf(doc_, netlist_, result_).isEmpty()) return QStringLiteral("Grafikte iz yok. Önce bir prob koyun veya bir tele çift tıklayın.");
    kept_.clear();
    keptType_ = doc_.analysis.type;
    sweepId_ = componentId;
    sweepKey_ = key;
    sweepValues_ = values;
    sweepIndex_ = 0;
    if (state() != Current) run();
    sweepNext();
    return {};
}

void Session::sweepNext()
{
    Document d = doc_;
    Component* c = d.find(sweepId_);
    const PartDef* def = c ? Library::part(c->libraryId) : nullptr;
    const PropertyDef* prop = def ? def->prop(sweepKey_) : nullptr;
    if (!prop) return endSweep(QStringLiteral("Taranan eleman devreden silindi."));
    const double value = sweepValues_[sweepIndex_];
    const QString tag = QStringLiteral("%1 = %2").arg(c->refdes, Units::format(value, prop->unit, 4));
    c->props[sweepKey_] = PropertyValue::num(value);
    const Netlist n = NetlistBuilder::build(d);
    for (const Finding& f : RuleCheck::run(d, n.nets))
        if (f.severity == Finding::Error) return endSweep(tag + QStringLiteral(" için: ") + f.message);
    sweepSolver_.start(n, d.analysis, 0, {}, [this, d, tag](SimulationResult r) {
        if (!r.ok) return endSweep(tag + QStringLiteral(" için çözülemedi. ") + r.error);
        for (Trace t : tracesOf(d, r.netlist, r)) {
            if (t.values.isEmpty() || t.calculated) continue;
            t.name += QStringLiteral(" · ") + tag;
            t.kept = true;
            t.axis = r.axis;
            kept_ << t;
        }
        if (++sweepIndex_ >= sweepValues_.size()) return endSweep({});
        sweepNext();
    });
    if (simulationChanged) simulationChanged();
}

void Session::endSweep(const QString& error)
{
    // Taranan değerden etkilenmeyen iz (örneğin giriş gerilimi) her değer için tekrar çizilmez.
    const int runs = sweepIndex_, perRun = runs ? int(kept_.size()) / runs : 0;
    if (error.isEmpty() && runs > 1) {
        QVector<Trace> useful;
        QVector<bool> moves(perRun, false);
        for (int i = 0; i < perRun; ++i) {
            const Trace& first = kept_[i];
            const auto [low, high] = std::minmax_element(first.values.begin(), first.values.end());
            const double tolerance = qMax((*high - *low) * 2e-3, 1e-12);
            for (int r = 1; r < runs && !moves[i]; ++r)
                for (int k = 0; k <= 100 && !moves[i]; ++k) {
                    const double x = first.axis.first() + (first.axis.last() - first.axis.first()) * k / 100;
                    const Trace& other = kept_[r * perRun + i];
                    moves[i] = std::fabs(Measurement::valueAt(first.axis, first.values, x) - Measurement::valueAt(other.axis, other.values, x)) > tolerance;
                }
        }
        for (int i = 0; i < kept_.size(); ++i)
            if (moves[i % perRun]) useful << kept_[i];
        kept_ = useful;
    }
    sweepValues_.clear();
    sweepSolver_.cancel();
    if (simulationChanged) simulationChanged();
    if (sweepFinished) sweepFinished(error);
}

QString Session::sweepText() const
{
    return QStringLiteral("Değer taranıyor, %1 / %2").arg(sweepIndex_ + 1).arg(sweepValues_.size());
}

double Session::readPoint() const
{
    if (!result_.ok || result_.axis.isEmpty()) return 0.0;
    if (!std::isnan(readPoint_)) return readPoint_;
    return result_.analysis.type == AnalysisSettings::Ac ? result_.axis.first() : result_.axis.last();
}

QString Session::readPointText() const
{
    const Netlist& n = result_.netlist;
    QString text = QStringLiteral("%1 = %2").arg(n.axisUnit == u"s" ? QStringLiteral("t") : n.axisName, Units::format(readPoint(), n.axisUnit, 4));
    if (!result_.steps.isEmpty()) text += QStringLiteral(", %1 = %2").arg(n.familyName, Units::format(result_.steps.first(), n.familyUnit, 4));
    return text;
}

void Session::setReadPoint(double x)
{
    readPoint_ = x;
    if (simulationChanged) simulationChanged();
}

double Session::valueNow(const QVector<double>& v) const
{
    if (v.isEmpty()) return std::nan("");
    return result_.axis.isEmpty() ? v.first() : Measurement::valueAt(result_.axis, v, readPoint());
}

QString Session::netReading(int net) const
{
    if (!result_.ok || net < 0 || net >= netlist_.nets.nets.size()) return {};
    const Net& n = netlist_.nets.nets[net];
    if (n.ground || n.pins.isEmpty()) return {};
    const PinRef pin = n.pins.first();
    const double v = valueNow(result_.voltage(result_.netlist.nets.netOf(pin.componentId, pin.pin)));
    return std::isfinite(v) ? Units::formatReading(v, QStringLiteral("V")) : QString();
}

QString Session::componentReading(const Component& c) const
{
    const PartDef* def = Library::part(c.libraryId);
    if (!def || !result_.ok) return {};
    if (def->spice == PartDef::Voltmeter) {
        const NetMap& nets = result_.netlist.nets;
        const double v = valueNow(result_.voltageBetween(nets.netOf(c.id, 0), nets.netOf(c.id, 1)));
        return std::isfinite(v) ? Units::formatReading(v, QStringLiteral("V")) : QString();
    }
    const double i = valueNow(result_.current(c.id));
    return std::isfinite(i) ? Units::formatReading(i, QStringLiteral("A")) : QString();
}

QString Session::workingPoint(const Component& c) const
{
    const PartDef* def = Library::part(c.libraryId);
    if (!def || !result_.ok || result_.analysis.type == AnalysisSettings::Ac) return {};
    auto volts = [&](int pin) { return valueNow(result_.voltage(result_.netlist.nets.netOf(c.id, pin))); };
    auto amps = [&](const char* name) {
        const auto list = result_.netlist.currents.value(c.id);
        for (int i = 0; i < list.size(); ++i)
            if (list[i].label.startsWith(QLatin1String(name))) return valueNow(result_.current(c.id, i));
        return std::nan("");
    };
    auto v = [](double x) { return Units::formatReading(x, QStringLiteral("V")); };
    auto a = [](double x) { return Units::formatReading(x, QStringLiteral("A")); };
    constexpr double kConducts = 1e-6;

    const bool diode = def->spice == PartDef::Diode || def->spice == PartDef::Zener;
    if (diode) {
        const double vd = volts(0) - volts(1), id = amps("I(");
        if (!std::isfinite(vd) || !std::isfinite(id)) return {};
        const bool breakdown = def->spice == PartDef::Zener && vd < 0 && id < -kConducts;
        return QStringLiteral("%1\nVD = %2, ID = %3")
            .arg(breakdown ? QStringLiteral("Kırılma bölgesinde (gerilim sabitliyor)") : id > kConducts ? QStringLiteral("İletimde") : QStringLiteral("Kesimde"), v(vd), a(id));
    }
    const double v0 = volts(0), v1 = volts(1), v2 = volts(2);
    if (def->pins.size() != 3 || !std::isfinite(v0 + v1 + v2)) return {};
    const bool pType = def->id == u"pnp" || def->id == u"darlp" || def->id == u"pmos" || def->id == u"pguc" || def->id == u"pjf";
    const double sign = pType ? -1 : 1;
    const bool darlington = def->id.startsWith(u"darl");
    if (def->spice == PartDef::Bjt || darlington) {
        const double vbe = v1 - v2, vce = v0 - v2, ic = amps("IC("), ib = amps("IB(");
        const double on = darlington ? 0.9 : 0.45;
        QString region;
        if (sign * vbe < on) region = sign * (v1 - v0) > on ? QStringLiteral("Ters aktif bölge") : QStringLiteral("Kesim");
        // Baz kollektör eklemi iletime geçtiğinde akım kazancı düşer.
        else region = sign * (v1 - v0) > (darlington ? 0.0 : 0.4) ? QStringLiteral("Doyma") : QStringLiteral("Aktif bölge");
        QString text = QStringLiteral("%1\nVBE = %2, VCE = %3").arg(region, v(vbe), v(vce));
        if (std::isfinite(ic)) text += QStringLiteral("\nIC = ") + a(ic);
        if (std::isfinite(ib)) text += QStringLiteral(", IB = ") + a(ib);
        if (region == u"Aktif bölge" && std::isfinite(ic) && std::isfinite(ib) && std::fabs(ib) > 1e-12)
            text += QStringLiteral("\nIC / IB = %1").arg(QLocale(QLocale::Turkish).toString(ic / ib, 'f', 0));
        return text;
    }
    if (def->spice != PartDef::Mosfet && def->spice != PartDef::PowerMosfet && def->spice != PartDef::Jfet) return {};
    const double vgs = v1 - v2, vds = v0 - v2, id = amps("ID(");
    QString text;
    const auto model = Library::findModel(doc_, c.text(QStringLiteral("model")));
    static const QRegularExpression threshold(QStringLiteral("\\bVTO\\s*=\\s*([-+0-9.eE]+)"), QRegularExpression::CaseInsensitiveOption);
    if (const auto m = threshold.match(model ? model->text : QString()); m.hasMatch()) {
        // SPICE'ta JFET eşiği her iki kanal türünde de N kanal işaretiyle yazılır.
        const double vt = m.captured(1).toDouble(), drive = def->spice == PartDef::Jfet ? sign * vgs - vt : sign * (vgs - vt);
        text = drive <= 0 ? QStringLiteral("Kesim") : sign * vds < drive ? QStringLiteral("Doğrusal (triyot) bölge") : QStringLiteral("Doyma (sabit akım) bölgesi");
        text += QStringLiteral("\nVGS = %1, eşik = %2\nVDS = %3").arg(v(vgs), v(def->spice == PartDef::Jfet ? sign * vt : vt), v(vds));
    } else {
        text = QStringLiteral("VGS = %1, VDS = %2").arg(v(vgs), v(vds));
    }
    if (std::isfinite(id)) text += QStringLiteral(", ID = ") + a(id);
    return text;
}

Session::MeterReading Session::meterReading() const
{
    MeterReading out;
    out.text = QStringLiteral("- - - -");
    if (meter.mode == MeterSettings::Resistance) return ohmKey_.isEmpty() ? out : ohmReading_;
    if (!result_.ok) {
        out.detail = QStringLiteral("Çözüm yok");
        return out;
    }

    const bool isVoltage = meter.mode == MeterSettings::DcVoltage || meter.mode == MeterSettings::AcVoltage;
    const bool isAc = meter.mode == MeterSettings::AcVoltage || meter.mode == MeterSettings::AcCurrent;
    QVector<double> v;
    if (isVoltage) {
        const NetMap& nets = result_.netlist.nets;
        v = result_.voltageBetween(nets.netOf(meter.positive.componentId, meter.positive.pin),
                                   nets.netOf(meter.negative.componentId, meter.negative.pin));
        if (v.isEmpty()) {
            out.detail = QStringLiteral("İki ölçüm noktası seçin");
            return out;
        }
    } else {
        v = result_.current(meter.currentComponent, meter.currentTerminal);
        if (v.isEmpty()) {
            out.detail = meter.currentComponent.isEmpty() ? QStringLiteral("Akımı ölçülecek elemanı seçin")
                                                          : QStringLiteral("Bu akım seçili analizde okunamıyor");
            return out;
        }
    }

    const AnalysisSettings::Type type = result_.analysis.type;
    double value;
    if (type == AnalysisSettings::Ac) {
        if (!isAc) {
            out.detail = QStringLiteral("Frekans analizinde AC modunu seçin");
            return out;
        }
        value = valueNow(v);
        out.detail = QStringLiteral("Genlik, ") + readPointText();
    } else if (type == AnalysisSettings::DcSweep) {
        if (isAc) {
            out.detail = QStringLiteral("DC taramada DC modunu seçin");
            return out;
        }
        value = valueNow(v);
        out.detail = readPointText();
    } else if (result_.axis.isEmpty()) {
        if (isAc) {
            out.detail = QStringLiteral("AC okuma için geçici rejim çözümü gerekir");
            return out;
        }
        value = v.first();
        out.detail = QStringLiteral("DC çalışma noktası");
    } else {
        const double from = meter.to > meter.from ? meter.from : 0.0;
        const double to = meter.to > meter.from ? qMin(meter.to, result_.axis.last()) : result_.axis.last();
        value = isAc ? Measurement::rms(result_.axis, v, from, to) : Measurement::mean(result_.axis, v, from, to);
        out.detail = QStringLiteral("%1, %2 ile %3 arası")
                         .arg(isAc ? QStringLiteral("RMS") : QStringLiteral("Ortalama"),
                              Units::format(from, QStringLiteral("s"), 4), Units::format(to, QStringLiteral("s"), 4));
    }
    if (!std::isfinite(value)) {
        out.detail = QStringLiteral("Seçilen aralıkta veri yok");
        return out;
    }
    out.valid = true;
    out.raw = value;
    out.text = Units::formatReading(value, isVoltage ? QStringLiteral("V") : QStringLiteral("A"));
    return out;
}

void Session::measureResistance()
{
    const int a = netlist_.nets.netOf(meter.positive.componentId, meter.positive.pin);
    const int b = netlist_.nets.netOf(meter.negative.componentId, meter.negative.pin);
    auto show = [this](const QString& text, const QString& detail, bool valid, double raw) {
        ohmReading_ = {text, detail, valid, raw};
    };
    const QString note = QStringLiteral("Enerjisiz devre, 1 mA test akımı");
    if (a < 0 || b < 0) {
        ohmSolver_.cancel();
        ohmKey_ = QStringLiteral("-");
        show(QStringLiteral("- - - -"), QStringLiteral("İki ölçüm noktası seçin"), false, 0);
        return;
    }
    if (a == b) {
        ohmSolver_.cancel();
        ohmKey_ = QStringLiteral("0");
        show(QStringLiteral("0,000 Ω"), QStringLiteral("İki uç aynı nette"), true, 0);
        return;
    }
    const Netlist n = NetlistBuilder::buildResistance(doc_, a, b);
    if (n.text == ohmKey_) return;
    ohmKey_ = n.text;
    show(QStringLiteral("- - - -"), QStringLiteral("Hesaplanıyor"), false, 0);
    ohmSolver_.start(n, {}, 0, {}, [this, a, show, note](SimulationResult r) {
        const QVector<double> v = r.voltage(a);
        if (!r.ok || v.isEmpty()) {
            show(QStringLiteral("- - - -"), r.error.isEmpty() ? QStringLiteral("Ölçülemedi") : r.error, false, 0);
        } else {
            const double ohms = v.first() / NetlistBuilder::kTestCurrent;
            if (ohms > kOpenCircuit) show(QStringLiteral("OL"), QStringLiteral("Açık devre (1 GΩ üstü)"), false, 0);
            else show(Units::formatReading(ohms, QStringLiteral("Ω")), note, true, ohms);
        }
        if (simulationChanged) simulationChanged();
    });
}

QString Session::displayName() const
{
    if (!path.isEmpty()) return QFileInfo(path).completeBaseName();
    return doc_.title.isEmpty() ? QStringLiteral("Adsız devre") : doc_.title;
}
