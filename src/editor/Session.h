// Açık bir projenin durumu: devre modeli, geri alma geçmişi, netlist, kural bulguları ve son çözüm.
#pragma once
#include "editor/Hesap.h"
#include "sim/Solver.h"
#include "spice/Netlist.h"

#include <QTimer>
#include <QUndoStack>
#include <cmath>
#include <functional>

struct MeterSettings {
    enum Mode { DcVoltage, AcVoltage, DcCurrent, AcCurrent, Resistance };
    Mode mode = DcVoltage;
    PinRef positive;
    PinRef negative;
    QString currentComponent;
    int currentTerminal = 0;
    // Geçici rejimde ölçüm penceresi; to <= from ise tüm kayıt kullanılır.
    double from = 0.0;
    double to = 0.0;
};

struct Trace {
    QString name;
    QString unit;
    QVector<double> values;
    TraceSpec spec;
    bool fromProbe = false;
    bool calculated = false;  // çözücü verisi değil, yük doğrusu
    bool kept = false;        // önceki bir çözümden saklandı
    QVector<double> axis = {};  // yalnız saklanan izlerde dolu
};

class Session {
public:
    enum SimState { NoResult, Running, Current, Stale, Blocked, Failed };

    Session();

    const Document& doc() const { return doc_; }
    QUndoStack& undoStack() { return undo_; }
    // Aynı mergeKey ile art arda gelen düzenlemeler tek geri alma adımı olur.
    void commit(const QString& text, const Document& next, const QString& mergeKey = {});
    void reset(const Document& doc, const QString& path);

    const Netlist& netlist() const { return netlist_; }
    const QVector<Finding>& findings() const { return findings_; }
    int revision() const { return revision_; }

    void run();
    void stop();
    SimState state() const;
    const SimulationResult& result() const { return result_; }
    const QString& failure() const { return failure_; }
    const QStringList& log() const { return log_; }
    double progress() const { return progress_; }
    bool live() const { return live_; }
    bool autoRerun = true;

    QVector<Trace> traces() const;
    // O anki eğrileri adlarına "tag" ekleyerek karşılaştırma için tutar.
    void keepTraces(const QString& tag);
    void clearKept();
    bool hasKept() const { return !kept_.isEmpty(); }
    // Bir özelliği verilen değerlerle sırayla çözer ve eğrileri saklar. Devre değişmez.
    // Başlatılamazsa nedenini döndürür.
    QString startSweep(const QString& componentId, const QString& key, const QVector<double>& values);
    bool sweeping() const { return !sweepValues_.isEmpty(); }
    QString sweepText() const;
    static constexpr int kMostSweepValues = 10;
    bool hasTrace(const TraceSpec& spec) const { return doc_.traces.contains(spec); }
    void toggleTrace(const TraceSpec& spec);

    // Şema üstü okumalar, yatay eksendeki readPoint değerinde yapılır. Çözüm yoksa boş döner.
    QString netReading(int currentNet) const;
    QString componentReading(const Component& c) const;
    // Diyot ve transistörün okuma noktasındaki çalışma bölgesi ve uç gerilimleri.
    QString workingPoint(const Component& c) const;
    // Seçili elemanın formüllü hesabı (Hesap.cpp).
    Hesap hesap(const Component& c) const;
    double readPoint() const;
    // "t = 5 ms", "frekans = 1 kHz", "V1 = 2 V, I1 = 10 µA"
    QString readPointText() const;
    // NaN varsayılan noktaya döner.
    void setReadPoint(double x);

    MeterSettings meter;
    struct MeterReading {
        QString text;
        QString detail;
        bool valid = false;
        double raw = 0.0;
    };
    MeterReading meterReading() const;
    void measureResistance();

    QString path;
    QString displayName() const;
    bool modified() const { return !undo_.isClean() || recovered; }
    bool recovered = false;
    QString recoveryFile;

    std::function<void()> documentChanged;
    std::function<void()> simulationChanged;
    std::function<void(const QString& error)> sweepFinished;

private:
    friend class DocumentCommand;
    void assign(const Document& doc);
    void solve();
    void sweepNext();
    void endSweep(const QString& error);
    static QVector<Trace> tracesOf(const Document& doc, const Netlist& netlist, const SimulationResult& result);
    double valueNow(const QVector<double>& v) const;

    Document doc_;
    QUndoStack undo_;
    Netlist netlist_;
    QVector<Finding> findings_;
    int revision_ = 0;

    Solver solver_;
    QTimer debounce_;
    SimulationResult result_;
    QString failure_;
    QString failedNetlist_;
    QStringList log_;
    double progress_ = 0.0;
    bool live_ = false;
    double readPoint_ = std::nan("");

    QVector<Trace> kept_;
    AnalysisSettings::Type keptType_ = AnalysisSettings::OperatingPoint;
    Solver sweepSolver_;
    QString sweepId_, sweepKey_;
    QVector<double> sweepValues_;
    int sweepIndex_ = 0;

    Solver ohmSolver_;
    QString ohmKey_;
    MeterReading ohmReading_;
};
