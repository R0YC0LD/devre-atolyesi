#pragma once
#include "domain/Connectivity.h"

struct Finding {
    enum Severity { Info, Warning, Error };
    Severity severity = Warning;
    QString message;
    QString componentId;
    QPoint position;
    bool hasPosition = false;
};

struct CurrentVector {
    QString label;   // "I(R1)", "IC(Q1)"
    QString vector;  // ngspice adı: "@r1[i]", "v1#branch"
    // ngspice frekans analizinde @eleman[i] vermez; akım uç gerilimlerinden ve admitanstan bulunur.
    int from = -1;
    int to = -1;
    double conductance = 0;
    double capacitance = 0;
};

struct Netlist {
    QString text;
    NetMap nets;
    QHash<QString, QVector<CurrentVector>> currents;  // bileşen kimliğine göre
    // Bileşen kimliği -> iç büyüklük ("gm", "gds") -> ngspice vektörü. Frekans analizinde boştur.
    QHash<QString, QHash<QString, QString>> internals;
    QHash<QString, QString> deviceOf;                 // SPICE adı (küçük harf) -> bileşen kimliği
    QString axisName, axisUnit;                       // yatay eksen: "zaman", "frekans" veya taranan kaynak
    QString familyName, familyUnit;
};

namespace NetlistBuilder {

constexpr double kTestCurrent = 1e-3;

Netlist build(const Document& doc);
// Devre enerjisizken iki net arasındaki direnci ölçen netlist. Kaynaklar etkisizleştirilir,
// "negative" neti referans alınır ve "positive" netine 1 mA test akımı verilir.
Netlist buildResistance(const Document& doc, int positiveNet, int negativeNet);

}

namespace RuleCheck {
QVector<Finding> run(const Document& doc, const NetMap& nets);
bool blocksSimulation(const QVector<Finding>& findings);
}
