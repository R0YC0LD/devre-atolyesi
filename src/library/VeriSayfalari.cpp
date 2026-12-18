// Parça numaralı satırların veri sayfası bilgileri. Sınırlar üreticinin "Maximum Ratings" tablosundan,
// güç sınırı soğutucusuz ve 25 °C ortam için alınmıştır; sayfada yalnız kılıf sıcaklığıyla verilmişse koşul yazılır.
// Adresler 2026-12-18'de açılıp tablolar okunarak denetlendi. PDF dosyaları programla dağıtılmaz.
#include "library/Library.h"

#include <QLocale>
#include <limits>

namespace {

constexpr double kYok = std::numeric_limits<double>::quiet_NaN();

struct Satir {
    const char* parca;
    const char* belge;
    const char* adres;
    double gerilim, akim, guc;
    const char* kosul;
    const char* bilgi;  // "|" ile ayrılmış satırlar
};

const char kOnsemi[] = "https://www.onsemi.com/pdf/datasheet/";

const Satir kSatirlar[] = {
    {"1N4148", "Vishay 1N4148, belge 81857", "https://www.vishay.com/docs/81857/1n4148.pdf", 100, 0.3, 0.5, "",
     "VRRM 100 V, VR 75 V|IF 300 mA sürekli, IF(AV) 150 mA|Ptot 500 mW (bacak 4 mm, 25 °C)"},
    {"1N4001", "onsemi 1N4001/D", "1n4001-d.pdf", 50, 1, kYok, "", "VRRM 50 V|IO 1 A (75 °C)|IFSM 30 A, tek periyot"},
    {"1N4002", "onsemi 1N4001/D", "1n4001-d.pdf", 100, 1, kYok, "", "VRRM 100 V|IO 1 A (75 °C)|IFSM 30 A, tek periyot"},
    {"1N4004", "onsemi 1N4001/D", "1n4001-d.pdf", 400, 1, kYok, "", "VRRM 400 V|IO 1 A (75 °C)|IFSM 30 A, tek periyot"},
    {"1N4007", "onsemi 1N4001/D", "1n4001-d.pdf", 1000, 1, kYok, "", "VRRM 1000 V|IO 1 A (75 °C)|IFSM 30 A, tek periyot"},
    {"1N5408", "onsemi 1N5400/D", "1n5400-d.pdf", 1000, 3, kYok, "", "VRRM 1000 V|IO 3 A|VF en çok 1 V (3 A)"},
    {"UF4007", "Vishay UF4001-UF4007, belge 88755", "https://www.vishay.com/docs/88755/uf4001.pdf", 1000, 1, kYok, "",
     "VRRM 1000 V|IF(AV) 1 A|IFSM 30 A"},
    {"1N5817", "onsemi 1N5817/D", "1n5817-d.pdf", 20, 1, kYok, "", "VRRM 20 V|IO 1 A|IFSM 25 A"},
    {"1N5818", "onsemi 1N5817/D", "1n5817-d.pdf", 30, 1, kYok, "", "VRRM 30 V|IO 1 A|IFSM 25 A"},
    {"1N5819", "onsemi 1N5817/D", "1n5817-d.pdf", 40, 1, kYok, "", "VRRM 40 V|IO 1 A|IFSM 25 A"},
    {"1N5822", "onsemi 1N5820/D", "1n5820-d.pdf", 40, 3, kYok, "", "VRRM 40 V|IO 3 A|IFSM 80 A"},
    {"BAT85", "Vishay BAT85S, belge 85513", "https://www.vishay.com/docs/85513/bat85s.pdf", 30, 0.2, kYok, "",
     "VR 30 V|IF 200 mA|VF 240 mV (0,1 mA), 400 mV (10 mA), 800 mV (100 mA)"},

    {"1N34A", "Micro Commercial Components 1N34A (DO-7)", "https://www.mccsemi.com/pdf/Products/1N34A(DO-7).pdf", 65, 0.05, kYok, "",
     "PIV 65 V|IO 50 mA, IFSM 500 mA|VF en çok 1,0 V (5 mA)|IR en çok 30 µA (10 V), 500 µA (50 V)|Çalışma sıcaklığı en çok 75 °C"},
    {"BAT54", "onsemi BAT54/D", "https://www.onsemi.com/download/data-sheet/pdf/bat54-d.pdf", 30, 0.2, kYok, "",
     "VRRM 30 V|IF(AV) 200 mA|VF 240 mV (0,1 mA), 320 mV (1 mA), 400 mV (10 mA), 800 mV (100 mA)|CT 10 pF (1 V), trr 5 ns"},
    {"LED_WP7113ID", "Kingbright WP7113ID", "https://www.kingbrightusa.com/images/catalog/SPEC/WP7113ID.pdf", 5, 0.03, 0.075, "",
     "IF 30 mA sürekli|VR 5 V|PD 75 mW"},
    {"LED_WP7113GD", "Kingbright WP7113GD", "https://www.kingbrightusa.com/images/catalog/SPEC/WP7113GD.pdf", 5, 0.025, 0.0625, "",
     "IF 25 mA sürekli|VR 5 V|PD 62,5 mW"},
    {"LED_WP7113YD", "Kingbright WP7113YD", "https://www.kingbrightusa.com/images/catalog/SPEC/WP7113YD.pdf", 5, 0.03, 0.075, "",
     "IF 30 mA sürekli|VR 5 V|PD 75 mW"},
    {"LED_WP7113F3C", "Kingbright WP7113F3C", "https://www.kingbrightusa.com/images/catalog/SPEC/WP7113F3C.pdf", 5, 0.05, 0.09, "",
     "IF 50 mA sürekli|VR 5 V|PD 90 mW"},

    {"BC547B", "onsemi BC546/D", "bc546-d.pdf", 45, 0.1, 0.625, "", "VCEO 45 V, VCBO 50 V, VEBO 6 V|IC 100 mA|PD 625 mW"},
    {"BC546B", "onsemi BC546/D", "bc546-d.pdf", 65, 0.1, 0.625, "", "VCEO 65 V, VCBO 80 V, VEBO 6 V|IC 100 mA|PD 625 mW"},
    {"BC548B", "onsemi BC546/D", "bc546-d.pdf", 30, 0.1, 0.625, "", "VCEO 30 V, VCBO 30 V, VEBO 6 V|IC 100 mA|PD 625 mW"},
    {"BC556B", "onsemi BC556B/D", "bc556b-d.pdf", 65, 0.1, 0.625, "", "VCEO −65 V, VCBO −80 V, VEBO −5 V|IC −100 mA|PD 625 mW"},
    {"BC558B", "onsemi BC556B/D", "bc556b-d.pdf", 30, 0.1, 0.625, "", "VCEO −30 V, VCBO −30 V|IC −100 mA|PD 625 mW"},
    {"BC557B", "onsemi BC556B/D", "bc556b-d.pdf", 45, 0.1, 0.625, "", "VCEO −45 V, VCBO −50 V, VEBO −5 V|IC −100 mA|PD 625 mW"},
    {"BC337-25", "onsemi BC337-FSC/D", "https://www.onsemi.com/download/data-sheet/pdf/bc337-fsc-d.pdf", 45, 0.8, 0.625, "",
     "VCEO 45 V, VEBO 5 V|IC 800 mA|PD 625 mW"},
    {"BC327-25", "onsemi BC327/D", "bc327-d.pdf", 45, 0.8, 0.625, "", "VCEO −45 V, VEBO −5 V|IC −800 mA|PD 625 mW"},
    {"2N3904", "onsemi 2N3903/D", "2n3903-d.pdf", 40, 0.2, 0.625, "", "VCEO 40 V, VCBO 60 V|IC 200 mA|PD 625 mW"},
    {"2N3906", "onsemi 2N3906/D", "2n3906-d.pdf", 40, 0.2, 0.625, "", "VCEO −40 V, VCBO −40 V|IC −200 mA|PD 625 mW"},
    {"2N2222A", "onsemi P2N2222A/D", "p2n2222a-d.pdf", 40, 0.6, 0.625, "", "VCEO 40 V, VCBO 75 V|IC 600 mA|PD 625 mW"},
    {"2N2907A", "onsemi P2N2907A/D", "p2n2907a-d.pdf", 60, 0.6, 0.625, "", "VCEO −60 V, VCBO −60 V|IC −600 mA|PD 625 mW"},
    {"BD135-16", "onsemi BD135/D", "bd135-d.pdf", 45, 1.5, 1.25, "", "VCEO 45 V|IC 1,5 A|PD 1,25 W, soğutuculu 12,5 W"},
    {"BD136-16", "onsemi BD136/D", "bd136-d.pdf", 45, 1.5, 1.25, "", "VCEO −45 V|IC −1,5 A|PC 1,25 W, soğutuculu 12,5 W"},
    {"BD139-16", "onsemi BD135/D", "bd135-d.pdf", 80, 1.5, 1.25, "", "VCEO 80 V, VCBO 100 V|IC 1,5 A|PD 1,25 W, soğutuculu 12,5 W"},
    {"BD140-16", "onsemi BD136/D", "bd136-d.pdf", 80, 1.5, 1.25, "", "VCEO −80 V|IC −1,5 A|PC 1,25 W, soğutuculu 12,5 W"},
    {"TIP31C", "onsemi TIP31A/D", "tip31a-d.pdf", 100, 3, 2, "", "VCEO 100 V|IC 3 A, tepe 5 A|PD 2 W, soğutuculu 40 W"},
    {"TIP32C", "onsemi TIP31A/D", "tip31a-d.pdf", 100, 3, 2, "", "VCEO −100 V|IC −3 A, tepe −5 A|PD 2 W, soğutuculu 40 W"},
    {"2N3055", "onsemi 2N3055/D", "2n3055-d.pdf", 60, 15, 115, "kılıf 25 °C, soğutuculu", "VCEO 60 V|IC 15 A|PD 115 W (kılıf 25 °C)"},
    {"MJ2955", "onsemi 2N3055/D", "2n3055-d.pdf", 60, 15, 115, "kılıf 25 °C, soğutuculu", "VCEO −60 V|IC −15 A|PD 115 W (kılıf 25 °C)"},
    {"TIP120", "onsemi TIP120/D", "tip120-d.pdf", 60, 5, 2, "", "VCEO 60 V|IC 5 A, tepe 8 A|PD 2 W, soğutuculu 65 W"},
    {"TIP122", "onsemi TIP120/D", "tip120-d.pdf", 100, 5, 2, "", "VCEO 100 V|IC 5 A, tepe 8 A|PD 2 W, soğutuculu 65 W"},
    {"TIP127", "onsemi TIP120/D", "tip120-d.pdf", 100, 5, 2, "", "VCEO −100 V|IC −5 A, tepe −8 A|PD 2 W, soğutuculu 65 W"},
    {"TIP125", "onsemi TIP120/D", "tip120-d.pdf", 60, 5, 2, "", "VCEO −60 V|IC −5 A, tepe −8 A|PD 2 W, soğutuculu 65 W"},

    {"2N7000", "onsemi NDS7002A/D (2N7000, 2N7002, NDS7002A)", "https://www.onsemi.com/download/data-sheet/pdf/nds7002a-d.pdf",
     60, 0.2, 0.4, "", "VDSS 60 V, VGSS ±20 V|ID 200 mA, darbe 500 mA|PD 400 mW|VGS(th) 0,8-3 V, tipik 2,1 V (1 mA)"},
    {"2N7002", "onsemi NDS7002A/D (2N7000, 2N7002, NDS7002A)", "https://www.onsemi.com/download/data-sheet/pdf/nds7002a-d.pdf",
     60, 0.115, 0.2, "", "VDSS 60 V, VGSS ±20 V|ID 115 mA, darbe 800 mA|PD 200 mW|VGS(th) 1-2,5 V|RDS(on) en çok 7,5 Ω"},
    {"BS170", "onsemi MMBF170/D (BS170, MMBF170)", "https://www.onsemi.com/download/data-sheet/pdf/mmbf170-d.pdf",
     60, 0.5, 0.83, "", "VDSS 60 V, VGSS ±20 V|ID 500 mA|PD 830 mW|VGS(th) 0,8-3 V|gFS 320 mS (200 mA)"},
    {"IRF520", "Vishay IRF520, belge 91017", "https://www.vishay.com/docs/91017/irf520.pdf", 100, 9.2, 60, "kılıf 25 °C, soğutuculu",
     "VDS 100 V, VGS ±20 V|ID 9,2 A (kılıf 25 °C)|PD 60 W (kılıf 25 °C)|VGS(th) 2-4 V|RDS(on) en çok 0,27 Ω"},
    {"IRF540N", "Infineon IRF540NPbF", "https://www.infineon.com/dgdl/irf540npbf.pdf?fileId=5546d462533600a4015355e39f0d19a1",
     100, 33, 130, "kılıf 25 °C, soğutuculu", "V(BR)DSS 100 V, VGS ±20 V|ID 33 A (kılıf 25 °C)|PD 130 W (kılıf 25 °C)|VGS(th) 2-4 V|RDS(on) en çok 44 mΩ"},
    {"IRFZ44N", "Infineon IRFZ44NPbF", "https://www.infineon.com/dgdl/irfz44npbf.pdf?fileId=5546d462533600a40153563b3a9f220d",
     55, 49, 94, "kılıf 25 °C, soğutuculu", "V(BR)DSS 55 V, VGS ±20 V|ID 49 A (kılıf 25 °C)|PD 94 W (kılıf 25 °C)|VGS(th) 2-4 V|RDS(on) en çok 17,5 mΩ|gfs en az 19 S"},
    {"IRLZ44", "Vishay IRLZ44, belge 91328", "https://www.vishay.com/docs/91328/irlz44.pdf", 60, 50, 150, "kılıf 25 °C, soğutuculu",
     "VDS 60 V, VGS ±10 V|ID 50 A (kılıf 25 °C)|PD 150 W (kılıf 25 °C)|VGS(th) 1-2 V|RDS(on) en çok 28 mΩ (VGS 5 V)"},
    {"BS250", "Diodes Inc. BS250P", "https://www.diodes.com/assets/Datasheets/BS250P.pdf", 45, 0.23, 0.7, "",
     "VDS −45 V, VGS ±20 V|ID −230 mA|Ptot 700 mW|VGS(th) −1 ile −3,5 V|RDS(on) en çok 14 Ω"},
    {"IRF9540", "Vishay IRF9540, belge 91078", "https://www.vishay.com/docs/91078/91078.pdf", 100, 19, 150, "kılıf 25 °C, soğutuculu",
     "VDS −100 V, VGS ±20 V|ID −19 A (kılıf 25 °C)|PD 150 W (kılıf 25 °C)|VGS(th) −2 ile −4 V|RDS(on) en çok 0,20 Ω"},

    {"2N3819", "Central Semiconductor 2N3819",
     "https://www.centralsemi.com/get_document.php?cmp=1&mergetype=pd&mergepath=pd&pdf_id=2N3819.PDF", 25, kYok, 0.36, "",
     "VDS 25 V, VGS 25 V|IDSS 2-20 mA|VGS(off) en çok 8 V|PD 360 mW"},
    {"2N5457", "onsemi 2N5457/D", "2n5457-d.pdf", 25, kYok, 0.31, "", "VDS 25 V, VGSR −25 V|IDSS 1-5 mA, tipik 3 mA|PD 310 mW"},
    {"BF245B", "onsemi BF245A/D", "bf245a-d.pdf", 30, 0.1, 0.35, "", "VDS ±30 V|ID 100 mA|IDSS 6-15 mA|PD 350 mW"},
    {"J111", "onsemi J111/D", "j111-d.pdf", 35, kYok, 0.35, "", "VDG −35 V, VGS −35 V|IDSS en az 20 mA|rDS(on) en çok 30 Ω|PD 350 mW"},
    {"2N5460", "onsemi 2N5460/D", "2n5460-d.pdf", 40, kYok, 0.35, "", "VDG 40 V|IDSS −1 ile −5 mA|PD 350 mW"},

    {"LM741", "Texas Instruments LM741", "https://www.ti.com/lit/ds/symlink/lm741.pdf", 44, kYok, 0.5, "",
     "Besleme ±22 V (LM741C ±18 V)|Fark girişi ±30 V|PD 500 mW"},
    {"LM358", "Texas Instruments LM358", "https://www.ti.com/lit/ds/symlink/lm358.pdf", 32, kYok, kYok, "",
     "Besleme 32 V veya ±16 V (LM358B 40 V)|Fark girişi ±32 V"},
    {"LM324", "Texas Instruments LM324", "https://www.ti.com/lit/ds/symlink/lm324.pdf", 32, kYok, kYok, "",
     "Besleme 32 V (LM324B 40 V)|Fark girişi ±32 V"},
    {"TL072", "Texas Instruments TL072", "https://www.ti.com/lit/ds/symlink/tl072.pdf", 36, kYok, kYok, "",
     "Besleme (V+) − (V−) en çok 36 V (NS, PS kılıfları ve M tipleri), diğerleri 42 V"},
    {"TL082", "Texas Instruments TL08xx", "https://www.ti.com/lit/ds/symlink/tl082.pdf", 36, kYok, kYok, "",
     "Besleme (V+) − (V−) en çok 36 V (NS, PS kılıfları ve M tipleri), diğerleri 42 V|Önerilen besleme 10-30 V (M tipleri)"},
    {"TL081", "Texas Instruments TL081", "https://www.ti.com/lit/ds/symlink/tl081.pdf", 36, kYok, kYok, "",
     "Besleme (V+) − (V−) en çok 36 V (NS, PS kılıfları ve M tipleri), diğerleri 42 V"},
    {"OP07", "Texas Instruments OP07", "https://www.ti.com/lit/ds/symlink/op07.pdf", 44, kYok, kYok, "",
     "Besleme ±22 V|Fark girişi ±30 V|Önerilen besleme ±3 ile ±18 V"},
    {"NE5532", "Texas Instruments NE5532", "https://www.ti.com/lit/ds/symlink/ne5532.pdf", 36, kYok, kYok, "", "Besleme ±18 V|Giriş ±15 V"},
    {"LM393", "Texas Instruments LM393", "https://www.ti.com/lit/ds/symlink/lm393.pdf", 36, kYok, kYok, "",
     "Besleme 36 V (B tipi 38 V)|Çıkış gerilimi en çok 36 V"},
    {"LM7805", "Texas Instruments LM340, LM7805", "https://www.ti.com/lit/ds/symlink/lm340.pdf", 35, 1.5, kYok, "",
     "Giriş en çok 35 V|Çıkış 1,5 A|Güç sınırı iç korumalı"},
    {"L7809", "STMicroelectronics L78", "https://www.st.com/resource/en/datasheet/l78.pdf", 35, 1.5, kYok, "",
     "Giriş en çok 35 V|Çıkış 9 V (8,64-9,36 V), 1,5 A|Düşme gerilimi 2 V (1 A)|Boşta akım 8 mA"},
    {"LM7812", "Texas Instruments LM340, LM7812", "https://www.ti.com/lit/ds/symlink/lm340.pdf", 35, 1.5, kYok, "",
     "Giriş en çok 35 V|Çıkış 1,5 A|Güç sınırı iç korumalı"},
    {"LM7815", "Texas Instruments LM340, LM7815", "https://www.ti.com/lit/ds/symlink/lm340.pdf", 35, 1.5, kYok, "",
     "Giriş en çok 35 V|Çıkış 1,5 A|Güç sınırı iç korumalı"},
    {"LM317", "Texas Instruments LM317", "https://www.ti.com/lit/ds/symlink/lm317.pdf", 40, 1.5, kYok, "",
     "Giriş-çıkış farkı 3-40 V|Çıkış 0,01-1,5 A|Çıkış 1,25-37 V"},
    {"LM7905", "Texas Instruments LM79xx", "https://www.ti.com/lit/ds/symlink/lm79.pdf", 25, kYok, kYok, "",
     "Giriş en çok −25 V|Giriş-çıkış farkı en çok 25 V|Güç sınırı iç korumalı"},
    {"LM7912", "Texas Instruments LM79xx", "https://www.ti.com/lit/ds/symlink/lm79.pdf", 35, kYok, kYok, "",
     "Giriş en çok −35 V|Giriş-çıkış farkı en çok 30 V|Güç sınırı iç korumalı"},
    {"NE555", "Texas Instruments NE555", "https://www.ti.com/lit/ds/symlink/ne555.pdf", 18, 0.225, kYok, "",
     "Besleme en çok 18 V|Çıkış akımı ±225 mA"},
};

struct Zener {
    const char* parca;
    double vz, izt, izk, zzt, izm;  // izm mA, diğerleri V, mA, mA, Ω
};

// Vishay 1N4728A-1N4761A, belge 85816, elektriksel özellikler tablosu.
const Zener kZenerler[] = {
    {"1N4728A", 3.3, 76, 1, 10, 276}, {"1N4729A", 3.6, 69, 1, 10, 252}, {"1N4730A", 3.9, 64, 1, 9, 234},
    {"1N4731A", 4.3, 58, 1, 9, 217}, {"1N4732A", 4.7, 53, 1, 8, 193}, {"1N4733A", 5.1, 49, 1, 7, 178},
    {"1N4734A", 5.6, 45, 1, 5, 162}, {"1N4735A", 6.2, 41, 1, 2, 146}, {"1N4736A", 6.8, 37, 1, 3.5, 133},
    {"1N4737A", 7.5, 34, 0.5, 4, 121}, {"1N4738A", 8.2, 31, 0.5, 4.5, 110}, {"1N4739A", 9.1, 28, 0.5, 5, 100},
    {"1N4740A", 10, 25, 0.25, 7, 91}, {"1N4741A", 11, 23, 0.25, 8, 83}, {"1N4742A", 12, 21, 0.25, 9, 76},
    {"1N4743A", 13, 19, 0.25, 10, 69}, {"1N4744A", 15, 17, 0.25, 14, 61}, {"1N4745A", 16, 15.5, 0.25, 16, 57},
    {"1N4746A", 18, 14, 0.25, 20, 50}, {"1N4747A", 20, 12.5, 0.25, 22, 45}, {"1N4748A", 22, 11.5, 0.25, 23, 41},
    {"1N4749A", 24, 10.5, 0.25, 25, 38}, {"1N4750A", 27, 9.5, 0.25, 35, 34}, {"1N4751A", 30, 8.5, 0.25, 40, 30},
    {"1N4752A", 33, 7.5, 0.25, 45, 27},
};

QVector<VeriSayfasi> kur()
{
    QVector<VeriSayfasi> out;
    for (const Satir& s : kSatirlar) {
        VeriSayfasi v;
        v.parca = QString::fromUtf8(s.parca);
        v.belge = QString::fromUtf8(s.belge);
        const QString adres = QString::fromUtf8(s.adres);
        v.adres = adres.startsWith(QStringLiteral("http")) ? adres : QString::fromLatin1(kOnsemi) + adres;
        v.gerilim = s.gerilim;
        v.akim = s.akim;
        v.guc = s.guc;
        v.kosul = QString::fromUtf8(s.kosul);
        v.satirlar = QString::fromUtf8(s.bilgi).split(u'|');
        out << v;
    }
    for (const Zener& z : kZenerler) {
        VeriSayfasi v;
        v.parca = QString::fromLatin1(z.parca);
        v.belge = QStringLiteral("Vishay 1N4728A-1N4761A, belge 85816");
        v.adres = QStringLiteral("https://www.vishay.com/docs/85816/1n4728a.pdf");
        v.gerilim = z.vz;
        v.akim = z.izm / 1000;
        v.guc = 1.3;
        v.zenerTest = z.izt / 1000;
        v.zenerDiz = z.izk / 1000;
        const QLocale tr(QLocale::Turkish);
        v.satirlar = {QStringLiteral("VZ %1 V (IZT = %2 mA)").arg(tr.toString(z.vz), tr.toString(z.izt)),
                      QStringLiteral("Diz akımı IZK %1 mA, dinamik direnç ZZT en çok %2 Ω").arg(tr.toString(z.izk), tr.toString(z.zzt)),
                      QStringLiteral("IZM %1 mA, Ptot 1,3 W").arg(tr.toString(z.izm))};
        out << v;
    }
    return out;
}

}

namespace Library {

static const QVector<VeriSayfasi>& tablo()
{
    static const QVector<VeriSayfasi> t = kur();
    return t;
}

int veriSayfasiSayisi() { return int(tablo().size()); }

const VeriSayfasi* veriSayfasi(const QString& parca)
{
    for (const VeriSayfasi& v : tablo())
        if (v.parca.compare(parca, Qt::CaseInsensitive) == 0) return &v;
    return nullptr;
}

}
