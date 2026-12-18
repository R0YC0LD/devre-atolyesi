#pragma once
#include "domain/Document.h"

#include <optional>

struct PinDef {
    QString name;
    QPoint pos;
};

struct PropertyDef {
    enum Kind { Number, Choice, Text, Model };
    QString key;
    QString label;
    Kind kind = Number;
    QString unit;
    PropertyValue initial;
    double minimum = -1e15;
    double maximum = 1e15;
    bool minimumExclusive = false;
    QVector<QPair<QString, QString>> choices;
    QString help;
};

struct PartDef {
    // NetlistBuilder eşlemesi bu türe göre yapılır.
    enum Spice {
        None, Resistor, Capacitor, Inductor, VDc, IDc, VSin, VPulse,
        Diode, Zener, Bjt, Mosfet, Switch, Ammeter, Voltmeter, Ground, NetLabel, Probe,
        Generator, Mains, ISin, Battery, Rail, Vcvs, Vccs, Cccs, Ccvs,
        Potentiometer, Thermistor, Photoresistor, Lamp, Transformer, TappedTransformer,
        Photodiode, Bridge, Jfet, PowerMosfet, TimedSwitch, VoltageSwitch, IdealOpamp, Block
    };
    QString id;
    QString name;
    QString category;
    QString prefix;
    Spice spice = None;
    QVector<PinDef> pins;
    QVector<PropertyDef> props;
    QString note;
    QString modelType = {};     // "model" alanının kabul ettiği model türü
    QVector<int> metered = {};  // Block: akımı ölçülen uçlar

    const PropertyDef* prop(const QString& key) const;
};

struct ModelInfo {
    QString name;
    QString type;
    QString text;
    QString source;
    QString license;
    QString verifiedOn;
    QString notes;
    bool builtIn = true;
    bool genericPart = true;  // gerçek bir parça numarasına dayanmıyor
};

// Üretici veri sayfasından sınırlar. Sayfada olmayan sınır NaN'dir. "gerilim" diyotta VRRM, BJT'de VCEO,
// FET'te VDS, zenerde VZ, opampta toplam besleme, regülatörde en büyük giriş (LM317'de giriş-çıkış farkı) gerilimidir.
struct VeriSayfasi {
    QString parca;
    QString belge;
    QString adres;
    double gerilim = 0, akim = 0, guc = 0;
    QString kosul;  // güç sınırının koşulu, boşsa 25 °C ortam ve soğutucusuz
    double zenerTest = 0, zenerDiz = 0;
    QStringList satirlar;
};

// Kütüphane ağacındaki satır. "spec", create() için bileşen türü ve başlangıç değerleridir: "npn|model=BC547B", "zener|vz=5.1;iz=0.049".
struct LibraryItem {
    QString spec;
    QString name;
    QString category;
    QString value;
    QString keywords;
    QString note;
};

namespace Library {

const QVector<PartDef>& parts();
const PartDef* part(const QString& id);
const QVector<LibraryItem>& items();
QVector<ModelInfo> partModels();

const QVector<ModelInfo>& builtInModels();
QVector<ModelInfo> modelsFor(const Document& doc, const QString& type);
std::optional<ModelInfo> findModel(const Document& doc, const QString& name);
QString modelTypeOf(const PartDef& def);

// Frekans analizinde giriş, DC taramada taranan kaynağın kimliği. Uygun kaynak yoksa boş döner.
QString sweepSource(const Document& doc);
// Model adına veya zener parça numarasına göre. Kayıt yoksa nullptr.
const VeriSayfasi* veriSayfasi(const QString& parca);
int veriSayfasiSayisi();
QString familySource(const Document& doc);
QString sourceUnit(const Document& doc, const QString& componentId);
QVector<Component> sources(const Document& doc);

Component create(Document& doc, const QString& spec, QPoint pos);
// Değeri çalışma koşulundan bulunan dirençlerin (lamba, NTC, LDR) o koşuldaki direnci.
double resistance(const Component& c);
QString valueLabel(const Component& c);
QString defaultValueLabel(const PartDef& def);
// Boş dönerse değer geçerlidir, değilse kullanıcıya gösterilecek açıklamadır.
QString validate(const PropertyDef& def, double value);

// .model satırlarını ayıklar; desteklenmeyen direktifler "rejected" listesine yazılır.
QVector<UserModel> parseModelText(const QString& text, QStringList* rejected);

}
