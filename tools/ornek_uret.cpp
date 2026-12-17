// examples klasöründeki ders devrelerini üretir: ornek_uret <klasör>
#include "cizim.h"
#include "persist/ProjectFile.h"

#include <QCoreApplication>
#include <QDir>
#include <cstdio>

namespace {

Cizim bolucu()
{
    Cizim c;
    c.ders(QStringLiteral("Gerilim bölücü"), QStringLiteral("Seri dirençler ve gerilim bölme"),
           QStringLiteral("12 V kaynağın iki eşit dirençle nasıl bölündüğünü ölçün ve Ohm kanunuyla karşılaştırın."),
           {QStringLiteral("F5 ile çözün. OUT gerilimi ve VM1 voltmetresi 6 V göstermelidir."),
            QStringLiteral("R2 değerini 20k yapın. Beklenen değer 12 · 20 / (10 + 20) = 8 V."),
            QStringLiteral("Multimetreyi DC A moduna alıp I(R1) dalını seçin, akımı 12 V / (R1 + R2) hesabıyla karşılaştırın."),
            QStringLiteral("Multimetreyi Ω moduna alın. OUT ile toprak arasında R1 ve R2'nin paralel eşdeğeri okunur.")});
    c.parca("vdc", "V1", 24, 20, 0, {{"deger", 12}});
    c.parca("res", "R1", 33, 14, 0, {{"deger", 10e3}});
    c.parca("res", "R2", 42, 20, 1, {{"deger", 10e3}});
    c.parca("voltmeter", "VM1", 50, 20, 0, {});
    c.etiket("IN", 24, 14, 2);
    c.etiket("OUT", 54, 14);
    c.ekle("gnd", 33, 26);
    c.tel({{24, 17}, {24, 14}, {30, 14}});
    c.tel({{36, 14}, {54, 14}});
    c.tel({{42, 14}, {42, 17}});
    c.tel({{50, 14}, {50, 17}});
    c.tel({{24, 23}, {24, 26}, {50, 26}, {50, 23}});
    c.tel({{42, 23}, {42, 26}});
    return c;
}

Cizim rc()
{
    Cizim c;
    c.ders(QStringLiteral("RC basamak cevabı"), QStringLiteral("Kondansatör şarjı ve zaman sabiti"),
           QStringLiteral("5 V basamağa kondansatör geriliminin verdiği üstel cevabı izleyin, zaman sabitini grafikten okuyun."),
           {QStringLiteral("F5 ile çözün. V(OUT) son değeri 5 · 10 / 11 ≈ 4,55 V olur."),
            QStringLiteral("Zaman sabiti τ = (R1 ∥ R2) · C1 ≈ 0,91 ms. Grafik > Ölçüm imleçleri ile gerilimin 2,87 V olduğu anı bulun."),
            QStringLiteral("C1 değerini 2µ yapın. Eğri yavaşlar, τ iki katına çıkar."),
            QStringLiteral("R1 değerini 2k yapın. Hem τ hem son değer değişir, nedenini R2 ile açıklayın.")});
    const QString v = c.parca("vpulse", "V1", 22, 20, 0, {{"v1", 0}, {"v2", 5}, {"genislik", 20e-3}, {"periyot", 40e-3}});
    c.parca("res", "R1", 31, 14, 0, {{"deger", 1e3}});
    c.parca("cap", "C1", 40, 20, 1, {{"deger", 1e-6}});
    c.parca("res", "R2", 48, 20, 1, {{"deger", 10e3}});
    c.etiket("IN", 22, 14, 2);
    c.etiket("OUT", 54, 14);
    c.parca("probe", "P1", 44, 14, 0, {});
    c.ekle("gnd", 31, 26);
    c.tel({{22, 17}, {22, 14}, {28, 14}});
    c.tel({{34, 14}, {54, 14}});
    c.tel({{40, 14}, {40, 17}});
    c.tel({{48, 14}, {48, 17}});
    c.tel({{22, 23}, {22, 26}, {48, 26}, {48, 23}});
    c.tel({{40, 23}, {40, 26}});
    c.iz(v, 0);
    c.gecici(12e-3, 10e-6);
    return c;
}

Cizim dogrultucu()
{
    Cizim c("Doğrultucular");
    c.ders(QStringLiteral("Yarım dalga doğrultucu"), QStringLiteral("Diyot iletim eşiği ve doğrultma"),
           QStringLiteral("50 Hz sinüsün yalnız pozitif yarım dalgalarının yüke geçtiğini ve diyot gerilim düşümünü gözleyin."),
           {QStringLiteral("F5 ile çözün. V(OUT) negatif yarım dalgalarda sıfıra yakın kalır."),
            QStringLiteral("Ölçüm imleçlerini açıp 5 ms anındaki V(IN) ile V(OUT) farkını okuyun. Bu fark diyot düşümüdür."),
            QStringLiteral("Multimetreyi AC V moduna alın. Aralığı 20 ms ile 60 ms arasında seçip RMS değerini okuyun."),
            QStringLiteral("OUT ile toprak arasına 100µ kondansatör ekleyin ve dalgalanmanın azaldığını izleyin.")});
    const QString v = c.parca("vsin", "V1", 22, 20, 0, {{"genlik", 12}, {"frekans", 50}});
    c.parca("diode", "D1", 32, 14, 0, {});
    const QString r = c.parca("res", "R1", 43, 20, 1, {{"deger", 1e3}});
    c.etiket("IN", 22, 14, 2);
    c.etiket("OUT", 52, 14);
    c.parca("probe", "P1", 39, 14, 0, {});
    c.ekle("gnd", 32, 26);
    c.tel({{22, 17}, {22, 14}, {29, 14}});
    c.tel({{35, 14}, {52, 14}});
    c.tel({{43, 14}, {43, 17}});
    c.tel({{22, 23}, {22, 26}, {43, 26}, {43, 23}});
    c.iz(v, 0);
    c.iz(r, 0, TraceSpec::Current);
    c.gecici(60e-3, 100e-6);
    return c;
}

Cizim bjt()
{
    Cizim c("Transistör devreleri");
    c.ders(QStringLiteral("Ortak emiter kutuplama"), QStringLiteral("Transistörün DC çalışma noktası"),
           QStringLiteral("Baz bölücüsünün baz, emiter ve kolektör gerilimlerini nasıl belirlediğini çalışma noktası üzerinden okuyun."),
           {QStringLiteral("F5 ile çözün. Kolektör (OUT) yaklaşık 7,2 V, baz 1,68 V, emiter 1,03 V olur."),
            QStringLiteral("Baz emiter farkını hesaplayın. İletimdeki silisyum eklem için beklenen değer 0,6 ile 0,7 V arasıdır."),
            QStringLiteral("R2 değerini 27k yapın. Kolektör akımı artar, kolektör gerilimi düşer."),
            QStringLiteral("R2 değerini 47k yapın. Kolektör ve emiter gerilimleri yaklaşırsa transistör doymaya girmiştir."),
            QStringLiteral("Model genel amaçlıdır, belirli bir 2N2222 parçasını temsil etmez.")});
    c.parca("vdc", "VCC", 20, 21, 0, {{"deger", 12}});
    c.parca("res", "R1", 31, 13, 1, {{"deger", 100e3}});
    c.parca("res", "R2", 31, 27, 1, {{"deger", 18e3}});
    c.parca("res", "RC", 44, 12, 1, {{"deger", 4.7e3}});
    c.parca("res", "RE", 44, 28, 1, {{"deger", 1e3}});
    c.parca("npn", "Q1", 42, 20, 0, {});
    c.etiket("OUT", 51, 16);
    c.ekle("gnd", 20, 33);
    c.tel({{20, 18}, {20, 8}, {44, 8}, {44, 9}});
    c.tel({{31, 8}, {31, 10}});
    c.tel({{31, 16}, {31, 24}});
    c.tel({{31, 20}, {39, 20}});
    c.tel({{44, 15}, {44, 17}});
    c.tel({{44, 16}, {51, 16}});
    c.tel({{44, 23}, {44, 25}});
    c.tel({{20, 24}, {20, 33}, {44, 33}, {44, 31}});
    c.tel({{31, 30}, {31, 33}});
    return c;
}

Cizim zener()
{
    Cizim c("Regülatörler");
    c.ders(QStringLiteral("Zener gerilim sabitleyici"), QStringLiteral("Ters kırılmada çalışma ve yük etkisi"),
           QStringLiteral("5,1 V Zener diyodun yük değişse de çıkışı nasıl sabit tuttuğunu ve sınırını inceleyin."),
           {QStringLiteral("F5 ile çözün. OUT yaklaşık 5,1 V olmalıdır."),
            QStringLiteral("Görünüm > Dal akımlarını göster ile R1 akımının Zener ve yük arasında paylaşıldığını görün."),
            QStringLiteral("V1 değerini 15 yapın. Çıkış çok az değişir, artan akımın tamamına yakını Zener üzerinden geçer."),
            QStringLiteral("R2 değerini 220 yapın. Zener iletimden çıkar, çıkış bölücü hesabına uyar.")});
    c.parca("vdc", "V1", 22, 20, 0, {{"deger", 12}});
    c.parca("res", "R1", 31, 14, 0, {{"deger", 470}});
    c.parca("zener", "D1", 40, 20, 3, {{"vz", 5.1}, {"iz", 5e-3}});
    c.parca("res", "R2", 48, 20, 1, {{"deger", 1e3}});
    c.etiket("IN", 22, 14, 2);
    c.etiket("OUT", 54, 14);
    c.ekle("gnd", 31, 26);
    c.tel({{22, 17}, {22, 14}, {28, 14}});
    c.tel({{34, 14}, {54, 14}});
    c.tel({{40, 14}, {40, 17}});
    c.tel({{48, 14}, {48, 17}});
    c.tel({{22, 23}, {22, 26}, {48, 26}, {48, 23}});
    c.tel({{40, 23}, {40, 26}});
    return c;
}

Cizim mosfet()
{
    Cizim c("Transistör devreleri");
    c.ders(QStringLiteral("NMOS ile LED sürme"), QStringLiteral("MOSFET'in anahtar olarak kullanımı"),
           QStringLiteral("Geçide uygulanan 0-5 V darbenin LED akımını nasıl açıp kapattığını izleyin."),
           {QStringLiteral("F5 ile çözün. Geçit 5 V iken OUT sıfıra yaklaşır ve LED akımı akar."),
            QStringLiteral("Ölçüm imleçleriyle LED akımını okuyup (12 V − LED gerilimi) / R1 hesabıyla karşılaştırın."),
            QStringLiteral("V2 üst seviyesini 1,5 V yapın. MOSFET tam iletime geçmez, akım düşer."),
            QStringLiteral("R1 değerini 1k yapın ve LED akımının yarıya indiğini gözleyin.")});
    c.parca("vdc", "V1", 54, 20, 0, {{"deger", 12}});
    const QString g = c.parca("vpulse", "V2", 20, 27, 0, {{"v1", 0}, {"v2", 5}, {"gecikme", 1e-3}, {"genislik", 4e-3}, {"periyot", 10e-3}});
    c.parca("res", "R2", 28, 22, 0, {{"deger", 100}});
    c.parca("res", "R1", 41, 8, 0, {{"deger", 560}});
    const QString led = c.parca("led", "D1", 36, 13, 1, {});
    c.parca("nmos", "M1", 34, 22, 0, {{"w", 1e-3}, {"l", 1e-6}});
    c.etiket("OUT", 42, 18);
    c.etiket("GATE", 20, 22, 2);
    c.ekle("gnd", 36, 32);
    c.tel({{20, 24}, {20, 22}, {25, 22}});
    c.tel({{36, 10}, {36, 8}, {38, 8}});
    c.tel({{44, 8}, {54, 8}, {54, 17}});
    c.tel({{36, 16}, {36, 19}});
    c.tel({{36, 18}, {42, 18}});
    c.tel({{20, 30}, {20, 32}, {54, 32}, {54, 23}});
    c.tel({{36, 25}, {36, 32}});
    c.iz(g, 0);
    c.iz(led, 1);
    c.iz(led, 0, TraceSpec::Current);
    c.gecici(20e-3, 20e-6);
    return c;
}

Cizim alcakGeciren()
{
    Cizim c("Filtreler");
    c.ders(QStringLiteral("RC alçak geçiren filtre"), QStringLiteral("Frekans cevabı ve kesim frekansı"),
           QStringLiteral("Kazancın frekansla nasıl düştüğünü Bode eğrisinde izleyin, kesim frekansını hesapla karşılaştırın."),
           {QStringLiteral("F5 ile çözün. Kesim frekansı fc = 1 / (2π · R1 · C1) ≈ 1,59 kHz, grafiğin sağında −3 dB satırında yazar."),
            QStringLiteral("Grafik > Ölçüm imleçleri ile kesimde fazın −45° olduğunu doğrulayın."),
            QStringLiteral("10 kHz ile 100 kHz arasındaki kazanç farkını okuyun. Eğim dekat başına −20 dB'dir."),
            QStringLiteral("R1 ile C1'in yerini değiştirin. Devre yüksek geçiren filtreye döner, kesim frekansı aynı kalır.")});
    c.parca("vsin", "V1", 22, 20, 0, {{"genlik", 1}, {"frekans", 1e3}});
    c.parca("res", "R1", 31, 14, 0, {{"deger", 1e3}});
    c.parca("cap", "C1", 40, 20, 1, {{"deger", 100e-9}});
    c.etiket("IN", 22, 14, 2);
    c.etiket("OUT", 50, 14);
    c.parca("probe", "P1", 44, 14, 0, {});
    c.ekle("gnd", 31, 26);
    c.tel({{22, 17}, {22, 14}, {28, 14}});
    c.tel({{34, 14}, {50, 14}});
    c.tel({{40, 14}, {40, 17}});
    c.tel({{22, 23}, {22, 26}, {40, 26}, {40, 23}});
    c.d.analysis.type = AnalysisSettings::Ac;
    return c;
}

Cizim yukseltec()
{
    Cizim c("Transistör devreleri");
    c.ders(QStringLiteral("Ortak emiterli yükselteç"), QStringLiteral("Küçük sinyal kazancı ve bant genişliği"),
           QStringLiteral("Kutuplanmış transistörün gerilim kazancını ve orta bandın alt sınırını belirleyen kondansatörleri inceleyin."),
           {QStringLiteral("F5 ile çözün. Orta banttaki kazancı grafikten okuyup gm · (RC ∥ RL) hesabıyla karşılaştırın, gm = IC / 25,9 mV."),
            QStringLiteral("Orta bantta faz −180° dolayındadır. Çıkış girişe göre terstir."),
            QStringLiteral("CE değerini 10µ yapın. Alt kesim frekansı yaklaşık on katına çıkar."),
            QStringLiteral("CE elemanını silin. Kazanç yaklaşık RC ∥ RL / RE değerine düşer."),
            QStringLiteral("V1 genliğini 5 mV yapıp Geçici rejim analizine geçin ve çıkışın evirildiğini zaman grafiğinde görün.")});
    c.parca("vsin", "V1", 14, 26, 0, {{"genlik", 5e-3}, {"frekans", 1e3}});
    c.parca("cap", "C1", 21, 20, 0, {{"deger", 1e-6}});
    c.parca("res", "R1", 31, 13, 1, {{"deger", 100e3}});
    c.parca("res", "R2", 31, 27, 1, {{"deger", 18e3}});
    c.parca("res", "RC", 44, 12, 1, {{"deger", 4.7e3}});
    c.parca("res", "RE", 44, 28, 1, {{"deger", 1e3}});
    c.parca("npn", "Q1", 42, 20, 0, {});
    c.parca("cap", "CE", 52, 28, 1, {{"deger", 100e-6}});
    c.parca("cap", "C2", 52, 16, 0, {{"deger", 1e-6}});
    c.parca("res", "RL", 60, 22, 1, {{"deger", 47e3}});
    c.parca("vdc", "VCC", 72, 20, 0, {{"deger", 12}});
    c.etiket("IN", 14, 20, 2);
    c.etiket("OUT", 64, 16);
    c.parca("probe", "P1", 57, 16, 0, {});
    c.ekle("gnd", 37, 34);
    c.tel({{14, 23}, {14, 20}, {18, 20}});
    c.tel({{24, 20}, {39, 20}});
    c.tel({{31, 16}, {31, 20}});
    c.tel({{31, 20}, {31, 24}});
    c.tel({{31, 10}, {31, 7}, {72, 7}, {72, 17}});
    c.tel({{44, 7}, {44, 9}});
    c.tel({{44, 15}, {44, 17}});
    c.tel({{44, 16}, {49, 16}});
    c.tel({{55, 16}, {64, 16}});
    c.tel({{60, 16}, {60, 19}});
    c.tel({{44, 23}, {44, 25}});
    c.tel({{44, 24}, {52, 24}, {52, 25}});
    c.tel({{14, 29}, {14, 34}, {72, 34}, {72, 23}});
    c.tel({{31, 30}, {31, 34}});
    c.tel({{44, 31}, {44, 34}});
    c.tel({{52, 31}, {52, 34}});
    c.tel({{60, 25}, {60, 34}});
    c.d.analysis.type = AnalysisSettings::Ac;
    c.d.analysis.acStart = 1;
    c.d.analysis.acStop = 100e6;
    c.d.analysis.stopTime = 5e-3;
    c.d.analysis.maxStep = 5e-6;
    return c;
}

Cizim diyotEgrisi()
{
    Cizim c("Karakteristik eğrileri");
    c.ders(QStringLiteral("Diyot akım-gerilim eğrisi"), QStringLiteral("Üstel karakteristik ve yük doğrusu"),
           QStringLiteral("Diyot akımının gerilimle üstel artışını çizin, yük doğrusuyla çalışma noktasını bulun."),
           {QStringLiteral("F5 ile çözün. Yatay eksen VD kaynağı, yani diyot gerilimidir."),
            QStringLiteral("Yük doğrusu 1 V kaynak ve 100 Ω direnç içindir. Eğriyle kesiştiği noktayı ölçüm imleciyle okuyun."),
            QStringLiteral("Çözücü bölümünde R değerini 50 Ω yapın. Kesişme noktasının yukarı kaydığını görün."),
            QStringLiteral("Akımın on katına çıkması için gereken gerilim artışını okuyun. Bu modelde yaklaşık 107 mV'tur.")});
    c.parca("vdc", "VD", 24, 20, 0, {{"deger", 0.7}});
    const QString d = c.parca("diode", "D1", 36, 20, 1, {});
    c.etiket("OUT", 42, 14);
    c.ekle("gnd", 30, 26);
    c.tel({{24, 17}, {24, 14}, {42, 14}});
    c.tel({{36, 14}, {36, 17}});
    c.tel({{24, 23}, {24, 26}, {36, 26}, {36, 23}});
    c.iz(d, 0, TraceSpec::Current);
    AnalysisSettings& a = c.d.analysis;
    a.type = AnalysisSettings::DcSweep;
    a.sweepStop = 0.75;
    a.sweepStep = 5e-3;
    a.loadLine = true;
    a.loadVoltage = 1;
    a.loadResistance = 100;
    return c;
}

Cizim bjtEgrileri()
{
    Cizim c("Karakteristik eğrileri");
    c.ders(QStringLiteral("Transistör çıkış eğrileri"), QStringLiteral("IC-VCE eğri ailesi ve yük doğrusu"),
           QStringLiteral("Farklı baz akımları için kolektör akımını VCE'ye karşı çizin, doyma ve aktif bölgeyi ayırın."),
           {QStringLiteral("F5 ile çözün. Her eğri bir baz akımına aittir, IB 10 µA ile 50 µA arasında değişir."),
            QStringLiteral("Aktif bölgede IC / IB oranını okuyun. Bu modelde β yaklaşık 100'dür ve VCE ile az artar."),
            QStringLiteral("Yük doğrusu 12 V besleme ve 2,2 kΩ kolektör direnci içindir. IB = 30 µA için çalışma noktasını bulun."),
            QStringLiteral("Yük doğrusunun doyma bölgesine hangi baz akımında girdiğini kestirin.")});
    c.parca("idc", "IB", 24, 24, 2, {{"deger", 30e-6}});
    const QString q = c.parca("npn", "Q1", 36, 20, 0, {});
    c.parca("vdc", "VCE", 50, 20, 0, {{"deger", 6}});
    c.etiket("OUT", 56, 12);
    c.ekle("gnd", 31, 30);
    c.tel({{24, 21}, {24, 20}, {33, 20}});
    c.tel({{38, 17}, {38, 12}, {56, 12}});
    c.tel({{50, 12}, {50, 17}});
    c.tel({{24, 27}, {24, 30}, {50, 30}, {50, 23}});
    c.tel({{38, 23}, {38, 30}});
    c.iz(q, 0, TraceSpec::Current);
    AnalysisSettings& a = c.d.analysis;
    a.type = AnalysisSettings::DcSweep;
    a.sweepStop = 12;
    a.sweepStep = 0.05;
    a.family = true;
    a.familyStart = 10e-6;
    a.familyStop = 50e-6;
    a.familyStep = 10e-6;
    a.loadLine = true;
    a.loadVoltage = 12;
    a.loadResistance = 2.2e3;
    return c;
}

}

