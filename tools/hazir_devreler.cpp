#include "cizim.h"

#include <QLocale>

namespace {

QString q(const char* s) { return QString::fromUtf8(s); }

QStringList adimlar(std::initializer_list<const char*> l)
{
    QStringList out;
    for (const char* s : l) out << QString::fromUtf8(s);
    return out;
}

// Üst hat y = 14, toprak hattı y = 26 olan iki kapılı devre.
struct Kapi : Cizim {
    QString giris;

    explicit Kapi(const char* g) : Cizim(g) {}
    void basla(const char* tur)
    {
        giris = parca(tur, "V1", 22, 20, 0, {});
        etiket("IN", 22, 14, 2);
        tel({{22, 17}, {22, 14}});
        tel({{22, 23}, {22, 26}});
        iz(giris, 0);
    }
    void ust(int x1, int x2) { tel({{x1, 14}, {x2, 14}}); }
    QString seri(const char* tur, const char* ad, int x, int yon = 0) { return parca(tur, ad, x, 14, yon, {}); }
    QString dal(const char* tur, const char* ad, int x, int yon = 1)
    {
        tel({{x, 14}, {x, 17}});
        tel({{x, 23}, {x, 26}});
        return parca(tur, ad, x, 20, yon, {});
    }
    void dal2(const char* ustTur, const char* ustAd, int ustYon, const char* altTur, const char* altAd, int altYon, int x)
    {
        parca(ustTur, ustAd, x, 17, ustYon, {});
        parca(altTur, altAd, x, 23, altYon, {});
    }
    void bitir(int x, const QString& yuk)
    {
        tel({{22, 26}, {x, 26}});
        ekle("gnd", 31, 26);
        etiket("OUT", x + 5, 14);
        tel({{x, 14}, {x + 5, 14}});
        iz(yuk, 0);
    }
};

void besle(Cizim& c, int x, int y, double volt = 15)
{
    c.ekle("besleme", x, y - 3).props[QStringLiteral("gerilim")] = PropertyValue::num(volt);
    c.ekle("besleme", x, y + 3, 2).props[QStringLiteral("gerilim")] = PropertyValue::num(-volt);
}

void hat(Cizim& c, int x, int y, double volt) { c.ekle("besleme", x, y).props[QStringLiteral("gerilim")] = PropertyValue::num(volt); }

constexpr const char* kDog = "Doğrultucular";
constexpr const char* kKirp = "Kırpıcılar";
constexpr const char* kKenet = "Kenetleyiciler";
constexpr const char* kOp = "Opamp devreleri";
constexpr const char* kReg = "Regülatörler";
constexpr const char* kTr = "Transistör devreleri";
constexpr const char* kZam = "Zamanlayıcı ve güç denetimi";
constexpr const char* kFiltre = "Filtreler";
constexpr const char* kEgri = "Karakteristik eğrileri";

Cizim yarimDalgaNegatif()
{
    Kapi c(kDog);
    c.ders(q("Negatif yarım dalga doğrultucu"), q("Diyot yönünün çıkış kutbuna etkisi"), q("Diyot ters çevrildiğinde yalnız negatif yarım dalgaların yüke geçtiğini görün."),
           adimlar({"F5 ile çözün. V(OUT) pozitif yarım dalgalarda sıfırdır, en küçük değeri yaklaşık −11,3 V olur.",
                    "Ölçüm tablosunda V(OUT) ortalamasını okuyun. Yaklaşık −Vtepe / π beklenir.", "D1 elemanını R ile iki kez döndürün, çıkış pozitife döner."}));
    c.basla("vsin|genlik=12;frekans=50");
    c.ust(22, 28);
    c.seri("diode|model=1N4007", "D1", 31, 2);
    c.ust(34, 45);
    c.bitir(45, c.dal("res|deger=1000", "R1", 45));
    c.gecici(60e-3, 50e-6);
    return std::move(c);
}

Cizim yarimDalgaFiltreli()
{
    Kapi c(kDog);
    c.ders(q("Filtreli yarım dalga doğrultucu"), q("Dalgalanma gerilimi ve filtre kondansatörü"), q("Kondansatörün doğrultulmuş gerilimi nasıl düzelttiğini ve dalgalanmanın neye bağlı olduğunu ölçün."),
           adimlar({"F5 ile çözün ve ölçüm tablosunda V(OUT) için tepeden tepeye değeri okuyun.", "Dalgalanmayı ΔV ≈ I / (f · C) bağıntısıyla hesaplayıp karşılaştırın, f = 50 Hz.",
                    "C1 değerini 1000µ yapın, dalgalanma yarıya yaklaşır.", "R1 değerini 100 yapın, yük akımı arttıkça dalgalanma büyür."}));
    c.basla("vsin|genlik=12;frekans=50");
    c.ust(22, 28);
    c.seri("diode|model=1N4007", "D1", 31);
    c.ust(34, 48);
    c.dal("ecap|deger=470e-6", "C1", 40);
    c.bitir(48, c.dal("res|deger=470", "R1", 48));
    c.gecici(100e-3, 50e-6);
    return std::move(c);
}

void sebekeTrafo(Cizim& c, const char* trafo)
{
    c.parca("sebeke", "V1", 16, 20, 0, {});
    c.parca(trafo, "T1", 25, 20, 0, {});
    c.tel({{16, 17}, {16, 15}, {21, 15}, {21, 18}, {22, 18}});
    c.tel({{16, 23}, {16, 25}, {21, 25}, {21, 22}, {22, 22}});
    c.ekle("gnd", 16, 25);
}

Cizim ortaUclu()
{
    Cizim c(kDog);
    c.ders(q("Orta uçlu tam dalga doğrultucu"), q("İki diyotlu tam dalga doğrultma"), q("Trafonun ters fazlı iki yarım sargısının sırayla yükü beslediğini izleyin."),
           adimlar({"F5 ile çözün. Çıkışta 100 Hz'lik tam dalga görülür, frekansı ölçüm tablosundan okuyun.", "Her diyotun iletimdeyken yalnız bir gerilim düşümü oluşturduğunu kontrol edin.",
                    "Kesimdeki diyota gelen en büyük ters gerilimi hesaplayın. Tepe gerilimin yaklaşık iki katıdır."}));
    sebekeTrafo(c, "trafo3|oran=19");
    c.parca("diode|model=1N4007", "D1", 34, 17, 0, {});
    c.parca("diode|model=1N4007", "D2", 34, 23, 0, {});
    c.tel({{28, 17}, {31, 17}});
    c.tel({{28, 23}, {31, 23}});
    c.tel({{28, 20}, {30, 20}});
    c.ekle("gnd", 30, 20);
    c.tel({{37, 17}, {40, 17}, {40, 23}, {37, 23}});
    c.tel({{40, 17}, {54, 17}});
    const QString r = c.parca("res|deger=1000", "R1", 48, 23, 1, {});
    c.tel({{48, 17}, {48, 20}});
    c.ekle("gnd", 48, 26);
    c.etiket("OUT", 54, 17);
    c.etiket("A", 28, 17, 3);
    c.iz(c.d.components[1].id, 2);
    c.iz(r, 0);
    c.gecici(60e-3, 50e-6);
    return c;
}

Cizim kopru(bool negatif)
{
    Cizim c(kDog);
    if (negatif)
        c.ders(q("Negatif çıkışlı köprü doğrultucu"), q("Köprü çıkışının kutbunu değiştirme"), q("Köprünün + ucu toprağa bağlandığında çıkışın negatif olduğunu görün."),
               adimlar({"F5 ile çözün. V(OUT) sıfırdan yaklaşık −15,6 V'a iner.", "Köprüyü pozitif çıkışlı devreyle karşılaştırın, yalnız + ve − uçlarının yeri değişmiştir."}));
    else
        c.ders(q("Köprü tam dalga doğrultucu"), q("Dört diyotlu tam dalga doğrultma"), q("Her yarım dalgada iki diyotun iletime geçtiğini ve çıkışın iki diyot düşümü kadar azaldığını ölçün."),
               adimlar({"F5 ile çözün. Çıkış tepesi, sekonder tepesinden iki diyot düşümü kadar küçüktür.", "Ölçüm tablosunda çıkış frekansının 100 Hz olduğunu doğrulayın.",
                        "R1 elemanına paralel 1000µ elektrolitik kondansatör ekleyin ve dalgalanmayı okuyun."}));
    sebekeTrafo(c, "trafo|oran=19");
    c.parca("kopru", "BR1", 38, 20, negatif ? 2 : 0, {});
    c.tel({{28, 18}, {28, 15}, {38, 15}, {38, 17}});
    c.tel({{28, 22}, {28, 25}, {38, 25}, {38, 23}});
    c.tel({{41, 20}, {44, 20}, {44, 14}, {58, 14}});
    c.tel({{35, 20}, {33, 20}, {33, 28}, {52, 28}, {52, 24}});
    const QString r = c.parca("res|deger=1000", "R1", 52, 21, 1, {});
    c.tel({{52, 14}, {52, 18}});
    c.ekle("gnd", 44, 28);
    c.etiket("OUT", 58, 14);
    c.iz(r, 0);
    c.gecici(60e-3, 50e-6);
    return c;
}

Cizim simetrik()
{
    Cizim c(kDog);
    c.ders(q("Simetrik besleme"), q("Orta uçlu trafo ve köprüyle ± gerilim"), q("Opamp devreleri için gereken pozitif ve negatif gerilimi aynı trafodan elde edin."),
           adimlar({"F5 ile çözün. ARTI yaklaşık +16 V, EKSI yaklaşık −16 V olur.", "R1 değerini 100 yapın. Yalnız pozitif hattaki dalgalanma artar.",
                    "Çıkışlara LM7812 ve LM7912 ekleyerek sabit ±12 V elde edin."}));
    sebekeTrafo(c, "trafo3|oran=19");
    c.parca("kopru", "BR1", 38, 20, 0, {});
    c.tel({{28, 17}, {28, 15}, {38, 15}, {38, 17}});
    c.tel({{28, 23}, {28, 25}, {38, 25}, {38, 23}});
    c.tel({{28, 20}, {30, 20}});
    c.ekle("gnd", 30, 20);
    c.tel({{41, 20}, {44, 20}, {44, 14}, {62, 14}});
    c.tel({{35, 20}, {33, 20}, {33, 28}, {62, 28}});
    c.tel({{48, 21}, {62, 21}});
    c.ekle("gnd", 62, 21);
    for (int x : {48, 56}) {
        c.tel({{x, 20}, {x, 21}});
        c.tel({{x, 21}, {x, 22}});
    }
    c.parca("ecap|deger=1000e-6", "C1", 48, 17, 1, {});
    c.parca("ecap|deger=1000e-6", "C2", 48, 25, 1, {});
    const QString a = c.parca("res|deger=470", "R1", 56, 17, 1, {}), b = c.parca("res|deger=470", "R2", 56, 25, 1, {});
    c.etiket("ARTI", 62, 14);
    c.etiket("EKSI", 62, 28);
    c.iz(a, 0);
    c.iz(b, 1);
    c.gecici(100e-3, 50e-6);
    return c;
}

Cizim katlayici()
{
    Kapi c(kDog);
    c.ders(q("Gerilim katlayıcı"), q("Kenetleyici ve tepe dedektörünün birleşimi"), q("12 V tepe değerli kaynaktan yaklaşık 22,5 V doğru gerilim elde edin."),
           adimlar({"F5 ile çözün. Çıkışın birkaç periyotta 2 · Vtepe − 2 · VD değerine yükseldiğini izleyin.", "X noktasının kenetlenmiş bir sinüs olduğunu görün.",
                    "R1 değerini 1k yapın. Yük akımı arttıkça çıkış düşer ve dalgalanır."}));
    c.basla("vsin|genlik=12;frekans=50");
    c.ust(22, 28);
    c.seri("ecap|deger=100e-6", "C1", 31, 2);
    c.ust(34, 41);
    c.etiket("X", 36, 14, 3);
    const QString d = c.dal("diode|model=1N4007", "D1", 38, 3);
    c.seri("diode|model=1N4007", "D2", 44);
    c.ust(47, 57);
    c.dal("ecap|deger=100e-6", "C2", 50);
    c.iz(d, 1);
    c.bitir(57, c.dal("res|deger=10000", "R1", 57));
    c.gecici(300e-3, 100e-6);
    return std::move(c);
}

Cizim seriKirpici(bool pozitif)
{
    Kapi c(kKirp);
    if (pozitif)
        c.ders(q("Seri pozitif kırpıcı"), q("Pozitif yarım dalganın kesilmesi"), q("Yüke seri diyotun pozitif yarım dalgayı geçirmediğini görün."),
               adimlar({"F5 ile çözün. V(OUT) en büyük değeri sıfırdır, negatif tepe bir diyot düşümü kadar küçüktür.", "V1 genliğini 0,5 V yapın. Diyot hiç iletime geçmez, çıkış sıfır kalır."}));
    else
        c.ders(q("Seri negatif kırpıcı"), q("Negatif yarım dalganın kesilmesi"), q("Yüke seri diyotun negatif yarım dalgayı geçirmediğini görün."),
               adimlar({"F5 ile çözün. V(OUT) en küçük değeri sıfırdır.", "Pozitif tepedeki diyot düşümünü ölçüm imleçleriyle okuyun."}));
    c.basla("vsin|genlik=10;frekans=1000");
    c.ust(22, 28);
    c.seri("diode|model=1N4148", "D1", 31, pozitif ? 2 : 0);
    c.ust(34, 42);
    c.bitir(42, c.dal("res|deger=1000", "R1", 42));
    c.gecici(3e-3, 2e-6);
    return std::move(c);
}

Cizim paralelKirpici(bool pozitif, bool ongerilim)
{
    Kapi c(kKirp);
    const QString ad = q(pozitif ? "pozitif" : "negatif");
    if (ongerilim)
        c.ders(QStringLiteral("Öngerilimli paralel %1 kırpıcı").arg(ad), q("Kırpma düzeyinin kaynakla ayarlanması"), q("Diyota seri bağlı 3 V kaynağın kırpma düzeyini nasıl kaydırdığını ölçün."),
               adimlar({pozitif ? "F5 ile çözün. Çıkış yaklaşık 3 + 0,6 = 3,6 V'ta kesilir." : "F5 ile çözün. Çıkış yaklaşık −3 − 0,6 = −3,6 V'ta kesilir.", "V2 değerini 5 yapın ve yeni kırpma düzeyini önceden hesaplayın.",
                        "R1 değerini küçültün. Diyot akımı artar, kırpma düzeyi biraz kayar."}));
    else
        c.ders(QStringLiteral("Paralel %1 kırpıcı").arg(ad), q("Diyotun yüke paralel kullanımı"), q("Diyot iletime geçtiğinde çıkışın bir diyot düşümünde sabitlendiğini görün."),
               adimlar({pozitif ? "F5 ile çözün. V(OUT) en büyük değeri yaklaşık 0,7 V'tur." : "F5 ile çözün. V(OUT) en küçük değeri yaklaşık −0,7 V'tur.",
                        "Kesilmeyen yarım dalgada çıkışın R1 ve R2 bölücüsüne uyduğunu doğrulayın.", "D1 yerine 1N5819 Schottky diyot koyun, kırpma düzeyi düşer."}));
    c.basla("vsin|genlik=10;frekans=1000");
    c.ust(22, 28);
    c.seri("res|deger=1000", "R1", 31);
    c.ust(34, 48);
    if (ongerilim) c.dal2("diode|model=1N4148", "D1", pozitif ? 1 : 3, "vdc|deger=3", "V2", pozitif ? 0 : 2, 40);
    else c.dal("diode|model=1N4148", "D1", 40, pozitif ? 1 : 3);
    c.bitir(48, c.dal("res|deger=10000", "R2", 48));
    c.gecici(3e-3, 2e-6);
    return std::move(c);
}

Cizim ciftKirpici(bool zenerli)
{
    Kapi c(kKirp);
    if (zenerli)
        c.ders(q("Zener diyotlu çift taraflı kırpıcı"), q("Ters seri bağlı iki Zener"), q("Öngerilim kaynağı kullanmadan iki yönde kırpma yapın."),
               adimlar({"F5 ile çözün. Çıkış yaklaşık ±(VZ + VD) = ±5,8 V'ta kesilir.", "D2 Zener gerilimini 3,3 V yapın. Yalnız bir yöndeki düzey değişir, hangisi olduğunu açıklayın."}));
    else
        c.ders(q("Çift taraflı kırpıcı"), q("İki öngerilimli diyotla sınırlama"), q("Sinüs işaretini +3,6 V ile −3,6 V arasında sınırlayın."),
               adimlar({"F5 ile çözün. Çıkışın iki düzey arasında kaldığını ölçüm tablosundan okuyun.", "V2 ve V3 değerlerini farklı yapıp simetrik olmayan kırpma elde edin.",
                        "V1 genliğini 3 V yapın. Kırpma ortadan kalkar."}));
    c.basla("vsin|genlik=10;frekans=1000");
    c.ust(22, 28);
    c.seri("res|deger=1000", "R1", 31);
    const int son = zenerli ? 48 : 56;
    c.ust(34, son);
    if (zenerli) {
        c.dal2("zener|vz=5.1;iz=0.005;rz=35", "D1", 3, "zener|vz=5.1;iz=0.005;rz=35", "D2", 1, 40);
    } else {
        c.dal2("diode|model=1N4148", "D1", 1, "vdc|deger=3", "V2", 0, 40);
        c.dal2("diode|model=1N4148", "D2", 3, "vdc|deger=3", "V3", 2, 48);
    }
    c.bitir(son, c.dal("res|deger=10000", "R2", son));
    c.gecici(3e-3, 2e-6);
    return std::move(c);
}

Cizim kenetleyici(bool pozitif, bool ongerilim)
{
    Kapi c(kKenet);
    const QString ad = q(pozitif ? "Pozitif" : "Negatif");
    if (ongerilim)
        c.ders(QStringLiteral("Öngerilimli %1 kenetleyici").arg(QLocale(QLocale::Turkish).toLower(ad)), q("Kenetleme düzeyinin ayarlanması"), q("Diyota seri 3 V kaynağın işaretin kenetlendiği düzeyi nasıl değiştirdiğini ölçün."),
               adimlar({pozitif ? "F5 ile çözün. İşaretin en küçük değeri yaklaşık 3 − 0,6 = 2,4 V olur." : "F5 ile çözün. İşaretin en büyük değeri yaklaşık 3 + 0,6 = 3,6 V olur.",
                        "Tepeden tepeye değerin girişle aynı kaldığını ölçüm tablosundan doğrulayın.", "V2 değerini −3 yapın ve yeni düzeyi önceden hesaplayın."}));
    else
        c.ders(ad + q(" kenetleyici"), q("İşarete doğru gerilim ekleme"), q("Kondansatörün tepe gerilimine dolarak işareti biçimini bozmadan kaydırdığını görün."),
               adimlar({pozitif ? "F5 ile çözün. İşaret yaklaşık −0,6 V ile +19,4 V arasında salınır." : "F5 ile çözün. İşaret yaklaşık −19,4 V ile +0,6 V arasında salınır.",
                        "Tepeden tepeye değerin girişle aynı (20 V) olduğunu ölçüm tablosundan doğrulayın.", "R1 değerini 1k yapın. Zaman sabiti periyoda yaklaşınca işaret bozulur."}));
    c.basla("vsin|genlik=10;frekans=1000");
    c.ust(22, 28);
    c.seri("ecap|deger=1e-6", "C1", 31, pozitif ? 2 : 0);
    c.ust(34, 48);
    if (ongerilim) c.dal2("diode|model=1N4148", "D1", pozitif ? 3 : 1, "vdc|deger=3", "V2", 0, 40);
    else c.dal("diode|model=1N4148", "D1", 40, pozitif ? 3 : 1);
    c.bitir(48, c.dal("res|deger=100000", "R1", 48));
    c.gecici(8e-3, 4e-6);
    return std::move(c);
}

// Opamp merkezi (40, 20). Çıkış OUT etiketine ve yüke gider.
struct Opamp : Cizim {
    explicit Opamp(const char* g = kOp) : Cizim(g) {}
    QString giris(const char* tur, const char* ad, int x, int ustY, int hedefX, const char* etiketi = "IN")
    {
        const QString id = parca(tur, ad, x, ustY + 3, 0, {});
        ekle("gnd", x, ustY + 6);
        tel({{x, ustY}, {hedefX, ustY}});
        if (etiketi) etiket(etiketi, x, ustY, 2);
        return id;
    }
    void govde(const char* tur, double volt = 15)
    {
        parca(tur, "U1", 40, 20, 0, {});
        besle(*this, 40, 20, volt);
    }
    void cikis(const char* yuk = "res|deger=10000")
    {
        tel({{43, 20}, {55, 20}});
        const QString r = parca(yuk, "RL", 50, 24, 1, {});
        tel({{50, 20}, {50, 21}});
        ekle("gnd", 50, 27);
        etiket("OUT", 55, 20);
        iz(r, 0);
    }
    void artiToprak()
    {
        tel({{37, 21}, {35, 21}, {35, 24}});
        ekle("gnd", 35, 24);
    }
    // Eksi girişle çıkış arasındaki eleman.
    void geriBesleme(const char* tur, const char* ad, int y = 13)
    {
        parca(tur, ad, 40, y, 0, {});
        tel({{36, 19}, {36, y}, {37, y}});
        tel({{43, y}, {46, y}, {46, 20}});
    }
};

Cizim eviren()
{
    Opamp c;
    c.ders(q("Eviren yükselteç"), q("Negatif geri besleme ve kapalı çevrim kazancı"), q("Kazancın yalnız iki direncin oranıyla belirlendiğini gözleyin."),
           adimlar({"F5 ile çözün. Çıkış, girişin −RF / R1 = −10 katıdır ve ters fazlıdır.", "V1 genliğini 2 V yapın. Çıkış yaklaşık ±14 V'ta kırpılır, nedenini besleme gerilimiyle açıklayın.",
                    "Frekansı 100k yapın. LM741'in yükselme hızı (0,5 V/µs) çıkışı üçgene çevirir.", "U1 modelini TL072 yapıp 100 kHz'te karşılaştırın."}));
    c.iz(c.giris("vsin|genlik=0.5;frekans=1000", "V1", 24, 19, 28), 0);
    c.parca("res|deger=1000", "R1", 31, 19, 0, {});
    c.tel({{34, 19}, {37, 19}});
    c.govde("opamp|model=LM741");
    c.geriBesleme("res|deger=10000", "RF");
    c.artiToprak();
    c.cikis();
    c.gecici(3e-3, 2e-6);
    return std::move(c);
}

Cizim evirmeyen()
{
    Opamp c;
    c.ders(q("Evirmeyen yükselteç"), q("Yüksek giriş dirençli yükselteç"), q("Girişi yüklemeden 1 + RF / R1 = 11 kat kazanç elde edin."),
           adimlar({"F5 ile çözün. Çıkış girişle aynı fazdadır ve 11 katıdır.", "Multimetreyle U1'in + ve − uçları arasındaki gerilimi ölçün. Birkaç mV olmalıdır.",
                    "Frekans analizine geçip −3 dB noktasını okuyun. Kazanç bant çarpımı / 11 değerine yakındır."}));
    c.iz(c.giris("vsin|genlik=0.5;frekans=1000", "V1", 22, 21, 37), 0);
    c.govde("opamp|model=LM741");
    c.tel({{36, 19}, {37, 19}});
    c.geriBesleme("res|deger=10000", "RF");
    c.parca("res|deger=1000", "R1", 32, 15, 0, {});
    c.tel({{35, 15}, {36, 15}});
    c.tel({{29, 15}, {28, 15}});
    c.ekle("gnd", 28, 15);
    c.cikis();
    c.gecici(3e-3, 2e-6);
    c.d.analysis.acStop = 10e6;
    return std::move(c);
}

Cizim izleyici()
{
    Opamp c;
    c.ders(q("Gerilim izleyici"), q("Tampon devre"), q("100 kΩ iç dirençli bir kaynağın 1 kΩ yükü gerilim kaybetmeden sürmesini sağlayın."),
           adimlar({"F5 ile çözün. V(OUT) ile V(IN) üst üste biner.", "RL elemanını doğrudan RS çıkışına bağlasaydınız çıkış kaç volt olurdu, bölücü bağıntısıyla hesaplayın.",
                    "U1 modelini LM741 yapın. Giriş akımı RS üzerinde birkaç mV hata oluşturur."}));
    c.iz(c.giris("vsin|genlik=2;frekans=1000", "V1", 22, 21, 26), 0);
    c.parca("res|deger=100000", "RS", 29, 21, 0, {});
    c.tel({{32, 21}, {37, 21}});
    c.govde("opamp|model=TL072");
    c.tel({{37, 19}, {36, 19}, {36, 14}, {46, 14}, {46, 20}});
    c.cikis("res|deger=1000");
    c.gecici(3e-3, 2e-6);
    return std::move(c);
}

Cizim toplayici()
{
    Opamp c;
    c.ders(q("Eviren toplayıcı"), q("İşaretlerin ağırlıklı toplanması"), q("Bir sinüs ile bir doğru gerilimi toplayıp ters çevirin."),
           adimlar({"F5 ile çözün. Çıkış −(V1 + V2) olur, 1 V genlikli sinüs −2 V çevresinde salınır.", "R2 değerini 5k yapın. V2'nin ağırlığı iki katına çıkar."}));
    c.iz(c.giris("vsin|genlik=1;frekans=1000", "V1", 24, 19, 28), 0);
    c.giris("vdc|deger=2", "V2", 14, 15, 28, nullptr);
    c.parca("res|deger=10000", "R1", 31, 19, 0, {});
    c.parca("res|deger=10000", "R2", 31, 15, 0, {});
    c.tel({{34, 19}, {37, 19}});
    c.tel({{34, 15}, {36, 15}});
    c.govde("opamp|model=LM741");
    c.geriBesleme("res|deger=10000", "RF", 11);
    c.artiToprak();
    c.cikis();
    c.gecici(3e-3, 2e-6);
    return std::move(c);
}

Cizim fark()
{
    Opamp c;
    c.ders(q("Fark yükselteci"), q("Ortak işaretin bastırılması"), q("İki girişin farkını alıp iki kat büyütün."),
           adimlar({"F5 ile çözün. OUT = (RF / R1) · (V2 − V1) = 2 · 1,5 = 3 V olur.", "V1 ve V2 değerlerini 1 V artırın. Fark değişmediği için çıkış aynı kalır.",
                    "R4 değerini 18k yapın. Dirençler eşleşmeyince ortak işaret çıkışa sızar."}));
    c.giris("vdc|deger=1", "V1", 18, 19, 28, nullptr);
    c.giris("vdc|deger=2.5", "V2", 24, 23, 28, nullptr);
    c.parca("res|deger=10000", "R1", 31, 19, 0, {});
    c.parca("res|deger=10000", "R3", 31, 23, 0, {});
    c.tel({{34, 19}, {37, 19}});
    c.tel({{34, 23}, {36, 23}, {36, 21}, {37, 21}});
    c.parca("res|deger=20000", "R4", 36, 27, 1, {});
    c.tel({{36, 23}, {36, 24}});
    c.ekle("gnd", 36, 30);
    c.govde("opamp|model=OP07");
    c.geriBesleme("res|deger=20000", "RF");
    c.cikis();
    return std::move(c);
}

Cizim integral()
{
    Opamp c;
    c.ders(q("İntegral alıcı"), q("Kare dalgadan üçgen dalga"), q("Kondansatörlü geri beslemenin girişin integralini aldığını görün."),
           adimlar({"F5 ile çözün. Kare dalga girişte çıkış üçgendir. Eğimi V / (R1 · C1) = 10 V/ms olur.", "C1 değerini 20n yapın, üçgenin genliği yarıya iner.",
                    "RF doğru gerilimde kazancı sınırlar. Silerseniz ofset gerilimi çıkışı zamanla doymaya götürür."}));
    c.iz(c.giris("uretec|dalga=kare;genlik=1;frekans=1000", "V1", 24, 19, 28), 0);
    c.parca("res|deger=10000", "R1", 31, 19, 0, {});
    c.tel({{34, 19}, {37, 19}});
    c.govde("opamp|model=TL072");
    c.geriBesleme("cap|deger=10e-9", "C1");
    c.parca("res|deger=470000", "RF", 40, 7, 0, {});
    c.tel({{36, 13}, {36, 7}, {37, 7}});
    c.tel({{43, 7}, {46, 7}, {46, 13}});
    c.artiToprak();
    c.cikis();
    c.gecici(50e-3, 10e-6);
    return std::move(c);
}

Cizim turev()
{
    Opamp c;
    c.ders(q("Türev alıcı"), q("Üçgen dalgadan kare dalga"), q("Giriş kondansatörünün işaretin değişim hızını çıkışa taşıdığını görün."),
           adimlar({"F5 ile çözün. Üçgen girişte çıkış kare dalgadır, genliği RF · C1 · dV/dt ≈ 1,9 V olur.", "Frekansı 2k yapın. Eğim iki katına çıktığı için çıkış da iki katına çıkar.",
                    "RS yüksek frekans kazancını sınırlar. Silerseniz çıkışta çınlama görülür."}));
    c.iz(c.giris("uretec|dalga=ucgen;genlik=1;frekans=1000", "V1", 20, 19, 24), 0);
    c.parca("cap|deger=10e-9", "C1", 27, 19, 0, {});
    c.parca("res|deger=1000", "RS", 33, 19, 0, {});
    c.tel({{36, 19}, {37, 19}});
    c.govde("opamp|model=TL072");
    c.geriBesleme("res|deger=47000", "RF");
    c.artiToprak();
    c.cikis();
    c.gecici(4e-3, 2e-6);
    return std::move(c);
}

Cizim karsilastirici()
{
    Opamp c;
    c.ders(q("Gerilim karşılaştırıcı"), q("Açık kollektör çıkış ve referans gerilimi"), q("Sinüs işaretini 2,5 V referansla karşılaştırıp kare dalgaya çevirin."),
           adimlar({"F5 ile çözün. Giriş 2,5 V'un üstündeyken OUT 5 V'a çıkar.", "R2 değerini 2k2 yapın. Referans düşer, darbe genişler.",
                    "R3 elemanını silin. Açık kollektör çıkış çekme direnci olmadan yüksek düzeye çıkamaz."}));
    const QString in = c.giris("vsin|genlik=2;frekans=1000;ofset=2.5", "V1", 18, 21, 37);
    c.parca("res|deger=10000", "R1", 30, 13, 1, {});
    c.parca("res|deger=10000", "R2", 25, 16, 0, {});
    hat(c, 30, 10, 5);
    c.tel({{28, 16}, {30, 16}, {36, 16}, {36, 19}, {37, 19}});
    c.ekle("gnd", 22, 16);
    c.parca("karsilastirici|model=LM393", "U1", 40, 20, 0, {});
    hat(c, 40, 17, 5);
    c.ekle("gnd", 40, 23);
    const QString r = c.parca("res|deger=4700", "R3", 46, 14, 1, {});
    hat(c, 46, 11, 5);
    c.tel({{46, 17}, {46, 20}});
    c.tel({{43, 20}, {52, 20}});
    c.etiket("OUT", 52, 20);
    c.iz(in, 0);
    c.iz(r, 1);
    c.gecici(3e-3, 2e-6);
    return std::move(c);
}

Cizim schmitt()
{
    Opamp c;
    c.ders(q("Schmitt tetikleyici"), q("Pozitif geri besleme ve histerezis"), q("Yükselen ve düşen işaretin farklı eşiklerde anahtarladığını ölçün."),
           adimlar({"F5 ile çözün. Eşikler ±Vdoyma · R2 / (R1 + R2) ≈ ±4,4 V'tur.", "Ölçüm imleçleriyle çıkışın değiştiği andaki giriş gerilimlerini okuyun.",
                    "R2 değerini 4k7 yapın. Histerezis daralır."}));
    c.iz(c.giris("vsin|genlik=10;frekans=100", "V1", 24, 19, 37), 0);
    c.govde("opamp|model=LM741");
    c.tel({{37, 21}, {36, 21}, {36, 28}, {37, 28}});
    c.parca("res|deger=22000", "R1", 40, 28, 0, {});
    c.tel({{43, 28}, {46, 28}, {46, 20}});
    c.parca("res|deger=10000", "R2", 36, 32, 1, {});
    c.tel({{36, 28}, {36, 29}});
    c.ekle("gnd", 36, 35);
    c.cikis();
    c.gecici(30e-3, 20e-6);
    return std::move(c);
}

Cizim hassasDogrultucu()
{
    Opamp c;
    c.ders(q("Hassas doğrultucu"), q("Diyot eşiğinin geri beslemeyle yok edilmesi"), q("Tek başına diyotun geçiremeyeceği 0,2 V genlikli işareti doğrultun."),
           adimlar({"F5 ile çözün. Çıkış, girişin pozitif yarım dalgasını gerilim düşümü olmadan izler.", "Opamp çıkışını grafiğe ekleyin. Diyot düşümünü opampın karşıladığını görün.",
                    "Frekansı 20k yapın. Opampın doymadan çıkması zaman aldığı için çıkış bozulur."}));
    c.iz(c.giris("vsin|genlik=0.2;frekans=100", "V1", 24, 21, 37), 0);
    c.govde("opamp|model=TL072");
    c.parca("diode|model=1N4148", "D1", 48, 20, 0, {});
    c.tel({{43, 20}, {45, 20}});
    c.tel({{37, 19}, {36, 19}, {36, 13}, {52, 13}, {52, 20}});
    c.tel({{51, 20}, {60, 20}});
    const QString r = c.parca("res|deger=10000", "RL", 56, 24, 1, {});
    c.tel({{56, 20}, {56, 21}});
    c.ekle("gnd", 56, 27);
    c.etiket("OUT", 60, 20);
    c.iz(r, 0);
    c.gecici(30e-3, 20e-6);
    return std::move(c);
}

Cizim sallenKey()
{
    Cizim c(kFiltre);
    c.ders(q("Sallen-Key alçak geçiren filtre"), q("İkinci dereceden aktif filtre"), q("Butterworth cevabını RC filtreyle karşılaştırın."),
           adimlar({"F5 ile çözün. Kesim frekansı 1 / (2π · R · √(C1 · C2)) ≈ 1,13 kHz olur.", "Kesimden sonra eğimin dekat başına −40 dB olduğunu ölçüm imleçleriyle okuyun.",
                    "C1 değerini 100n yapın. Kesim frekansı düşer ve bu frekansta tepe oluşur."}));
    c.parca("vsin|genlik=1;frekans=1000", "V1", 20, 24, 0, {});
    c.ekle("gnd", 20, 27);
    c.etiket("IN", 20, 21, 2);
    c.tel({{20, 21}, {25, 21}});
    c.parca("res|deger=10000", "R1", 28, 21, 0, {});
    c.tel({{31, 21}, {33, 21}});
    c.parca("res|deger=10000", "R2", 36, 21, 0, {});
    c.tel({{39, 21}, {43, 21}});
    c.parca("cap|deger=10e-9", "C2", 41, 25, 1, {});
    c.tel({{41, 21}, {41, 22}});
    c.ekle("gnd", 41, 28);
    c.parca("cap|deger=20e-9", "C1", 38, 13, 0, {});
    c.tel({{32, 21}, {32, 13}, {35, 13}});
    c.tel({{41, 13}, {52, 13}, {52, 20}});
    c.tel({{43, 19}, {42, 19}, {42, 13}});
    c.parca("opamp|model=TL072", "U1", 46, 20, 0, {});
    besle(c, 46, 20);
    c.tel({{49, 20}, {60, 20}});
    const QString r = c.parca("res|deger=10000", "RL", 56, 24, 1, {});
    c.tel({{56, 20}, {56, 21}});
    c.ekle("gnd", 56, 27);
    c.etiket("OUT", 60, 20);
    c.iz(r, 0);
    c.d.analysis.type = AnalysisSettings::Ac;
    c.d.analysis.acStop = 100e3;
    return c;
}

Cizim yuksekGeciren()
{
    Kapi c(kFiltre);
    c.ders(q("RC yüksek geçiren filtre"), q("Alçak frekansların bastırılması"), q("Kesim frekansının altında kazancın dekat başına 20 dB düştüğünü görün."),
           adimlar({"F5 ile çözün. Kesim frekansı 1 / (2π · R1 · C1) ≈ 1,59 kHz'tir.", "Kesimde fazın +45° olduğunu ölçüm imleciyle doğrulayın."}));
    c.basla("vsin|genlik=1;frekans=1000");
    c.d.traces.clear();
    c.ust(22, 28);
    c.seri("cap|deger=100e-9", "C1", 31);
    c.ust(34, 42);
    c.bitir(42, c.dal("res|deger=1000", "R1", 42));
    c.d.analysis.type = AnalysisSettings::Ac;
    return std::move(c);
}

Cizim bantGeciren()
{
    Kapi c(kFiltre);
    c.ders(q("RLC bant geçiren filtre"), q("Seri rezonans ve kalite faktörü"), q("Rezonans frekansını ve bant genişliğini grafikten okuyun."),
           adimlar({"F5 ile çözün. Rezonans 1 / (2π · √(L · C)) ≈ 5,03 kHz'tir ve kazanç burada 0 dB'dir.", "−3 dB noktaları arasındaki farkı R / (2π · L) ≈ 1,59 kHz ile karşılaştırın.",
                    "R1 değerini 30 yapın. Bant daralır, kalite faktörü artar."}));
    c.basla("vsin|genlik=1;frekans=5000");
    c.d.traces.clear();
    c.ust(22, 28);
    c.seri("ind|deger=10e-3", "L1", 31);
    c.ust(34, 36);
    c.seri("cap|deger=100e-9", "C1", 39);
    c.ust(42, 50);
    c.bitir(50, c.dal("res|deger=100", "R1", 50));
    c.d.analysis.type = AnalysisSettings::Ac;
    c.d.analysis.acStart = 100;
    c.d.analysis.acStop = 100e3;
    c.d.analysis.acPoints = 200;
    return std::move(c);
}

Cizim lm7805()
{
    Kapi c(kReg);
    c.ders(q("7805 ile sabit +5 V"), q("Tümleşik regülatör ve giriş dalgalanması"), q("Girişteki 4 V'luk dalgalanmanın çıkışa yansımadığını ölçün."),
           adimlar({"F5 ile çözün. Giriş 10 V ile 14 V arasında değişirken çıkış 5 V kalır.", "V1 ofsetini 8 yapın. Giriş 7 V'un altına indiğinde çıkış da düşer.",
                    "Regülatörde harcanan gücü (VGİRİŞ − 5) · I ile hesaplayın."}));
    c.basla("vsin|genlik=2;frekans=100;ofset=12");
    c.ust(22, 31);
    c.dal("cap|deger=330e-9", "C1", 28);
    c.parca("regulator|model=LM7805", "U1", 34, 14, 0, {});
    c.tel({{34, 17}, {34, 26}});
    c.ust(37, 48);
    c.dal("cap|deger=100e-9", "C2", 41);
    c.bitir(48, c.dal("res|deger=50", "R1", 48));
    c.gecici(30e-3, 20e-6);
    return std::move(c);
}

Cizim lm317()
{
    Kapi c(kReg);
    c.ders(q("LM317 ile ayarlı regülatör"), q("Çıkışın iki dirençle belirlenmesi"), q("1,25 V'luk iç referanstan istenen çıkış gerilimini elde edin."),
           adimlar({"F5 ile çözün. OUT = 1,25 · (1 + R2 / R1) + 50 µA · R2 ≈ 7,56 V olur.", "R2 değerini 2k yapın ve yeni çıkışı hesaplayın.",
                    "R1 uçları arasındaki gerilimin her zaman 1,25 V olduğunu multimetreyle doğrulayın."}));
    c.basla("vsin|genlik=1;frekans=100;ofset=14");
    c.ust(22, 31);
    c.parca("ayarli|model=LM317", "U1", 34, 14, 0, {});
    c.tel({{34, 17}, {34, 18}, {37, 18}});
    c.parca("res|deger=240", "R1", 40, 18, 0, {});
    c.tel({{43, 18}, {43, 14}});
    c.parca("res|deger=1200", "R2", 34, 22, 1, {});
    c.tel({{34, 18}, {34, 19}});
    c.tel({{34, 25}, {34, 26}});
    c.ust(37, 50);
    c.bitir(50, c.dal("res|deger=100", "RL", 50));
    c.gecici(30e-3, 20e-6);
    return std::move(c);
}

Cizim seriRegulator()
{
    Kapi c(kReg);
    c.ders(q("Transistörlü seri regülatör"), q("Zener akımının transistörle büyütülmesi"), q("Zener diyotun tek başına veremeyeceği yük akımını transistörle sağlayın."),
           adimlar({"F5 ile çözün. Çıkış VZ − VBE ≈ 11,3 V'tur.", "Q1 baz akımını yük akımıyla karşılaştırın, oran transistörün akım kazancıdır.", "RL değerini 50 yapın. Çıkışın çok az düştüğünü görün."}));
    c.basla("vsin|genlik=2;frekans=100;ofset=18");
    c.ust(22, 31);
    c.parca("npn|model=BD139-16", "Q1", 34, 16, 3, {});
    c.parca("res|deger=390", "R1", 28, 17, 1, {});
    c.tel({{28, 20}, {34, 20}, {34, 19}});
    c.parca("zener|vz=12;iz=0.005;rz=20", "D1", 34, 23, 3, {});
    c.ust(37, 46);
    c.bitir(46, c.dal("res|deger=100", "RL", 46));
    c.gecici(30e-3, 20e-6);
    return std::move(c);
}

// Sinyal kaynağı, kuplaj kondansatörü ve kontrol ucu (33, 20)'de olan üç uçlu eleman.
QString sinyal(Cizim& c, const char* kaynak)
{
    const QString v = c.parca(kaynak, "V1", 16, 23, 0, {});
    c.ekle("gnd", 16, 26);
    c.etiket("IN", 16, 20, 2);
    c.tel({{16, 20}, {21, 20}});
    c.parca("cap|deger=10e-6", "C1", 24, 20, 0, {});
    c.tel({{27, 20}, {33, 20}});
    return v;
}

Cizim emiterIzleyici()
{
    Cizim c(kTr);
    c.ders(q("Emiter izleyici"), q("Ortak kollektörlü tampon"), q("Gerilim kazancı 1'e yakın, çıkış direnci düşük devreyi inceleyin."),
           adimlar({"F5 ile çözün. Çıkış girişle aynı fazda ve neredeyse aynı genliktedir.", "RL değerini 100 yapın. Genlik az değişir, çıkış direnci küçüktür.",
                    "Emiter gerilimini baz geriliminden 0,65 V küçük bulduğunuzu kontrol edin."}));
    const QString v = sinyal(c, "vsin|genlik=1;frekans=1000");
    c.parca("npn|model=2N3904", "Q1", 36, 20, 0, {});
    c.parca("res|deger=47000", "R1", 30, 16, 1, {});
    c.parca("res|deger=56000", "R2", 30, 24, 1, {});
    c.parca("res|deger=2200", "RE", 38, 27, 1, {});
    c.parca("cap|deger=100e-6", "C2", 44, 23, 0, {});
    const QString r = c.parca("res|deger=1000", "RL", 50, 26, 1, {});
    c.tel({{30, 19}, {30, 20}});
    c.tel({{30, 20}, {30, 21}});
    c.tel({{38, 15}, {38, 17}});
    c.tel({{38, 23}, {38, 24}});
    c.tel({{38, 23}, {41, 23}});
    c.tel({{47, 23}, {54, 23}});
    hat(c, 30, 13, 12);
    hat(c, 38, 15, 12);
    c.ekle("gnd", 30, 27);
    c.ekle("gnd", 38, 30);
    c.ekle("gnd", 50, 29);
    c.etiket("OUT", 54, 23);
    c.iz(v, 0);
    c.iz(r, 0);
    c.gecici(5e-3, 5e-6);
    return c;
}

Cizim jfetYukseltec()
{
    Cizim c(kTr);
    c.ders(q("JFET'li ortak kaynaklı yükselteç"), q("Kendinden kutuplama"), q("Kaynak direncinin JFET'i negatif geçit gerilimiyle nasıl kutupladığını görün."),
           adimlar({"F5 ile çözün. Çıkış ters fazlıdır ve girişten yaklaşık 10 kat büyüktür.", "Çalışma noktası analizine geçip VGS ve ID değerlerini okuyun, Shockley bağıntısıyla karşılaştırın.",
                    "CS elemanını silin. Kazanç düşer, nedenini açıklayın."}));
    const QString v = sinyal(c, "vsin|genlik=0.05;frekans=1000");
    c.parca("njf|model=2N5457", "J1", 36, 20, 0, {});
    c.parca("res|deger=1e6", "RG", 30, 24, 1, {});
    c.parca("res|deger=5600", "RD", 38, 13, 1, {});
    c.parca("res|deger=1000", "RS", 38, 27, 1, {});
    c.parca("ecap|deger=100e-6", "CS", 44, 27, 1, {});
    c.parca("cap|deger=1e-6", "C2", 45, 16, 0, {});
    const QString r = c.parca("res|deger=100000", "RL", 52, 20, 1, {});
    c.tel({{30, 20}, {30, 21}});
    c.tel({{38, 16}, {38, 17}});
    c.tel({{38, 16}, {42, 16}});
    c.tel({{48, 16}, {56, 16}});
    c.tel({{52, 16}, {52, 17}});
    c.tel({{38, 23}, {38, 24}});
    c.tel({{38, 24}, {44, 24}});
    hat(c, 38, 10, 15);
    c.ekle("gnd", 30, 27);
    c.ekle("gnd", 38, 30);
    c.ekle("gnd", 44, 30);
    c.ekle("gnd", 52, 23);
    c.etiket("OUT", 56, 16);
    c.iz(v, 0);
    c.iz(r, 0);
    c.gecici(5e-3, 5e-6);
    return c;
}

QString surucu(Cizim& c, const char* kaynak, const char* direnc)
{
    const QString v = c.parca(kaynak, "V1", 20, 27, 0, {});
    c.ekle("gnd", 20, 30);
    c.etiket("IN", 20, 24, 2);
    c.tel({{20, 24}, {25, 24}});
    c.parca(direnc, "R1", 28, 24, 0, {});
    c.tel({{31, 24}, {33, 24}});
    c.ekle("gnd", 38, 27);
    return v;
}

Cizim roleSurucu()
{
    Cizim c(kTr);
    c.ders(q("MOSFET ile röle sürme"), q("Endüktif yük ve serbest geçiş diyotu"), q("Bobin akımı kesilirken diyotun MOSFET'i aşırı gerilimden koruduğunu görün."),
           adimlar({"F5 ile çözün. MOSFET kesime giderken OUT yalnız bir diyot düşümü kadar 12 V'un üstüne çıkar.", "Bobin akımının üstel arttığını ve L / R zaman sabitini okuyun.",
                    "D1 elemanını silin. OUT, MOSFET'in kırılma gerilimine (100 V) kadar fırlar."}));
    const QString v = surucu(c, "vpulse|v1=0;v2=10;gecikme=1e-3;genislik=5e-3;periyot=10e-3", "res|deger=100");
    c.parca("nguc|model=IRF540N", "M1", 36, 24, 0, {});
    c.parca("res|deger=60", "RB", 38, 11, 1, {});
    const QString l = c.parca("ind|deger=50e-3", "L1", 38, 17, 1, {});
    c.tel({{38, 20}, {38, 21}});
    c.parca("diode|model=1N4007", "D1", 46, 14, 3, {});
    c.tel({{38, 8}, {46, 8}, {46, 11}});
    c.tel({{46, 17}, {46, 20}, {38, 20}});
    c.tel({{46, 20}, {52, 20}});
    hat(c, 38, 8, 12);
    c.etiket("OUT", 52, 20);
    c.iz(v, 0);
    c.iz(l, 1);
    c.iz(l, 0, TraceSpec::Current);
    c.gecici(20e-3, 10e-6);
    return c;
}

Cizim darlington()
{
    Cizim c(kTr);
    c.ders(q("Darlington ile lamba sürme"), q("Yüksek akım kazancı"), q("Birkaç mA'lik baz akımıyla 1 A'e yakın yük akımını anahtarlayın."),
           adimlar({"F5 ile çözün. Lamba akımını ve baz akımını ölçüm tablosundan okuyup oranlayın.", "Doymadaki VCE değerini okuyun. Darlington'da tek transistörden büyüktür, yaklaşık 0,8 V.",
                    "Q1 yerine 2N3904 koyun ve lambanın neden tam yanmadığını açıklayın."}));
    const QString v = surucu(c, "vpulse|v1=0;v2=5;gecikme=1e-3;genislik=5e-3;periyot=10e-3", "res|deger=1000");
    c.parca("darln|model=TIP120", "Q1", 36, 24, 0, {});
    const QString la = c.parca("lamba|gerilim=12;guc=10", "LA1", 38, 16, 1, {});
    c.tel({{38, 19}, {38, 21}});
    c.tel({{38, 20}, {46, 20}});
    hat(c, 38, 13, 12);
    c.etiket("OUT", 46, 20);
    c.iz(v, 0);
    c.iz(la, 1);
    c.iz(la, 0, TraceSpec::Current);
    c.gecici(20e-3, 10e-6);
    return c;
}

Cizim akimAynasi()
{
    Cizim c(kTr);
    c.ders(q("Akım aynası"), q("Eşlenmiş transistörlerle akım kopyalama"), q("Referans akımının çıkış koluna kopyalandığını ölçün."),
           adimlar({"F5 ile çözün. Referans akımı (12 − VBE) / R1 ≈ 1,13 mA'dir, çıkış akımını bununla karşılaştırın.", "RL değerini 1k ve 8k yapın. Akım az değişir, farkın nedeni Early etkisidir.",
                    "RL değerini 15k yapın. Q2 doymaya girer ve ayna çalışmaz."}));
    c.parca("npn|model=2N3904", "Q1", 34, 20, 0, {});
    c.d.components.last().mirrored = true;
    c.parca("npn|model=2N3904", "Q2", 44, 20, 0, {});
    c.parca("res|deger=10000", "R1", 32, 12, 1, {});
    const QString r = c.parca("res|deger=4700", "RL", 46, 12, 1, {});
    c.tel({{37, 20}, {41, 20}});
    c.tel({{32, 15}, {32, 17}});
    c.tel({{32, 16}, {39, 16}, {39, 20}});
    c.tel({{46, 15}, {46, 17}});
    c.tel({{46, 16}, {52, 16}});
    hat(c, 32, 9, 12);
    hat(c, 46, 9, 12);
    c.ekle("gnd", 32, 23);
    c.ekle("gnd", 46, 23);
    c.etiket("OUT", 52, 16);
    c.iz(r, 1);
    return c;
}

Cizim farkCifti()
{
    Cizim c(kTr);
    c.ders(q("Transistörlü fark yükselteci"), q("Emiterleri ortak transistör çifti"), q("Opampların giriş katını oluşturan devrenin kazancını ölçün."),
           adimlar({"F5 ile çözün. Çıkış genliğini girişe bölerek kazancı bulun, gm · RC / 2 ile karşılaştırın.", "Çalışma noktası analizinde iki kollektör akımının eşit olduğunu doğrulayın.",
                    "V1 genliğini 100 mV yapın. Çift yaklaşık ±50 mV'un üstünde sınırlamaya girer."}));
    const QString v = c.parca("vsin|genlik=0.005;frekans=1000", "V1", 24, 23, 0, {});
    c.ekle("gnd", 24, 26);
    c.etiket("IN", 24, 20, 2);
    c.tel({{24, 20}, {29, 20}});
    c.parca("npn|model=2N3904", "Q1", 32, 20, 0, {});
    c.parca("npn|model=2N3904", "Q2", 48, 20, 0, {});
    c.d.components.last().mirrored = true;
    c.parca("res|deger=10000", "RC1", 34, 12, 1, {});
    const QString r = c.parca("res|deger=10000", "RC2", 46, 12, 1, {});
    c.parca("res|deger=10000", "RE", 40, 28, 1, {});
    c.tel({{34, 15}, {34, 17}});
    c.tel({{46, 15}, {46, 17}});
    c.tel({{34, 23}, {34, 25}, {46, 25}, {46, 23}});
    c.tel({{51, 20}, {53, 20}, {53, 22}});
    c.tel({{46, 16}, {54, 16}});
    hat(c, 34, 9, 12);
    hat(c, 46, 9, 12);
    c.ekle("besleme|gerilim=-12", 40, 31, 2);
    c.ekle("gnd", 53, 22);
    c.etiket("OUT", 54, 16);
    c.iz(v, 0);
    c.iz(r, 1);
    c.gecici(4e-3, 4e-6);
    return c;
}

Cizim cmos()
{
    Cizim c(kTr);
    c.ders(q("CMOS evirici"), q("Gerilim geçiş eğrisi"), q("Mantık kapılarının temel devresinde giriş ile çıkış arasındaki ilişkiyi çizin."),
           adimlar({"F5 ile çözün. Yatay eksen giriş, düşey eksen çıkış gerilimidir.", "Çıkışın girişe eşit olduğu noktayı (anahtarlama eşiği) ölçüm imleciyle okuyun.",
                    "M1 kanal genişliğini 250µ yapın. İki transistör dengelenir ve eşik 2,5 V'a yaklaşır."}));
    c.parca("vdc|deger=0", "V1", 22, 22, 0, {});
    c.ekle("gnd", 22, 25);
    c.etiket("IN", 22, 19, 2);
    c.tel({{22, 19}, {30, 19}});
    c.tel({{33, 15}, {30, 15}, {30, 23}, {33, 23}});
    c.parca("pmos", "M1", 36, 15, 0, {});
    const QString m = c.parca("nmos", "M2", 36, 23, 0, {});
    c.tel({{38, 18}, {38, 20}});
    c.tel({{38, 19}, {46, 19}});
    hat(c, 38, 12, 5);
    c.ekle("gnd", 38, 26);
    c.etiket("OUT", 46, 19);
    c.iz(m, 0);
    c.d.analysis.type = AnalysisSettings::DcSweep;
    c.d.analysis.sweepStep = 0.02;
    return c;
}

void ic555(Cizim& c)
{
    c.parca("ne555", "U1", 40, 22, 0, {});
    c.tel({{38, 16}, {38, 13}});
    c.tel({{42, 16}, {42, 14}, {38, 14}});
    hat(c, 38, 13, 9);
    c.tel({{38, 28}, {38, 30}});
    c.ekle("gnd", 38, 30);
    c.parca("cap|deger=10e-9", "C2", 42, 32, 1, {});
    c.tel({{42, 28}, {42, 29}});
    c.ekle("gnd", 42, 35);
    const QString r = c.parca("res|deger=1000", "RL", 50, 26, 1, {});
    c.tel({{45, 22}, {55, 22}});
    c.tel({{50, 22}, {50, 23}});
    c.ekle("gnd", 50, 29);
    c.etiket("OUT", 55, 22);
    c.iz(r, 0);
}

Cizim astable()
{
    Cizim c(kZam);
    c.ders(q("555 ile kare dalga üreteci"), q("Kararsız çalışma"), q("İki direnç ve bir kondansatörle belirlenen frekansı hesaplayıp ölçün."),
           adimlar({"F5 ile çözün. Frekansı ölçüm tablosundan okuyun, 1,44 / ((RA + 2 · RB) · C1) ≈ 139 Hz ile karşılaştırın.", "Kondansatör geriliminin besleme geriliminin 1/3'ü ile 2/3'ü arasında gidip geldiğini görün.",
                    "RB değerini 10k yapın. Frekans düşer, doluluk oranı %50'ye yaklaşır."}));
    c.parca("res|deger=1000", "RA", 28, 15, 1, {});
    hat(c, 28, 12, 9);
    c.tel({{28, 18}, {28, 20}, {35, 20}});
    c.parca("res|deger=4700", "RB", 28, 23, 1, {});
    c.tel({{28, 26}, {32, 26}, {32, 24}, {35, 24}});
    c.tel({{32, 24}, {32, 22}, {35, 22}});
    const QString k = c.parca("cap|deger=1e-6", "C1", 28, 30, 1, {});
    c.tel({{28, 26}, {28, 27}});
    c.ekle("gnd", 28, 33);
    ic555(c);
    c.iz(k, 0);
    c.gecici(40e-3, 20e-6);
    return c;
}

Cizim monostable()
{
    Cizim c(kZam);
    c.ders(q("555 ile tek darbe üreteci"), q("Tek kararlı çalışma"), q("Kısa bir tetikleme darbesinden sabit süreli bir darbe üretin."),
           adimlar({"F5 ile çözün. Darbe süresi 1,1 · RA · C1 ≈ 11 ms'dir, ölçüm imleçleriyle doğrulayın.", "C1 değerini 220n yapın ve süreyi yeniden hesaplayın."}));
    const QString v = c.parca("vpulse|v1=9;v2=0;gecikme=2e-3;genislik=1e-4;periyot=1", "V1", 20, 33, 0, {});
    c.parca("res|deger=100000", "RA", 28, 15, 1, {});
    hat(c, 28, 12, 9);
    c.tel({{28, 18}, {28, 20}, {35, 20}});
    c.tel({{32, 20}, {32, 22}, {35, 22}});
    const QString k = c.parca("cap|deger=100e-9", "C1", 28, 24, 1, {});
    c.tel({{28, 20}, {28, 21}});
    c.ekle("gnd", 28, 27);
    c.ekle("gnd", 20, 36);
    c.etiket("IN", 20, 30, 2);
    c.tel({{20, 30}, {33, 30}, {33, 24}, {35, 24}});
    ic555(c);
    c.iz(v, 0);
    c.iz(k, 0);
    c.gecici(20e-3, 10e-6);
    return c;
}

Cizim tristor()
{
    Cizim c(kZam);
    c.ders(q("Tristörle faz denetimi"), q("Tetikleme açısı ve ortalama güç"), q("Tetikleme anını değiştirerek lambaya giden gücü ayarlayın."),
           adimlar({"F5 ile çözün. Tristör tetiklenene kadar yalıtır, akım sıfırlanınca kendiliğinden söner.", "Ölçüm tablosunda P(LA1) ortalamasını okuyun.",
                    "V2 gecikmesini 2m ve 7m yapıp gücün nasıl değiştiğini karşılaştırın."}));
    const QString v = c.parca("sebeke|etkin=24", "V1", 22, 20, 0, {});
    c.etiket("IN", 22, 14, 2);
    c.tel({{22, 17}, {22, 14}, {28, 14}});
    const QString la = c.parca("lamba|gerilim=24;guc=10", "LA1", 31, 14, 0, {});
    c.tel({{34, 14}, {46, 14}});
    const QString t = c.parca("tristor", "TH1", 42, 20, 1, {});
    c.tel({{42, 14}, {42, 17}});
    c.tel({{22, 23}, {22, 30}, {42, 30}, {42, 23}});
    c.parca("vpulse|v1=0;v2=5;gecikme=4e-3;genislik=1e-4;periyot=20e-3", "V2", 29, 24, 0, {});
    c.parca("res|deger=220", "RG", 35, 21, 0, {});
    c.tel({{29, 21}, {32, 21}});
    c.tel({{38, 21}, {40, 21}});
    c.tel({{29, 27}, {29, 30}});
    c.ekle("gnd", 35, 30);
    c.etiket("OUT", 46, 14);
    c.iz(v, 0);
    c.iz(t, 0);
    c.iz(la, 0, TraceSpec::Current);
    c.gecici(60e-3, 20e-6);
    return c;
}

Cizim opto()
{
    Cizim c(kZam);
    c.ders(q("Optokuplörle yalıtılmış çıkış"), q("Işıkla işaret aktarma"), q("Giriş ile çıkış arasında elektriksel bağ olmadan işaret aktarın."),
           adimlar({"F5 ile çözün. Giriş 5 V iken çıkış sıfıra iner, devre işareti tersler.", "LED akımını (5 − 1,1) / R1 hesabıyla karşılaştırın.", "R1 değerini 10k yapın. LED akımı yetmez, çıkış tam inmez."}));
    const QString v = c.parca("vpulse|v1=0;v2=5;gecikme=1e-4;genislik=5e-4;periyot=1e-3", "V1", 22, 22, 0, {});
    c.ekle("gnd", 22, 25);
    c.etiket("IN", 22, 19, 2);
    c.tel({{22, 19}, {25, 19}});
    c.parca("res|deger=470", "R1", 28, 19, 0, {});
    c.tel({{31, 19}, {33, 19}});
    c.parca("opto", "U1", 36, 20, 0, {});
    c.tel({{33, 21}, {31, 21}, {31, 25}});
    c.ekle("gnd", 31, 25);
    c.tel({{39, 21}, {41, 21}, {41, 25}});
    c.ekle("gnd", 41, 25);
    c.tel({{39, 19}, {50, 19}});
    const QString r = c.parca("res|deger=4700", "R2", 45, 15, 1, {});
    c.tel({{45, 18}, {45, 19}});
    hat(c, 45, 12, 12);
    c.etiket("OUT", 50, 19);
    c.iz(v, 0);
    c.iz(r, 1);
    c.gecici(3e-3, 2e-6);
    return c;
}

Cizim mosfetEgrileri()
{
    Cizim c(kEgri);
    c.ders(q("MOSFET çıkış eğrileri"), q("ID-VDS eğri ailesi"), q("Geçit gerilimi arttıkça kanal akımının nasıl büyüdüğünü çizin."),
           adimlar({"F5 ile çözün. Her eğri bir geçit gerilimine aittir.", "Doyma bölgesinde akımın (VGS − VTH)² ile orantılı arttığını iki eğriyi oranlayarak sınayın."}));
    c.parca("vdc|deger=3", "VGS", 24, 23, 0, {});
    const QString m = c.parca("nguc|model=2N7000", "M1", 36, 20, 0, {});
    c.parca("vdc|deger=5", "VDS", 50, 20, 0, {});
    c.ekle("gnd", 31, 30);
    c.etiket("OUT", 56, 12);
    c.tel({{24, 20}, {33, 20}});
    c.tel({{38, 17}, {38, 12}, {56, 12}});
    c.tel({{50, 12}, {50, 17}});
    c.tel({{24, 26}, {24, 30}, {50, 30}, {50, 23}});
    c.tel({{38, 23}, {38, 30}});
    c.iz(m, 0, TraceSpec::Current);
    AnalysisSettings& a = c.d.analysis;
    a.type = AnalysisSettings::DcSweep;
    a.sweepSource = c.d.components[2].id;
    a.familySource = c.d.components[0].id;
    a.sweepStop = 10;
    a.sweepStep = 0.05;
    a.family = true;
    a.familyStart = 2.5;
    a.familyStop = 4.5;
    a.familyStep = 0.5;
    return c;
}

Cizim jfetEgrisi()
{
    Cizim c(kEgri);
    c.ders(q("JFET geçiş eğrisi"), q("ID-VGS ve Shockley bağıntısı"), q("Geçit gerilimiyle akımın karesel değişimini çizin."),
           adimlar({"F5 ile çözün. VGS = 0 için okunan akım IDSS, akımın sıfırlandığı gerilim kısılma gerilimidir.", "ID = IDSS · (1 − VGS / VP)² bağıntısını VGS = −1 V için sınayın."}));
    c.parca("vdc|deger=0", "VGS", 24, 23, 0, {});
    const QString j = c.parca("njf|model=2N5457", "J1", 36, 20, 0, {});
    c.parca("vdc|deger=15", "VDS", 50, 20, 0, {});
    c.ekle("gnd", 31, 30);
    c.etiket("OUT", 56, 12);
    c.tel({{24, 20}, {33, 20}});
    c.tel({{38, 17}, {38, 12}, {56, 12}});
    c.tel({{50, 12}, {50, 17}});
    c.tel({{24, 26}, {24, 30}, {50, 30}, {50, 23}});
    c.tel({{38, 23}, {38, 30}});
    c.iz(j, 0, TraceSpec::Current);
    AnalysisSettings& a = c.d.analysis;
    a.type = AnalysisSettings::DcSweep;
    a.sweepSource = c.d.components[0].id;
    a.sweepStart = -3;
    a.sweepStop = 0;
    a.sweepStep = 0.02;
    return c;
}

Cizim diyotKarsilastirma()
{
    Cizim c(kEgri);
    c.ders(q("Diyot türlerinin karşılaştırılması"), q("Silisyum, Schottky ve germanyum"), q("Aynı gerilimde üç farklı diyotun akımlarını yan yana çizin."),
           adimlar({"F5 ile çözün. Schottky (BAT85) ve germanyum (1N34A) diyotlar silisyumdan çok daha düşük gerilimde iletir.", "Her diyot için 1 mA akımdaki gerilimi ölçüm imleciyle okuyun."}));
    c.parca("vdc|deger=0.3", "V1", 22, 20, 0, {});
    c.tel({{22, 17}, {22, 14}, {50, 14}});
    c.tel({{22, 23}, {22, 26}, {50, 26}});
    const char* turler[] = {"diode|model=1N4148", "schottky|model=BAT85", "diode|model=1N34A"};
    const char* adlar[] = {"D1", "D2", "D3"};
    for (int i = 0; i < 3; ++i) {
        const int x = 32 + 9 * i;
        c.iz(c.parca(turler[i], adlar[i], x, 20, 1, {}), 0, TraceSpec::Current);
        c.tel({{x, 14}, {x, 17}});
        c.tel({{x, 23}, {x, 26}});
    }
    c.ekle("gnd", 27, 26);
    c.etiket("OUT", 50, 14);
    c.tel({{50, 26}, {50, 23}});
    c.tel({{50, 14}, {50, 17}});
    AnalysisSettings& a = c.d.analysis;
    a.type = AnalysisSettings::DcSweep;
    a.sweepStop = 0.6;
    a.sweepStep = 2e-3;
    return c;
}

Cizim zenerEgrisi()
{
    Cizim c(kEgri);
    c.ders(q("Zener diyot eğrisi"), q("İleri ve ters bölge"), q("5,1 V Zener diyotun ileri iletimini ve ters kırılmasını aynı grafikte görün."),
           adimlar({"F5 ile çözün. Sağda ileri iletim, solda yaklaşık −5,1 V'ta kırılma vardır.", "Kırılma bölgesinde iki nokta arasındaki ΔV / ΔI oranından dinamik direnci bulun."}));
    c.parca("vdc|deger=1", "V1", 24, 20, 0, {});
    const QString d = c.parca("zener|vz=5.1;iz=0.005;rz=35", "D1", 36, 20, 1, {});
    c.etiket("OUT", 42, 14);
    c.ekle("gnd", 30, 26);
    c.tel({{24, 17}, {24, 14}, {42, 14}});
    c.tel({{36, 14}, {36, 17}});
    c.tel({{24, 23}, {24, 26}, {36, 26}, {36, 23}});
    c.iz(d, 0, TraceSpec::Current);
    AnalysisSettings& a = c.d.analysis;
    a.type = AnalysisSettings::DcSweep;
    a.sweepStart = -5.6;
    a.sweepStop = 0.9;
    a.sweepStep = 0.01;
    return c;
}

}

