#include "sim/Solver.h"
#include "sim/Measurement.h"

#include <QCoreApplication>
#include <QDir>
#include <QRegularExpression>
#include <algorithm>
#include <cmath>
#include <cstring>

namespace {

constexpr int kSpiceTime = 1, kSpiceFrequency = 2;

// Sayıyla adlandırılmış düğümler frekans analizinde "V(2)" olarak gelir.
QString nodeName(const QByteArray& raw)
{
    QString s = QString::fromUtf8(raw).toLower();
    if (s.startsWith(u"v(") && s.endsWith(u')')) s = s.mid(2, s.size() - 3);
    return s;
}

}

QVector<double> SimulationResult::curve(const QVector<double>& all, int step) const
{
    return steps.isEmpty() ? all : all.mid(step * axis.size(), axis.size());
}

QVector<double> SimulationResult::voltage(int net, int step) const
{
    if (analysis.type == AnalysisSettings::Ac) return Measurement::magnitude(voltageWave(net));
    if (!ok || net < 0 || net >= netlist.nets.nets.size()) return {};
    const Net& n = netlist.nets.nets[net];
    if (n.ground) return QVector<double>(qMax<qsizetype>(1, axis.size()), 0.0);
    return curve(vectors.value(n.spiceName), step);
}

QVector<double> SimulationResult::voltageBetween(int positive, int negative) const
{
    if (analysis.type != AnalysisSettings::Ac) return Measurement::difference(voltage(positive), voltage(negative));
    Wave a = voltageWave(positive);
    const Wave b = voltageWave(negative);
    if (a.size() != b.size()) return {};
    for (qsizetype i = 0; i < a.size(); ++i) a[i] -= b[i];
    return Measurement::magnitude(a);
}

QVector<double> SimulationResult::current(const QString& componentId, int terminal, int step) const
{
    if (analysis.type == AnalysisSettings::Ac) return Measurement::magnitude(currentWave(componentId, terminal));
    const auto list = netlist.currents.value(componentId);
    return terminal >= 0 && terminal < list.size() ? curve(vectors.value(list[terminal].vector), step) : QVector<double>();
}

Wave SimulationResult::voltageWave(int net) const
{
    if (!ok || net < 0 || net >= netlist.nets.nets.size()) return {};
    const Net& n = netlist.nets.nets[net];
    return n.ground ? Wave(axis.size()) : waves.value(n.spiceName);
}

Wave SimulationResult::currentWave(const QString& componentId, int terminal) const
{
    const auto list = netlist.currents.value(componentId);
    if (terminal < 0 || terminal >= list.size()) return {};
    const CurrentVector& v = list[terminal];
    if (v.from < 0) return waves.value(v.vector);
    Wave a = voltageWave(v.from);
    const Wave b = voltageWave(v.to);
    if (a.size() != axis.size() || b.size() != axis.size()) return {};
    for (qsizetype i = 0; i < a.size(); ++i)
        a[i] = (a[i] - b[i]) * std::complex<double>(v.conductance, 2 * std::acos(-1.0) * axis[i] * v.capacitance);
    return a;
}

Solver::~Solver() { cancel(); }

QString Solver::executablePath()
{
    return QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("cozucu.exe"));
}

void Solver::cancel()
{
    if (!process_) return;
    QProcess* old = process_;
    process_ = nullptr;
    old->disconnect();
    if (old->state() == QProcess::NotRunning) {
        old->deleteLater();
        return;
    }
    QObject::connect(old, &QProcess::finished, old, &QObject::deleteLater);
    old->kill();
}

void Solver::start(const Netlist& netlist, const AnalysisSettings& analysis, int revision, Progress progress, Finished finished)
{
    cancel();
    buffer_.clear();
    success_ = ended_ = false;
    result_ = {};
    result_.netlist = netlist;
    result_.analysis = analysis;
    result_.revision = revision;
    result_.runId = ++runCounter_;
    progress_ = std::move(progress);
    finished_ = std::move(finished);

    process_ = new QProcess;
    process_->setWorkingDirectory(QCoreApplication::applicationDirPath());
    QObject::connect(process_, &QProcess::readyReadStandardOutput, process_, [this] { read(); });
    QObject::connect(process_, &QProcess::errorOccurred, process_, [this](QProcess::ProcessError e) {
        if (e == QProcess::FailedToStart)
            finish(QStringLiteral("Çözücü başlatılamadı (cozucu.exe bulunamadı veya engellendi)."));
    });
    QObject::connect(process_, &QProcess::finished, process_, [this](int, QProcess::ExitStatus status) {
        read();
        const bool crashed = status == QProcess::CrashExit || !ended_;
        finish(crashed ? QStringLiteral("Çözücü beklenmedik biçimde sonlandı. Devrenin çözümü olmayabilir.") : QString());
    });
    // Başlatma hatası start() içinde bildirilebilir; o durumda process_ boşalır.
    QProcess* p = process_;
    p->start(executablePath(), QStringList());
    if (process_ != p) return;
    p->write(netlist.text.toUtf8());
    p->closeWriteChannel();
}