int main(int argc, char** argv)
{
    QCoreApplication app(argc, argv);
    if (argc < 2) return 1;
    const QDir dir(QString::fromLocal8Bit(argv[1]));
    std::vector<std::pair<const char*, Cizim>> hepsi{
        {"1-gerilim-bolucu", bolucu()}, {"2-rc-basamak", rc()},       {"3-yarim-dalga-dogrultucu", dogrultucu()},
        {"4-bjt-kutuplama", bjt()},     {"5-zener-sabitleyici", zener()}, {"6-nmos-led", mosfet()},
        {"7-rc-alcak-geciren", alcakGeciren()}, {"8-ortak-emiter-yukseltec", yukseltec()},
        {"9-diyot-egrisi", diyotEgrisi()}, {"10-transistor-egrileri", bjtEgrileri()}};
    for (auto& yeni : hazirDevreler()) hepsi.push_back(std::move(yeni));
    for (auto& [ad, cizim] : hepsi) {
        WireOps::normalize(cizim.d);
        QString hata;
        if (!ProjectFile::save(cizim.d, dir.filePath(QString::fromLatin1(ad) + QStringLiteral(".devreatolyesi")), &hata)) {
            std::fprintf(stderr, "%s: %s\n", ad, qPrintable(hata));
            return 1;
        }
    }
    return 0;
}
