#include "library/Library.h"
#include "domain/Units.h"

#include <QRegularExpression>
#include <cmath>

namespace {

const QString kOhm = QStringLiteral("Ω");

PropertyDef number(const char* key, const char* label, const char* unit, double initial, double lo, double hi,
                   const char* help = "", bool exclusive = false)
{
    PropertyDef p;
    p.key = QString::fromUtf8(key);
    p.label = QString::fromUtf8(label);
    p.unit = QString::fromUtf8(unit);
    p.initial = PropertyValue::num(initial);
    p.minimum = lo;
    p.maximum = hi;
    p.minimumExclusive = exclusive;
    p.help = QString::fromUtf8(help);
    return p;
}

PropertyDef text(const char* key, const char* label, const char* initial, const char* help = "")
{
    PropertyDef p;
    p.key = QString::fromUtf8(key);
    p.label = QString::fromUtf8(label);
    p.kind = PropertyDef::Text;
    p.initial = PropertyValue::str(QString::fromUtf8(initial));
    p.help = QString::fromUtf8(help);
    return p;
}

PropertyDef model(const char* initial)
{
    PropertyDef p = text("model", "Model", initial, "Modelin kaynağı ve lisansı: Kütüphane > Modeller");
    p.kind = PropertyDef::Model;
    return p;
}

PropertyDef tolerance()
{
    return number("tolerans", "Tolerans", "%", 5, 0, 100, "Yalnız belgeleme içindir, çözüme etki etmez.");
}

const QVector<PinDef> kHorizontal{{QStringLiteral("1"), {-36, 0}}, {QStringLiteral("2"), {36, 0}}};
const QVector<PinDef> kVertical{{QStringLiteral("+"), {0, -36}}, {QStringLiteral("-"), {0, 36}}};
const QVector<PinDef> kAnodeCathode{{QStringLiteral("A"), {-36, 0}}, {QStringLiteral("K"), {36, 0}}};
const QVector<PinDef> kSingle{{QStringLiteral("1"), {0, 0}}};

QVector<PartDef> buildParts()
{
    const QString passive = QStringLiteral("Pasif elemanlar");
    const QString sources = QStringLiteral("Kaynaklar");
    const QString diodes = QStringLiteral("Diyotlar");
    const QString bjts = QStringLiteral("Bipolar transistörler");
    const QString mosfets = QStringLiteral("MOSFET");
    const QString jfets = QStringLiteral("JFET");
    const QString zeners = QStringLiteral("Zener diyotlar");
    const QString optics = QStringLiteral("LED ve optik");
    const QString opamps = QStringLiteral("Opamp ve karşılaştırıcı");
    const QString blocks = QStringLiteral("Regülatör ve tümdevre");
    const QString control = QStringLiteral("Anahtar ve denetimli kaynak");
    const QString meters = QStringLiteral("Ölçüm ve bağlantı");
    auto q = [](const char* s) { return QString::fromUtf8(s); };

    QVector<PartDef> v;
    v << PartDef{q("res"), q("Direnç"), passive, q("R"), PartDef::Resistor, kHorizontal,
                 {number("deger", "Değer", "Ω", 1e3, 1e-3, 1e12, "Örnek: 220, 4,7k, 1M (mega)"), tolerance()},
                 q("İdeal direnç. Akım yönü 1 numaralı uçtan 2 numaralı uca doğrudur.")};
    v << PartDef{q("cap"), q("Kondansatör"), passive, q("C"), PartDef::Capacitor, kHorizontal,
                 {number("deger", "Değer", "F", 1e-6, 1e-15, 1e3, "Örnek: 100n, 1µ, 10p"), tolerance(),
                  number("ic", "İlk gerilim", "V", 0, -1e6, 1e6, "Yalnız \"İlk koşulları kullan\" açıkken uygulanır.")},
                 q("İdeal kondansatör. DC çözümde açık devredir.")};
    v << PartDef{q("ind"), q("Bobin"), passive, q("L"), PartDef::Inductor, kHorizontal,
                 {number("deger", "Değer", "H", 10e-3, 1e-12, 1e6, "Örnek: 10m (mili), 47µ"), tolerance(),
                  number("ic", "İlk akım", "A", 0, -1e6, 1e6, "Yalnız \"İlk koşulları kullan\" açıkken uygulanır.")},
                 q("İdeal bobin. DC çözümde kısa devredir.")};

    v << PartDef{q("vdc"), q("DC gerilim"), sources, q("V"), PartDef::VDc, kVertical,
                 {number("deger", "Gerilim", "V", 5, -1e6, 1e6, "Örnek: 12, 3,3, 500m")},
                 q("İdeal DC gerilim kaynağı. Gösterilen akım + uçtan kaynağın içine giren akımdır.")};
    v << PartDef{q("idc"), q("DC akım"), sources, q("I"), PartDef::IDc, kVertical,
                 {number("deger", "Akım", "A", 1e-3, -1e6, 1e6, "Örnek: 1m, 20µ")},
                 q("İdeal DC akım kaynağı. Akım kaynağın içinden ok yönünde akar.")};
    v << PartDef{q("vsin"), q("Sinüs kaynağı"), sources, q("V"), PartDef::VSin, kVertical,
                 {number("genlik", "Genlik", "V", 5, 0, 1e6, "Tepe değeridir, etkin değer değil."),
                  number("frekans", "Frekans", "Hz", 1e3, 0, 1e12, "Örnek: 50, 1k, 1M", true),
                  number("ofset", "Ofset", "V", 0, -1e6, 1e6),
                  number("gecikme", "Gecikme", "s", 0, 0, 1e6)},
                 q("Sinüs gerilim kaynağı. Çalışma noktası çözümünde t = 0 değeri kullanılır.")};
    v << PartDef{q("vpulse"), q("Darbe kaynağı"), sources, q("V"), PartDef::VPulse, kVertical,
                 {number("v1", "Alt seviye", "V", 0, -1e6, 1e6), number("v2", "Üst seviye", "V", 5, -1e6, 1e6),
                  number("gecikme", "Gecikme", "s", 0, 0, 1e6),
                  number("yukselme", "Yükselme", "s", 1e-6, 0, 1e6, "", true),
                  number("dusme", "Düşme", "s", 1e-6, 0, 1e6, "", true),
                  number("genislik", "Darbe süresi", "s", 5e-3, 0, 1e6, "", true),
                  number("periyot", "Periyot", "s", 10e-3, 0, 1e6, "Yükselme, düşme ve darbe süresinin toplamından kısa olamaz.", true)},
                 q("Darbe gerilim kaynağı. Çalışma noktası çözümünde alt seviye kullanılır.")};

    v << PartDef{q("diode"), q("Diyot"), diodes, q("D"), PartDef::Diode, kAnodeCathode, {model("DEDU")},
                 q("PN diyot. Akım yönü anottan katoda doğrudur."), q("D")};
    v << PartDef{q("zener"), q("Zener diyot"), zeners, q("D"), PartDef::Zener, kAnodeCathode,
                 {number("vz", "Zener gerilimi", "V", 5.1, 1, 200, "Örnek: 3,3, 5,1, 12"),
                  number("iz", "Test akımı", "A", 5e-3, 1e-6, 10, "Zener geriliminin tanımlandığı akım."),
                  number("rz", "Dinamik direnç", "Ω", 10, 0, 1e6, "Test akımında gerilimin akımla değişimi. Küçük değer daha iyi sabitleme demektir. 0 verilirse genel eğitim modeli kullanılır."),
                  text("parca", "Parça numarası", "", "Veri sayfası sınırları için. Örnek: 1N4733A. Boşsa genel zenerdir.")},
                 q("Ters kırılma, verilen gerilim, test akımı ve dinamik dirençle modellenir. Parça numaralı satırlar veri sayfası değerlerini kullanır.")};
    v << PartDef{q("led"), q("LED"), optics, q("D"), PartDef::Diode, kAnodeCathode, {model("LED_KIRMIZI")},
                 q("Işık yayan diyot. Işık şiddeti modellenmez."), q("D")};
    v << PartDef{q("npn"), q("BJT NPN"), bjts, q("Q"), PartDef::Bjt,
                 {{q("C"), {24, -36}}, {q("B"), {-36, 0}}, {q("E"), {24, 36}}}, {model("EDU_NPN")},
                 q("SPICE pin sırası C, B, E. Akımlar uca giren yönde pozitiftir."), q("NPN")};
    v << PartDef{q("pnp"), q("BJT PNP"), bjts, q("Q"), PartDef::Bjt,
                 {{q("C"), {24, 36}}, {q("B"), {-36, 0}}, {q("E"), {24, -36}}}, {model("EDU_PNP")},
                 q("SPICE pin sırası C, B, E. Akımlar uca giren yönde pozitiftir."), q("PNP")};
    const QVector<PropertyDef> mosProps{number("w", "Kanal genişliği", "m", 100e-6, 1e-9, 1, "Örnek: 100µ"),
                                        number("l", "Kanal boyu", "m", 1e-6, 1e-9, 1, "Örnek: 1µ")};
    v << PartDef{q("nmos"), q("NMOS"), mosfets, q("M"), PartDef::Mosfet,
                 {{q("D"), {24, -36}}, {q("G"), {-36, 0}}, {q("S"), {24, 36}}},
                 QVector<PropertyDef>{model("EDU_NMOS")} + mosProps,
                 q("SPICE pin sırası D, G, S, gövde. Gövde kaynağa (S) bağlıdır."), q("NMOS")};
    v << PartDef{q("pmos"), q("PMOS"), mosfets, q("M"), PartDef::Mosfet,
                 {{q("D"), {24, 36}}, {q("G"), {-36, 0}}, {q("S"), {24, -36}}},
                 QVector<PropertyDef>{model("EDU_PMOS")} + mosProps,
                 q("SPICE pin sırası D, G, S, gövde. Gövde kaynağa (S) bağlıdır."), q("PMOS")};

    PropertyDef state;
    state.key = q("durum");
    state.label = q("Durum");
    state.kind = PropertyDef::Choice;
    state.initial = PropertyValue::str(q("acik"));
    state.choices = {{q("acik"), q("Açık (iletmez)")}, {q("kapali"), q("Kapalı (iletir)")}};
    v << PartDef{q("sw"), q("Anahtar"), control, q("S"), PartDef::Switch, kHorizontal,
                 {state, number("ron", "İletim direnci", "Ω", 10e-3, 1e-6, 1e6),
                  number("roff", "Yalıtım direnci", "Ω", 1e9, 1, 1e15)},
                 q("Tek kutuplu anahtar. Çözüm boyunca durumu sabittir; iki değerli dirençle modellenir.")};

    auto choice = [&](const char* key, const char* label, const QVector<QPair<QString, QString>>& choices, const char* help = "") {
        PropertyDef p = text(key, label, "", help);
        p.kind = PropertyDef::Choice;
        p.choices = choices;
        p.initial = PropertyValue::str(choices.first().first);
        return p;
    };
    v << PartDef{q("uretec"), q("İşaret üreteci"), sources, q("V"), PartDef::Generator, kVertical,
                 {choice("dalga", "Dalga biçimi", {{q("sinus"), q("Sinüs")}, {q("kare"), q("Kare")}, {q("ucgen"), q("Üçgen")}, {q("testere"), q("Testere dişi")}}),
                  number("genlik", "Genlik", "V", 5, 0, 1e6, "Ofsetten tepeye. Sinyal ofset − genlik ile ofset + genlik arasında değişir."),
                  number("frekans", "Frekans", "Hz", 1e3, 0, 1e9, "Örnek: 50, 1k, 1M", true),
                  number("ofset", "Ofset", "V", 0, -1e6, 1e6),
                  number("doluluk", "Doluluk oranı", "%", 50, 1, 99, "Yalnız kare dalgada kullanılır.")},
                 q("Dalga biçimi seçilebilen gerilim kaynağı.")};
    v << PartDef{q("sebeke"), q("AC kaynak (etkin değerli)"), sources, q("V"), PartDef::Mains, kVertical,
                 {number("etkin", "Etkin gerilim", "V", 230, 0, 1e6, "RMS değeridir. Tepe değer bunun √2 katıdır."),
                  number("frekans", "Frekans", "Hz", 50, 0, 1e9, "", true),
                  number("faz", "Faz", "°", 0, -360, 360)},
                 q("Etkin değeriyle verilen sinüs kaynağı. Şebeke veya trafo çıkışı için kullanılır.")};
    v << PartDef{q("isin"), q("Sinüs akım kaynağı"), sources, q("I"), PartDef::ISin, kVertical,
                 {number("genlik", "Genlik", "A", 1e-3, 0, 1e6, "Tepe değeridir."), number("frekans", "Frekans", "Hz", 1e3, 0, 1e12, "", true),
                  number("ofset", "Ofset", "A", 0, -1e6, 1e6)},
                 q("Sinüs akım kaynağı. Akım pozitifken ok yönünde akar.")};
    v << PartDef{q("pil"), q("Pil"), sources, q("B"), PartDef::Battery, kVertical,
                 {number("gerilim", "Gerilim", "V", 9, 0, 1e6), number("ic", "İç direnç", "Ω", 1, 1e-6, 1e6, "9 V blok pil 1-2 Ω, kalem pil yaklaşık 0,2 Ω.")},
                 q("İç dirençli DC kaynak. Yük akımı arttıkça uç gerilimi düşer.")};
    v << PartDef{q("besleme"), q("Besleme hattı"), sources, q("V"), PartDef::Rail, kSingle,
                 {number("gerilim", "Gerilim", "V", 12, -1e6, 1e6, "Toprağa göre. Negatif değer verilebilir.")},
                 q("Toprağa göre sabit gerilim veren tek uçlu kaynak. Aynı besleme için şemada birden çok kez kullanılabilir.")};

    v << PartDef{q("pot"), q("Potansiyometre"), passive, q("RP"), PartDef::Potentiometer,
                 {{q("1"), {-36, 0}}, {q("2"), {36, 0}}, {q("W"), {0, -36}}},
                 {number("deger", "Değer", "Ω", 10e3, 1e-3, 1e12), number("konum", "Orta uç konumu", "%", 50, 0, 100, "1 ile W arasındaki direncin toplam dirence oranı.")},
                 q("Üç uçlu ayarlı direnç. W orta uçtur.")};
    v << PartDef{q("ecap"), q("Elektrolitik kondansatör"), passive, q("C"), PartDef::Capacitor, {{q("+"), {-36, 0}}, {q("-"), {36, 0}}},
                 {number("deger", "Değer", "F", 100e-6, 1e-15, 1e3, "Örnek: 100µ, 2200µ"), tolerance(),
                  number("ic", "İlk gerilim", "V", 0, -1e6, 1e6, "Yalnız \"İlk koşulları kullan\" açıkken uygulanır.")},
                 q("Kutuplu kondansatör. İdeal kapasite olarak çözülür. + ucu devrede daha yüksek gerilimde olmalıdır.")};
    v << PartDef{q("trafo"), q("Trafo"), passive, q("T"), PartDef::Transformer,
                 {{q("P1"), {-36, -24}}, {q("P2"), {-36, 24}}, {q("S1"), {36, -24}}, {q("S2"), {36, 24}}},
                 {number("oran", "Sarım oranı", "", 19, 1e-4, 1e4, "Primer sarım / sekonder sarım. 230 V'tan 12 V için yaklaşık 19."),
                  number("lp", "Primer endüktansı", "H", 10, 1e-9, 1e6), number("kuplaj", "Kuplaj katsayısı", "", 0.9998, 0.01, 0.99999, "1'e yakın değer ideal trafoya yaklaşır."),
                  number("rp", "Primer direnci", "Ω", 10, 1e-6, 1e6), number("rs", "Sekonder direnci", "Ω", 0.1, 1e-6, 1e6)},
                 q("İki sargılı trafo. Noktalı uçlar aynı fazdadır. Doyma modellenmez. Sekonder tarafına da bir toprak bağlayın.")};
    v << PartDef{q("trafo3"), q("Orta uçlu trafo"), passive, q("T"), PartDef::TappedTransformer,
                 {{q("P1"), {-36, -24}}, {q("P2"), {-36, 24}}, {q("S1"), {36, -36}}, {q("CT"), {36, 0}}, {q("S2"), {36, 36}}},
                 {number("oran", "Sarım oranı", "", 19, 1e-4, 1e4, "Primer sarım / bir yarım sekonderin sarımı."),
                  number("lp", "Primer endüktansı", "H", 10, 1e-9, 1e6), number("kuplaj", "Kuplaj katsayısı", "", 0.9998, 0.01, 0.99999),
                  number("rp", "Primer direnci", "Ω", 10, 1e-6, 1e6), number("rs", "Yarım sekonder direnci", "Ω", 0.1, 1e-6, 1e6)},
                 q("Sekonderi orta uçlu trafo. CT ucu çoğu devrede toprağa bağlanır, S1 ve S2 ters fazlıdır.")};
    v << PartDef{q("lamba"), q("Lamba"), passive, q("LA"), PartDef::Lamp, kHorizontal,
                 {number("gerilim", "Anma gerilimi", "V", 12, 0, 1e6, "", true), number("guc", "Anma gücü", "W", 5, 0, 1e6, "", true)},
                 q("Anma çalışma noktasındaki sıcak direnç (U² / P) ile modellenir. Soğuk flaman direnci ve ısınma hesaba katılmaz.")};
    v << PartDef{q("ntc"), q("NTC termistör"), passive, q("RT"), PartDef::Thermistor, kHorizontal,
                 {number("r25", "25 °C direnci", "Ω", 10e3, 1e-3, 1e9), number("beta", "B katsayısı", "K", 3950, 100, 1e4), number("sicaklik", "Sıcaklık", "°C", 25, -55, 300)},
                 q("Direnç, R = R25 · exp(B · (1/T − 1/298,15)) bağıntısıyla bulunur. Kendi kendine ısınma yoktur.")};
    v << PartDef{q("ldr"), q("LDR"), passive, q("RL"), PartDef::Photoresistor, kHorizontal,
                 {number("r10", "10 lüks direnci", "Ω", 10e3, 1, 1e9), number("gama", "Gama", "", 0.7, 0.1, 2), number("aydinlik", "Aydınlık", "lx", 100, 0.01, 1e6)},
                 q("Direnç, R = R10 · (E / 10)^−γ bağıntısıyla bulunur.")};

    v << PartDef{q("schottky"), q("Schottky diyot"), diodes, q("D"), PartDef::Diode, kAnodeCathode, {model("1N5819")},
                 q("Metal yarı iletken jonksiyon. İleri gerilimi düşük, ters sızıntısı yüksektir."), q("D")};
    v << PartDef{q("varikap"), q("Varikap diyot"), diodes, q("D"), PartDef::Diode, kAnodeCathode, {model("BAT_VARIKAP")},
                 q("Ters gerilimle kapasitesi değişen diyot. C = CJO / (1 + VR / VJ)^M."), q("D")};
    v << PartDef{q("fotodiyot"), q("Fotodiyot"), optics, q("D"), PartDef::Photodiode, kAnodeCathode,
                 {model("FOTODIYOT"), number("isik", "Işık akımı", "A", 20e-6, 0, 1, "Işığın oluşturduğu ters yönlü akım.")},
                 q("Işık akımı katottan anoda, diyotun içinden akar. Ters kutuplamada akım ışıkla orantılıdır."), q("D")};
    v << PartDef{q("kopru"), q("Köprü diyot"), diodes, q("BR"), PartDef::Bridge,
                 {{q("~1"), {0, -36}}, {q("~2"), {0, 36}}, {q("+"), {36, 0}}, {q("-"), {-36, 0}}}, {model("1N4007")},
                 q("Dört diyotlu tam dalga köprüsü. Okunan akım + ucundan çıkan yük akımıdır."), q("D")};

    const QVector<PinDef> npnPins{{q("C"), {24, -36}}, {q("B"), {-36, 0}}, {q("E"), {24, 36}}}, pnpPins{{q("C"), {24, 36}}, {q("B"), {-36, 0}}, {q("E"), {24, -36}}};
    v << PartDef{q("darln"), q("Darlington NPN"), bjts, q("Q"), PartDef::Block, npnPins, {model("TIP120")},
                 q("İç dirençli ve koruma diyotlu Darlington çifti. VBE yaklaşık 1,4 V'tur."), q("DARLINGTON_NPN"), {0, 1}};
    v << PartDef{q("darlp"), q("Darlington PNP"), bjts, q("Q"), PartDef::Block, pnpPins, {model("TIP125")},
                 q("İç dirençli ve koruma diyotlu Darlington çifti."), q("DARLINGTON_PNP"), {0, 1}};
    const QVector<PinDef> nPins{{q("D"), {24, -36}}, {q("G"), {-36, 0}}, {q("S"), {24, 36}}}, pPins{{q("D"), {24, 36}}, {q("G"), {-36, 0}}, {q("S"), {24, -36}}};
    v << PartDef{q("njf"), q("JFET N kanal"), jfets, q("J"), PartDef::Jfet, nPins, {model("2N5457")},
                 q("VGS = 0 iken iletir, negatif geçit gerilimi akımı azaltır. ID kanala giren yönde pozitiftir."), q("NJF")};
    v << PartDef{q("pjf"), q("JFET P kanal"), jfets, q("J"), PartDef::Jfet, pPins, {model("2N5460")},
                 q("VGS = 0 iken iletir, pozitif geçit gerilimi akımı azaltır."), q("PJF")};
    v << PartDef{q("nguc"), q("Güç MOSFET N kanal"), mosfets, q("M"), PartDef::PowerMosfet, nPins, {model("IRF540N")},
                 q("Dikey DMOS model. Gövde diyodu ve geçit kapasiteleri dahildir."), q("VDMOSN")};
    v << PartDef{q("pguc"), q("Güç MOSFET P kanal"), mosfets, q("M"), PartDef::PowerMosfet, pPins, {model("IRF9540")},
                 q("Dikey DMOS model. Gövde diyodu ve geçit kapasiteleri dahildir."), q("VDMOSP")};

    const QVector<PinDef> opampPins{{q("+"), {-36, 12}}, {q("-"), {-36, -12}}, {q("V+"), {0, -36}}, {q("V-"), {0, 36}}, {q("ÇIKIŞ"), {36, 0}}};
    v << PartDef{q("opampi"), q("İdeal opamp"), opamps, q("U"), PartDef::IdealOpamp, {{q("+"), {-36, 12}}, {q("-"), {-36, -12}}, {q("ÇIKIŞ"), {36, 0}}},
                 {number("kazanc", "Açık çevrim kazancı", "", 1e6, 1, 1e9), number("doyma", "Doyma gerilimi", "V", 15, 0, 1e6, "Çıkış ± bu değerde sınırlanır.", true)},
                 q("Besleme ucu istemeyen ideal opamp. Giriş akımı ve ofseti sıfır, bant genişliği sınırsızdır.")};
    v << PartDef{q("opamp"), q("Opamp"), opamps, q("U"), PartDef::Block, opampPins, {model("LM741")},
                 q("Kazanç bant çarpımı, yükselme hızı, ofset, giriş akımı, çıkış sınırı ve akım sınırı modellenir. V+ ve V− uçlarını besleyin."), q("OPAMP"), {4, 2, 3}};
    v << PartDef{q("karsilastirici"), q("Karşılaştırıcı"), opamps, q("U"), PartDef::Block, opampPins, {model("LM393")},
                 q("Açık kollektör çıkışlıdır. Çıkış ile besleme arasına çekme direnci bağlayın."), q("KARSILASTIRICI"), {4, 2}};

    const QVector<PinDef> regPins{{q("GİRİŞ"), {-36, 0}}, {q("ORTAK"), {0, 36}}, {q("ÇIKIŞ"), {36, 0}}};
    v << PartDef{q("regulator"), q("Pozitif regülatör"), blocks, q("U"), PartDef::Block, regPins, {model("LM7805")},
                 q("Sabit çıkışlı pozitif regülatör. Giriş, çıkıştan en az 2 V yüksek olmalıdır."), q("REGULATOR"), {0, 2}};
    v << PartDef{q("negregulator"), q("Negatif regülatör"), blocks, q("U"), PartDef::Block, regPins, {model("LM7905")},
                 q("Sabit çıkışlı negatif regülatör."), q("NEGATIF_REGULATOR"), {0, 2}};
    v << PartDef{q("ayarli"), q("Ayarlı regülatör"), blocks, q("U"), PartDef::Block, {{q("GİRİŞ"), {-36, 0}}, {q("ADJ"), {0, 36}}, {q("ÇIKIŞ"), {36, 0}}}, {model("LM317")},
                 q("Çıkış = 1,25 · (1 + R2 / R1) + IADJ · R2. R1 çıkış ile ADJ, R2 ADJ ile toprak arasındadır."), q("AYARLI_REGULATOR"), {0, 2}};
    v << PartDef{q("ne555"), q("555 zamanlayıcı"), blocks, q("U"), PartDef::Block,
                 {{q("GND"), {-24, 72}}, {q("TRIG"), {-60, 24}}, {q("OUT"), {60, 0}}, {q("RESET"), {24, -72}}, {q("CTRL"), {24, 72}}, {q("THR"), {-60, 0}}, {q("DIS"), {-60, -24}}, {q("VCC"), {-24, -72}}},
                 {model("NE555")}, q("Kararlı ve tek kararlı zamanlayıcı devreleri için. Çözüm başında mandal sıfırlanmıştır."), q("ZAMANLAYICI"), {2, 7}};
    v << PartDef{q("opto"), q("Optokuplör"), optics, q("U"), PartDef::Block, {{q("A"), {-36, -12}}, {q("K"), {-36, 12}}, {q("C"), {36, -12}}, {q("E"), {36, 12}}},
                 {model("EDU_OPTO")}, q("LED akımı, yalıtılmış çıkış transistörünü sürer. Her iki taraf için ayrı toprak yolu gerekir."), q("OPTOKUPLOR"), {0, 2}};
    v << PartDef{q("tristor"), q("Tristör (SCR)"), blocks, q("TH"), PartDef::Block, {{q("A"), {-36, 0}}, {q("G"), {12, 24}}, {q("K"), {36, 0}}},
                 {model("EDU_SCR")}, q("Kapı akımıyla iletime geçer, anot akımı tutma değerinin altına inince söner."), q("TRISTOR"), {0, 1}};

    v << PartDef{q("zanahtar"), q("Zamanlı anahtar"), control, q("S"), PartDef::TimedSwitch, kHorizontal,
                 {choice("durum", "İlk durum", {{q("acik"), q("Açık (iletmez)")}, {q("kapali"), q("Kapalı (iletir)")}}),
                  number("an", "Değişme anı", "s", 1e-3, 0, 1e6), number("ron", "İletim direnci", "Ω", 10e-3, 1e-6, 1e6), number("roff", "Yalıtım direnci", "Ω", 1e9, 1, 1e15)},
                 q("Geçici rejimde verilen anda durum değiştirir. RC ve RL devrelerinde anahtarlama için kullanılır.")};
    const QVector<PinDef> fourPins{{q("1"), {36, -24}}, {q("2"), {36, 24}}, {q("c+"), {-36, -24}}, {q("c-"), {-36, 24}}};
    v << PartDef{q("ganahtar"), q("Gerilim denetimli anahtar"), control, q("S"), PartDef::VoltageSwitch, fourPins,
                 {number("esik", "Eşik gerilimi", "V", 2.5, -1e6, 1e6, "Denetim gerilimi bunun üstündeyken iletir."), number("ron", "İletim direnci", "Ω", 0.1, 1e-6, 1e6),
                  number("roff", "Yalıtım direnci", "Ω", 1e9, 1, 1e15)},
                 q("c+ ile c− arasındaki gerilim eşiği aşınca 1 ile 2 arasını bağlar.")};
    const QVector<PinDef> controlled{{q("+"), {36, -24}}, {q("-"), {36, 24}}, {q("c+"), {-36, -24}}, {q("c-"), {-36, 24}}};
    v << PartDef{q("vcvs"), q("Gerilim denetimli gerilim kaynağı"), control, q("E"), PartDef::Vcvs, controlled, {number("kazanc", "Kazanç", "", 10, -1e9, 1e9, "V/V")},
                 q("Çıkış gerilimi = kazanç · (c+ − c−).")};
    v << PartDef{q("vccs"), q("Gerilim denetimli akım kaynağı"), control, q("G"), PartDef::Vccs, controlled, {number("kazanc", "Geçiş iletkenliği", "S", 10e-3, -1e9, 1e9)},
                 q("Akım = gm · (c+ − c−), ok yönünde + ucundan − ucuna kaynağın içinden akar.")};
    v << PartDef{q("cccs"), q("Akım denetimli akım kaynağı"), control, q("F"), PartDef::Cccs, controlled, {number("kazanc", "Kazanç", "", 100, -1e9, 1e9, "A/A")},
                 q("Denetim akımı c+ ucundan girip c− ucundan çıkar. İki uç arası kısa devredir.")};
    v << PartDef{q("ccvs"), q("Akım denetimli gerilim kaynağı"), control, q("H"), PartDef::Ccvs, controlled, {number("kazanc", "Geçiş direnci", "Ω", 1e3, -1e12, 1e12)},
                 q("Çıkış gerilimi = rm · denetim akımı. c+ ile c− arası kısa devredir.")};

    v << PartDef{q("gnd"), q("Toprak"), meters, QString(), PartDef::Ground, kSingle, {},
                 q("Referans düğüm (0 V). Her devrede en az bir tane gerekir.")};
    v << PartDef{q("netlabel"), q("Net etiketi"), meters, QString(), PartDef::NetLabel, kSingle,
                 {text("ad", "Net adı", "NET", "Aynı adı taşıyan etiketler elektriksel olarak bağlıdır.")},
                 q("Nete ad verir. GND veya 0 adı referans düğüme bağlanır.")};
    v << PartDef{q("voltmeter"), q("Voltmetre"), meters, q("VM"), PartDef::Voltmeter, kVertical, {},
                 q("İdeal voltmetre. Devreyi yüklemez, + ve - uçları arasındaki gerilimi okur.")};
    v << PartDef{q("ammeter"), q("Ampermetre"), meters, q("AM"), PartDef::Ammeter, kHorizontal, {},
                 q("Seri bağlanır. Netliste 0 V gerilim kaynağı olarak girer, ok yönü pozitiftir.")};
    v << PartDef{q("probe"), q("Osiloskop probu"), meters, q("P"), PartDef::Probe, kSingle, {},
                 q("Bağlandığı netin toprağa göre gerilimini zaman grafiğine ekler.")};
    v << PartDef{q("note"), q("Açıklama metni"), meters, QString(), PartDef::None, {},
                 {text("metin", "Metin", "Açıklama")}, q("Elektriksel etkisi yoktur.")};
    return v;
}

ModelInfo edu(const char* name, const char* type, const char* params, const char* notes)
{
    ModelInfo m;
    m.name = QString::fromUtf8(name);
    m.type = QString::fromUtf8(type);
    m.text = QStringLiteral(".model %1 %2(%3)").arg(m.name, m.type, QString::fromUtf8(params));
    m.source = QStringLiteral("Devre Atölyesi, eğitim amaçlı genel parametreler");
    m.license = QStringLiteral("Projeyle birlikte dağıtılır, üçüncü taraf içeriği yoktur");
    m.verifiedOn = QStringLiteral("2026-12-17, ngspice 46");
    m.notes = QString::fromUtf8(notes);
    return m;
}

}

