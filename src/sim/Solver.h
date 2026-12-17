// Çözücü yardımcı sürecini (cozucu.exe) yönetir. Sonuçlar olay döngüsünden gelir,
// arayüz iş parçacığı hiçbir aşamada beklemez.
#pragma once
#include "spice/Netlist.h"

#include <QDateTime>
#include <QProcess>
#include <complex>
#include <functional>

using Wave = QVector<std::complex<double>>;

struct SimulationResult {
    bool ok = false;
    QString error;
    QStringList log;
    AnalysisSettings analysis;
    Netlist netlist;
    QHash<QString, QVector<double>> vectors;
    QHash<QString, Wave> waves;  // frekans analizi
    QVector<double> axis;        // zaman, frekans veya taranan kaynağın değeri; çalışma noktasında boş
    QVector<double> steps;       // eğri ailesinde ikinci kaynağın değerleri
    QDateTime finishedAt;
    int revision = 0;
    int runId = 0;

    // Boş dönerse vektör çözümde yoktur; sıfır varsayılmaz.
    // Frekans analizinde genlik döner, faz için waveXxx kullanılır. "step" eğri ailesindeki sıradır.
    QVector<double> voltage(int net, int step = 0) const;
    QVector<double> voltageBetween(int positive, int negative) const;
    QVector<double> current(const QString& componentId, int terminal = 0, int step = 0) const;
    Wave voltageWave(int net) const;
    Wave currentWave(const QString& componentId, int terminal = 0) const;

private:
    QVector<double> curve(const QVector<double>& all, int step) const;
};

class Solver {
public:
    using Progress = std::function<void(double percent)>;
    using Finished = std::function<void(SimulationResult)>;

    ~Solver();
    // Önceki iş varsa iptal edilir ve sonucu atılır.
    void start(const Netlist& netlist, const AnalysisSettings& analysis, int revision, Progress progress, Finished finished);
    void cancel();
    bool running() const { return process_ != nullptr; }

    static QString executablePath();

private:
    void read();
    void finish(const QString& failure);

    QProcess* process_ = nullptr;
    QByteArray buffer_;
    SimulationResult result_;
    Progress progress_;
    Finished finished_;
    bool success_ = false;
    bool ended_ = false;
    int runCounter_ = 0;
};

namespace SolverMessages {
// ngspice iletilerinden kullanıcıya gösterilecek Türkçe açıklamayı çıkarır.
QString explain(const QStringList& log, const Netlist& netlist);
}
