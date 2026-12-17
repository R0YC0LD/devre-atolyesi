// Devrenin tek doğruluk kaynağı. Şema görünümü ve SPICE netlisti bu modelden türetilir.
#pragma once
#include <QJsonObject>
#include <QMap>
#include <QPoint>
#include <QPointF>
#include <QSet>
#include <QString>
#include <QStringList>
#include <QVector>

constexpr int kGrid = 12;

struct PropertyValue {
    bool isNumber = false;
    double number = 0.0;
    QString text;

    static PropertyValue num(double v) { return {true, v, {}}; }
    static PropertyValue str(const QString& s) { return {false, 0.0, s}; }
    bool operator==(const PropertyValue& o) const
    {
        return isNumber == o.isNumber && number == o.number && text == o.text;
    }
};

struct Component {
    QString id;
    QString refdes;
    QString libraryId;
    QPoint pos;
    int rotation = 0;
    bool mirrored = false;
    QMap<QString, PropertyValue> props;
    bool refMoved = false;
    bool valueMoved = false;
    QPoint refOffset;
    QPoint valueOffset;
    QJsonObject unknownFields;

    double number(const QString& key, double fallback = 0.0) const
    {
        const auto it = props.find(key);
        return it != props.end() && it->isNumber ? it->number : fallback;
    }
    QString text(const QString& key) const { return props.value(key).text; }
    QPoint toScene(QPoint local) const;
};

struct Wire {
    QString id;
    QVector<QPoint> points;
};

struct UserModel {
    QString name;
    QString type;
    QString text;
    QString sourceFile;
    QString sourceUrl;
    QString license;
    QString verifiedOn;
    QString notes;
};

struct AnalysisSettings {
    enum Type { OperatingPoint, Transient, Ac, DcSweep };
    static constexpr int kMostPoints = 20000;
    static constexpr int kMostCurves = 12;
    Type type = OperatingPoint;
    double stopTime = 10e-3;
    double maxStep = 10e-6;
    bool useInitialConditions = false;

    // Kaynak alanları bileşen kimliğidir. Boşsa Library::sweepSource uygun kaynağı seçer.
    QString acSource;
    double acStart = 10;
    double acStop = 1e6;
    double acPoints = 50;  // dekat başına

    QString sweepSource;
    double sweepStart = 0;
    double sweepStop = 5;
    double sweepStep = 0.05;
    bool family = false;  // ikinci kaynağın her değeri için ayrı eğri
    QString familySource;
    double familyStart = 0;
    double familyStop = 5;
    double familyStep = 1;

    // Grafiğe I = (gerilim - x) / direnç doğrusunu ekler, netliste girmez.
    bool loadLine = false;
    double loadVoltage = 5;
    double loadResistance = 1e3;
};

// Net adları düzenlemeyle değişebildiği için izler bir pine bağlanarak saklanır.
struct TraceSpec {
    enum Kind { Voltage, Current, Difference };
    Kind kind = Voltage;
    QString componentId;
    int pin = 0;
    QString otherId = {};  // Difference: eksi uç
    int otherPin = 0;
    bool operator==(const TraceSpec& o) const
    {
        return kind == o.kind && componentId == o.componentId && pin == o.pin && otherId == o.otherId && otherPin == o.otherPin;
    }
};

struct Lesson {
    QString group;  // hazır devreler listesindeki başlık
    QString topic;
    QString purpose;
    QStringList steps;
    bool isEmpty() const { return topic.isEmpty() && purpose.isEmpty() && steps.isEmpty(); }
};

struct Document {
    QString title;
    QVector<Component> components;
    QVector<Wire> wires;
    QVector<UserModel> userModels;
    QVector<TraceSpec> traces;
    AnalysisSettings analysis;
    Lesson lesson;
    int idCounter = 0;
    QJsonObject unknownFields;

    QString nextId(QLatin1Char kind) { return kind + QString::number(++idCounter); }
    Component* find(const QString& id);
    const Component* find(const QString& id) const;
    const Wire* findWire(const QString& id) const;
    QString nextRefdes(const QString& prefix) const;
};