std::vector<std::pair<const char*, Cizim>> hazirDevreler()
{
    return {{"11-yarim-dalga-negatif", yarimDalgaNegatif()},
            {"12-yarim-dalga-filtreli", yarimDalgaFiltreli()},
            {"13-tam-dalga-orta-uclu", ortaUclu()},
            {"14-kopru-pozitif", kopru(false)},
            {"15-kopru-negatif", kopru(true)},
            {"16-simetrik-besleme", simetrik()},
            {"17-gerilim-katlayici", katlayici()},
            {"18-seri-pozitif-kirpici", seriKirpici(true)},
            {"19-seri-negatif-kirpici", seriKirpici(false)},
            {"20-paralel-pozitif-kirpici", paralelKirpici(true, false)},
            {"21-paralel-negatif-kirpici", paralelKirpici(false, false)},
            {"22-ongerilimli-pozitif-kirpici", paralelKirpici(true, true)},
            {"23-ongerilimli-negatif-kirpici", paralelKirpici(false, true)},
            {"24-cift-tarafli-kirpici", ciftKirpici(false)},
            {"25-zener-kirpici", ciftKirpici(true)},
            {"26-pozitif-kenetleyici", kenetleyici(true, false)},
            {"27-negatif-kenetleyici", kenetleyici(false, false)},
            {"28-ongerilimli-pozitif-kenetleyici", kenetleyici(true, true)},
            {"29-ongerilimli-negatif-kenetleyici", kenetleyici(false, true)},
            {"30-opamp-eviren", eviren()},
            {"31-opamp-evirmeyen", evirmeyen()},
            {"32-opamp-izleyici", izleyici()},
            {"33-opamp-toplayici", toplayici()},
            {"34-opamp-fark", fark()},
            {"35-opamp-integral", integral()},
            {"36-opamp-turev", turev()},
            {"37-karsilastirici", karsilastirici()},
            {"38-schmitt-tetikleyici", schmitt()},
            {"39-hassas-dogrultucu", hassasDogrultucu()},
            {"40-sallen-key", sallenKey()},
            {"41-rc-yuksek-geciren", yuksekGeciren()},
            {"42-rlc-bant-geciren", bantGeciren()},
            {"43-lm7805", lm7805()},
            {"44-lm317", lm317()},
            {"45-transistorlu-regulator", seriRegulator()},
            {"46-emiter-izleyici", emiterIzleyici()},
            {"47-jfet-yukseltec", jfetYukseltec()},
            {"48-mosfet-role", roleSurucu()},
            {"49-darlington-lamba", darlington()},
            {"50-akim-aynasi", akimAynasi()},
            {"51-fark-cifti", farkCifti()},
            {"52-cmos-evirici", cmos()},
            {"53-555-kare-dalga", astable()},
            {"54-555-tek-darbe", monostable()},
            {"55-tristor-faz-denetimi", tristor()},
            {"56-optokuplor", opto()},
            {"57-mosfet-egrileri", mosfetEgrileri()},
            {"58-jfet-egrisi", jfetEgrisi()},
            {"59-diyot-karsilastirma", diyotKarsilastirma()},
            {"60-zener-egrisi", zenerEgrisi()}};
}