const PropertyDef* PartDef::prop(const QString& key) const
{
    for (const PropertyDef& p : props)
        if (p.key == key) return &p;
    return nullptr;
}

namespace Library {

const QVector<PartDef>& parts()
{
    static const QVector<PartDef> all = buildParts();
    return all;
}

const PartDef* part(const QString& id)
{
    static const QHash<QString, const PartDef*> index = [] {
        QHash<QString, const PartDef*> h;
        for (const PartDef& p : parts()) h.insert(p.id, &p);
        return h;
    }();
    return index.value(id.contains(u'|') ? id.section(u'|', 0, 0) : id);
}

const QVector<ModelInfo>& builtInModels()
{
    static const QVector<ModelInfo> models = QVector<ModelInfo>{
        edu("DEDU", "D", "IS=2n RS=0.5 N=1.8 CJO=8p M=0.33 VJ=0.7 BV=1000 IBV=10u",
            "Genel silisyum diyot. Belirli bir üretici parçasını temsil etmez."),
        edu("LED_KIRMIZI", "D", "IS=1e-18 RS=2 N=2 CJO=20p BV=5 IBV=10u",
            "10 mA dolayında yaklaşık 1,9 V ileri gerilim. Üretici parçası değildir."),
        edu("EDU_NPN", "NPN", "IS=1e-14 BF=100 VAF=100 IKF=0.1 CJE=20p CJC=10p TF=0.5n TR=50n",
            "Genel küçük sinyal NPN, 2N2222 doğrulaması değildir."),
        edu("EDU_PNP", "PNP", "IS=1e-14 BF=100 VAF=100 IKF=0.1 CJE=20p CJC=10p TF=0.5n TR=50n",
            "EDU_NPN modelinin PNP eşleniği."),
        edu("EDU_NMOS", "NMOS", "LEVEL=1 VTO=1 KP=100u LAMBDA=0.01",
            "Seviye 1 (Shichman-Hodges) kanal modeli, kapasiteler dahil değildir."),
        edu("EDU_PMOS", "PMOS", "LEVEL=1 VTO=-1 KP=40u LAMBDA=0.01",
            "Seviye 1 (Shichman-Hodges) kanal modeli, kapasiteler dahil değildir."),
    } + partModels();
    return models;
}

std::optional<ModelInfo> findModel(const Document& doc, const QString& name)
{
    for (const ModelInfo& m : builtInModels())
        if (m.name.compare(name, Qt::CaseInsensitive) == 0) return m;
    for (const UserModel& u : doc.userModels)
        if (u.name.compare(name, Qt::CaseInsensitive) == 0) {
            ModelInfo m;
            m.name = u.name;
            m.type = u.type;
            m.text = u.text;
            m.source = u.sourceUrl.isEmpty() ? u.sourceFile : u.sourceUrl;
            m.license = u.license;
            m.verifiedOn = u.verifiedOn;
            m.notes = u.notes;
            m.builtIn = false;
            return m;
        }
    return std::nullopt;
}

QVector<ModelInfo> modelsFor(const Document& doc, const QString& type)
{
    QVector<ModelInfo> out;
    for (const ModelInfo& m : builtInModels())
        if (m.type == type) out << m;
    for (const UserModel& u : doc.userModels)
        if (u.type == type) out << *findModel(doc, u.name);
    return out;
}

QString modelTypeOf(const PartDef& def) { return def.modelType; }

namespace {
const QVector<PartDef::Spice> kSources{PartDef::VDc, PartDef::IDc, PartDef::VSin, PartDef::VPulse, PartDef::Generator, PartDef::Mains, PartDef::ISin};
}

QVector<Component> sources(const Document& doc)
{
    QVector<Component> out;
    for (const Component& c : doc.components) {
        const PartDef* def = part(c.libraryId);
        if (def && kSources.contains(def->spice)) out << c;
    }
    return out;
}

QString sourceUnit(const Document& doc, const QString& componentId)
{
    const Component* c = doc.find(componentId);
    return c && (c->libraryId == u"idc" || c->libraryId == u"isin") ? QStringLiteral("A") : QStringLiteral("V");
}

namespace {

QString chooseSource(const Document& doc, const QString& wanted, const QStringList& order, const QString& except = {})
{
    const QVector<Component> all = sources(doc);
    for (const Component& c : all)
        if (c.id == wanted && c.id != except) return wanted;
    for (const QString& type : order)
        for (const Component& c : all)
            if (c.libraryId == type && c.id != except) return c.id;
    return {};
}

const QStringList kDcFirst{QStringLiteral("vdc"), QStringLiteral("idc"), QStringLiteral("vsin"), QStringLiteral("uretec"),
                           QStringLiteral("vpulse"), QStringLiteral("sebeke"), QStringLiteral("isin")};

}

QString sweepSource(const Document& doc)
{
    const AnalysisSettings& a = doc.analysis;
    if (a.type == AnalysisSettings::Ac)
        return chooseSource(doc, a.acSource, {QStringLiteral("vsin"), QStringLiteral("uretec"), QStringLiteral("sebeke"), QStringLiteral("isin"),
                                             QStringLiteral("vpulse"), QStringLiteral("vdc"), QStringLiteral("idc")});
    return chooseSource(doc, a.sweepSource, kDcFirst);
}

QString familySource(const Document& doc)
{
    return chooseSource(doc, doc.analysis.familySource, kDcFirst, sweepSource(doc));
}

Component create(Document& doc, const QString& spec, QPoint pos)
{
    Component c;
    c.id = doc.nextId(QLatin1Char('c'));
    c.libraryId = spec.section(u'|', 0, 0);
    c.pos = pos;
    const PartDef* def = part(spec);
    if (!def) return c;
    c.refdes = doc.nextRefdes(def->prefix);
    for (const PropertyDef& p : def->props) c.props.insert(p.key, p.initial);
    for (const QString& pair : spec.section(u'|', 1).split(u';', Qt::SkipEmptyParts)) {
        const QString key = pair.section(u'=', 0, 0), value = pair.section(u'=', 1);
        if (const PropertyDef* p = def->prop(key)) c.props[key] = p->kind == PropertyDef::Number ? PropertyValue::num(value.toDouble()) : PropertyValue::str(value);
    }
    return c;
}

double resistance(const Component& c)
{
    auto n = [&](const char* key) { return c.number(QString::fromLatin1(key)); };
    const PartDef* def = part(c.libraryId);
    if (!def) return 0;
    switch (def->spice) {
    case PartDef::Lamp: return n("gerilim") * n("gerilim") / n("guc");
    case PartDef::Thermistor: return n("r25") * std::exp(n("beta") * (1 / (n("sicaklik") + 273.15) - 1 / 298.15));
    case PartDef::Photoresistor: return n("r10") * std::pow(n("aydinlik") / 10, -n("gama"));
    default: return n("deger");
    }
}

QString valueLabel(const Component& c)
{
    const PartDef* def = part(c.libraryId);
    if (!def) return c.libraryId;
    auto value = [&c](const char* key, const char* unit) { return Units::format(c.number(QString::fromLatin1(key)), QString::fromUtf8(unit)); };
    switch (def->spice) {
    case PartDef::Resistor: return Units::format(c.number(QStringLiteral("deger")), kOhm);
    case PartDef::Capacitor: return Units::format(c.number(QStringLiteral("deger")), QStringLiteral("F"));
    case PartDef::Inductor: return Units::format(c.number(QStringLiteral("deger")), QStringLiteral("H"));
    case PartDef::VDc: return Units::format(c.number(QStringLiteral("deger")), QStringLiteral("V"));
    case PartDef::IDc: return Units::format(c.number(QStringLiteral("deger")), QStringLiteral("A"));
    case PartDef::VSin:
        return QStringLiteral("SIN %1 %2").arg(Units::format(c.number(QStringLiteral("genlik")), QStringLiteral("V")),
                                               Units::format(c.number(QStringLiteral("frekans")), QStringLiteral("Hz")));
    case PartDef::VPulse:
        return QStringLiteral("PULSE %1 / %2")
            .arg(Units::format(c.number(QStringLiteral("v1")), QStringLiteral("V")),
                 Units::format(c.number(QStringLiteral("v2")), QStringLiteral("V")));
    case PartDef::Zener: return Units::format(c.number(QStringLiteral("vz")), QStringLiteral("V"));
    case PartDef::Diode:
    case PartDef::Bjt:
    case PartDef::Mosfet:
    case PartDef::Photodiode:
    case PartDef::Bridge:
    case PartDef::Jfet:
    case PartDef::PowerMosfet:
    case PartDef::Block: return c.text(QStringLiteral("model"));
    case PartDef::Generator: {
        const PropertyDef* shape = def->prop(QStringLiteral("dalga"));
        QString name;
        for (const auto& [key, text] : shape->choices)
            if (key == c.text(shape->key)) name = text;
        return name + QStringLiteral(" %1 %2").arg(value("genlik", "V"), value("frekans", "Hz"));
    }
    case PartDef::Mains: return QStringLiteral("%1 AC %2").arg(value("etkin", "V"), value("frekans", "Hz"));
    case PartDef::ISin: return QStringLiteral("SIN %1 %2").arg(value("genlik", "A"), value("frekans", "Hz"));
    case PartDef::Battery: return value("gerilim", "V");
    case PartDef::Rail: return (c.number(QStringLiteral("gerilim")) > 0 ? QStringLiteral("+") : QString()) + value("gerilim", "V");
    case PartDef::Vcvs:
    case PartDef::Cccs: return QStringLiteral("×") + value("kazanc", "");
    case PartDef::Vccs: return value("kazanc", "S");
    case PartDef::Ccvs: return value("kazanc", "Ω");
    case PartDef::Potentiometer: return QStringLiteral("%1 · %%2").arg(value("deger", "Ω"), Units::format(c.number(QStringLiteral("konum")), QString(), 3).trimmed());
    case PartDef::Thermistor:
    case PartDef::Photoresistor: return Units::format(resistance(c), kOhm, 3);
    case PartDef::Lamp: return value("gerilim", "V") + u' ' + value("guc", "W");
    case PartDef::Transformer:
    case PartDef::TappedTransformer: return value("oran", "").trimmed() + QStringLiteral(" : 1");
    case PartDef::TimedSwitch:
        return QStringLiteral("t = %1 %2").arg(value("an", "s"), c.text(QStringLiteral("durum")) == u"kapali" ? QStringLiteral("açılır") : QStringLiteral("kapanır"));
    case PartDef::VoltageSwitch: return QStringLiteral("eşik ") + value("esik", "V");
    case PartDef::IdealOpamp: return QStringLiteral("İdeal");
    case PartDef::Switch:
        return c.text(QStringLiteral("durum")) == u"kapali" ? QStringLiteral("Kapalı") : QStringLiteral("Açık");
    case PartDef::NetLabel: return c.text(QStringLiteral("ad"));
    case PartDef::None: return c.text(QStringLiteral("metin"));
    default: return {};
    }
}

QString defaultValueLabel(const PartDef& def)
{
    Component c;
    c.libraryId = def.id;
    for (const PropertyDef& p : def.props) c.props.insert(p.key, p.initial);
    return def.spice == PartDef::None || def.spice == PartDef::NetLabel ? QString() : valueLabel(c);
}

QString validate(const PropertyDef& def, double value)
{
    if (def.kind != PropertyDef::Number) return {};
    if (value < def.minimum || (def.minimumExclusive && value <= def.minimum))
        return def.minimumExclusive
                   ? QStringLiteral("%1 sıfırdan büyük olmalı.").arg(def.label)
                   : QStringLiteral("%1 en az %2 olmalı.").arg(def.label, Units::format(def.minimum, def.unit));
    if (value > def.maximum)
        return QStringLiteral("%1 en çok %2 olabilir.").arg(def.label, Units::format(def.maximum, def.unit));
    return {};
}

QVector<UserModel> parseModelText(const QString& text, QStringList* rejected)
{
    static const QRegularExpression modelLine(QStringLiteral("^\\.model\\s+(\\S+)\\s+([A-Za-z]+)\\s*(.*)$"),
                                              QRegularExpression::CaseInsensitiveOption);
    static const QStringList supported{QStringLiteral("D"), QStringLiteral("NPN"), QStringLiteral("PNP"),
                                       QStringLiteral("NMOS"), QStringLiteral("PMOS"), QStringLiteral("NJF"), QStringLiteral("PJF"),
                                       QStringLiteral("VDMOS")};
    QStringList logical;
    for (const QString& raw : text.split(QRegularExpression(QStringLiteral("\\r?\\n")))) {
        const QString line = raw.trimmed();
        if (line.isEmpty() || line.startsWith(QLatin1Char('*')) || line.startsWith(QLatin1Char(';'))) continue;
        if (line.startsWith(QLatin1Char('+')) && !logical.isEmpty())
            logical.last() += QLatin1Char(' ') + line.mid(1).trimmed();
        else
            logical << line;
    }
    QVector<UserModel> out;
    for (const QString& line : logical) {
        const auto m = modelLine.match(line);
        const QString type = m.captured(2).toUpper();
        if (!m.hasMatch()) {
            if (rejected) *rejected << QStringLiteral("Desteklenmeyen satır: %1").arg(line.left(80));
        } else if (!supported.contains(type)) {
            if (rejected) *rejected << QStringLiteral("Desteklenmeyen model türü %1: %2").arg(type, m.captured(1));
        } else {
            UserModel u;
            u.name = m.captured(1);
            u.type = type != u"VDMOS" ? type : line.contains(QRegularExpression(QStringLiteral("\\bpchan\\b"), QRegularExpression::CaseInsensitiveOption)) ? QStringLiteral("VDMOSP")
                                                                                                                                                  : QStringLiteral("VDMOSN");
            u.text = QStringLiteral(".model %1 %2 %3").arg(u.name, type, m.captured(3)).trimmed();
            out << u;
        }
    }
    return out;
}

}