void Solver::read()
{
    buffer_ += process_->readAllStandardOutput();
    qsizetype pos = 0;
    while (true) {
        const qsizetype eol = buffer_.indexOf('\n', pos);
        if (eol < 0) break;
        const QByteArray line = buffer_.mid(pos, eol - pos);
        if (line.startsWith("VEC ") || line.startsWith("CVC ")) {
            const bool complex = line.startsWith('C');
            const QList<QByteArray> f = line.mid(4).split('\t');
            const qsizetype count = f.value(2).toLongLong();
            const qsizetype bytes = count * qsizetype(complex ? sizeof(std::complex<double>) : sizeof(double));
            if (buffer_.size() < eol + 1 + bytes) break;
            const QString name = nodeName(f[0]);
            const int type = f.value(1).toInt();
            if (complex) {
                Wave values(count);
                std::memcpy(static_cast<void*>(values.data()), buffer_.constData() + eol + 1, size_t(bytes));
                if (type == kSpiceFrequency) {
                    result_.axis.resize(count);
                    std::transform(values.begin(), values.end(), result_.axis.begin(), [](const std::complex<double>& z) { return z.real(); });
                } else {
                    result_.waves.insert(name, values);
                }
            } else {
                QVector<double> values(count);
                std::memcpy(values.data(), buffer_.constData() + eol + 1, size_t(bytes));
                if (type == kSpiceTime || name.endsWith(u"-sweep")) result_.axis = values;
                else result_.vectors.insert(name, values);
            }
            pos = eol + 1 + bytes;
            continue;
        }
        if (line.startsWith("PRG ")) {
            if (progress_) progress_(line.mid(4).toDouble());
        } else if (line.startsWith("LOG ")) {
            static const QRegularExpression channel(QStringLiteral("^std(out|err) "));
            result_.log << QString::fromUtf8(line.mid(4)).remove(channel);
        } else if (line.startsWith("SON ")) {
            ended_ = true;
            success_ = line.mid(4).trimmed() == "0";
        }
        pos = eol + 1;
    }
    buffer_.remove(0, pos);
}

void Solver::finish(const QString& failure)
{
    if (!process_) return;
    process_->disconnect();
    process_->deleteLater();
    process_ = nullptr;

    // ngspice başarısız çözümde de 0 dönebiliyor; günlükteki iptal satırı esas alınır.
    const bool aborted = result_.log.join(QLatin1Char('\n')).contains(QStringLiteral("simulation(s) aborted"));
    if (!failure.isEmpty())
        result_.error = failure;
    else if (!success_ || aborted || (result_.vectors.isEmpty() && result_.waves.isEmpty()))
        result_.error = SolverMessages::explain(result_.log, result_.netlist);
    result_.ok = result_.error.isEmpty();
    if (!result_.ok) {
        result_.vectors.clear();
        result_.waves.clear();
        result_.axis.clear();
    }
    if (result_.ok && result_.analysis.type == AnalysisSettings::DcSweep && result_.analysis.family) {
        // ngspice eğrileri art arda verir; tarama başa döndüğünde yeni eğri başlar.
        const auto& x = result_.axis;
        const qsizetype n = std::adjacent_find(x.begin(), x.end(), std::greater<double>()) - x.begin() + 1;
        const qsizetype length = qMin(n, x.size());
        for (qsizetype i = 0; i < x.size() / length; ++i) result_.steps << result_.analysis.familyStart + i * result_.analysis.familyStep;
        result_.axis.resize(length);
    }
    result_.finishedAt = QDateTime::currentDateTime();
    const Finished done = finished_;
    if (done) done(result_);
}

QString SolverMessages::explain(const QStringList& log, const Netlist& netlist)
{
    const QString all = log.join(QLatin1Char('\n'));
    static const QRegularExpression singular(QStringLiteral("singular matrix:\\s+check node (\\S+)"));
    static const QRegularExpression model(QStringLiteral("can't find model '([^']+)'"));

    QString where;
    if (const auto m = singular.match(all); m.hasMatch()) {
        const QString node = m.captured(1);
        const QString device = QString(node).remove(QStringLiteral("#branch"));
        if (device != node && netlist.deviceOf.contains(device))
            where = QStringLiteral(" Şüpheli eleman: %1.").arg(device.toUpper());
        for (const Net& n : netlist.nets.nets)
            if (n.spiceName == node) where = QStringLiteral(" Şüpheli net: %1.").arg(n.name);
    }
    if (const auto m = model.match(all); m.hasMatch())
        return QStringLiteral("Çözücü \"%1\" modelini bulamadı.").arg(m.captured(1));
    if (all.contains(QStringLiteral("imestep too small")))
        return QStringLiteral("Çözüm bir anda takıldı, zaman adımı yeterince küçültülemedi.%1 Ani değişen kaynaklara yükselme süresi verin, "
                              "bobinlere paralel diyot veya direnç ekleyin, en büyük adımı küçültün.").arg(where);
    if (all.contains(QStringLiteral("singular matrix")))
        return QStringLiteral("Devrenin tek bir çözümü yok.%1 Toprağa doğru akım yolu olmayan düğüm veya dirençsiz kaynak çevrimi olabilir.").arg(where);
    if (all.contains(QStringLiteral("no convergence"), Qt::CaseInsensitive) || all.contains(QStringLiteral("source stepping failed"), Qt::CaseInsensitive)
        || all.contains(QStringLiteral("iteration limit"), Qt::CaseInsensitive))
        return QStringLiteral("Başlangıç çalışma noktası bulunamadı.%1 Transistör ve diyotların yönünü, besleme değerlerini ve geri besleme bağlantısını kontrol edin. "
                              "Salınıcılarda \"İlk koşulları kullan\" seçeneğini deneyin.").arg(where);
    if (all.contains(QStringLiteral("circuit not parsed")) || all.contains(QStringLiteral("Error on line")))
        return QStringLiteral("Çözücü netlisti okuyamadı. Ayrıntı SPICE günlüğünde.");
    return QStringLiteral("Çözüm tamamlanamadı. Ayrıntı SPICE günlüğünde.");
}
