// Parça numaralı modeller. Parametreler veri sayfalarındaki tipik ve sınır değerlerden hesaplanmıştır,
// üretici SPICE dosyası kullanılmamıştır. Sınama noktaları tests/model_testi.cpp içindedir.
#include "library/Library.h"

namespace {

struct Row {
    const char* name;
    const char* type;
    const char* params;
    const char* source;
    const char* notes;
};

// type sütunu "D" ve benzeri SPICE türü, VDMOSN/VDMOSP ise VDMOS kanal türüdür.
const Row kRows[] = {
    {"1N4148", "D", "IS=3.3n N=1.85 RS=0.6 CJO=4p VJ=0.6 M=0.3 TT=5n BV=100 IBV=100u", "Vishay 1N4148, belge 81857",
     "Hızlı anahtarlama diyodu. 100 V, 300 mA, ters toparlanma 4 ns."},
    {"1N4001", "D", "IS=4.9n N=1.8 RS=0.04 CJO=30p VJ=0.7 M=0.45 TT=3u BV=60 IBV=10u", "onsemi 1N4001/D Rev. 18",
     "Genel doğrultucu. 50 V, 1 A. Kırılma, tekrarsız tepe ters gerilimde (60 V) başlatılmıştır."},
    {"1N4002", "D", "IS=4.9n N=1.8 RS=0.04 CJO=30p VJ=0.7 M=0.45 TT=3u BV=120 IBV=10u", "onsemi 1N4001/D Rev. 18",
     "Genel doğrultucu. 100 V, 1 A. Kırılma, tekrarsız tepe ters gerilimde (120 V) başlatılmıştır."},
    {"1N4004", "D", "IS=4.9n N=1.8 RS=0.04 CJO=30p VJ=0.7 M=0.45 TT=3u BV=480 IBV=10u", "onsemi 1N4001/D Rev. 18",
     "Genel doğrultucu. 400 V, 1 A. Kırılma, tekrarsız tepe ters gerilimde (480 V) başlatılmıştır."},
    {"1N4007", "D", "IS=4.9n N=1.8 RS=0.04 CJO=30p VJ=0.7 M=0.45 TT=3u BV=1200 IBV=10u", "onsemi 1N4001/D Rev. 18",
     "Genel doğrultucu. 1000 V, 1 A. 50 Hz şebeke içindir, hızlı anahtarlamaya uygun değildir."},
    {"1N5408", "D", "IS=28n N=1.8 RS=0.02 CJO=80p VJ=0.7 M=0.45 TT=5u BV=1200 IBV=10u", "onsemi 1N5400/D Rev. 12",
     "Güç doğrultucusu. 1000 V, 3 A. Jonksiyon kapasitesi yaklaşıktır."},
    {"UF4007", "D", "IS=0.22n N=2 RS=0.3 CJO=35p VJ=0.7 M=0.4 TT=100n BV=1000 IBV=10u", "Vishay UF4001-UF4007, belge 88755",
     "Çok hızlı doğrultucu. 1000 V, 1 A, ters toparlanma 75 ns."},
    {"1N5817", "D", "IS=3u N=1.05 RS=0.09 CJO=350p VJ=0.4 M=0.45 BV=24 IBV=1m EG=0.69 XTI=2", "onsemi 1N5817/D Rev. 11",
     "Schottky doğrultucu. 20 V, 1 A. Kapasite yaklaşıktır."},
    {"1N5818", "D", "IS=2u N=1.05 RS=0.12 CJO=300p VJ=0.4 M=0.45 BV=36 IBV=1m EG=0.69 XTI=2", "onsemi 1N5817/D Rev. 11",
     "Schottky doğrultucu. 30 V, 1 A. Kapasite yaklaşıktır."},
    {"1N5819", "D", "IS=1u N=1.05 RS=0.15 CJO=280p VJ=0.4 M=0.45 BV=48 IBV=1m EG=0.69 XTI=2", "onsemi 1N5817/D Rev. 11",
     "Schottky doğrultucu. 40 V, 1 A. Kapasite yaklaşıktır."},
    {"1N5822", "D", "IS=10u N=1.05 RS=0.045 CJO=600p VJ=0.4 M=0.45 BV=48 IBV=2m EG=0.69 XTI=2", "onsemi 1N5820/D Rev. 11",
     "Schottky doğrultucu. 40 V, 3 A. Kapasite yaklaşıktır."},
    {"BAT85", "D", "IS=0.1u N=1.05 RS=2.5 CJO=13p VJ=0.4 M=0.4 BV=30 IBV=10u EG=0.69 XTI=2", "Vishay BAT85S",
     "Küçük sinyal Schottky diyodu. 30 V, 200 mA."},
    {"BAT54", "D", "IS=45n N=1.18 RS=1.8 CJO=13p VJ=0.4 M=0.4 BV=30 IBV=10u EG=0.69 XTI=2", "onsemi BAT54/D",
     "Küçük sinyal Schottky diyodu (SOT-23). 30 V, 200 mA. İleri gerilim, sayfadaki 0,1-100 mA en büyük değerlerinin altında kalacak biçimde seçilmiştir."},
    {"1N34A", "D", "IS=2u N=1.5 RS=40 CJO=1p VJ=0.3 M=0.4 BV=65 IBV=1m EG=0.67 XTI=3", "MCC 1N34A",
     "Germanyum nokta temas diyodu. 65 V, 50 mA. Düşük ileri gerilimi nedeniyle radyo dedektöründe kullanılır."},
    {"BAT_VARIKAP", "D", "IS=10f N=1.1 RS=1 CJO=60p VJ=0.7 M=0.5 BV=30 IBV=10u", "",
     "Genel varikap. 0 V'ta 60 pF, 10 V ters gerilimde yaklaşık 15 pF. Üretici parçası değildir."},
    {"FOTODIYOT", "D", "IS=2n N=1.5 RS=10 CJO=70p VJ=0.6 M=0.4 BV=60 IBV=10u", "",
     "Genel silisyum fotodiyot. Işık akımı elemanın kendi değeriyle verilir. Üretici parçası değildir."},
    {"LED_WP7113ID", "D", "IS=2.9e-18 N=2 RS=5 CJO=15p BV=5 IBV=10u", "Kingbright WP7113ID", "Kırmızı, 10 mA'de 1,9 V."},
    {"LED_WP7113GD", "D", "IS=7.5e-19 N=2 RS=8 CJO=15p BV=5 IBV=10u", "Kingbright WP7113GD", "Yeşil, 10 mA'de 2,0 V."},
    {"LED_WP7113YD", "D", "IS=1.6e-18 N=2 RS=7 CJO=20p BV=5 IBV=10u", "Kingbright WP7113YD", "Sarı, 10 mA'de 1,95 V."},
    {"LED_WP7113F3C", "D", "IS=1.04e-14 N=1.6 RS=1.5 CJO=90p BV=5 IBV=10u", "Kingbright WP7113F3C", "Kızılötesi 940 nm, 20 mA'de 1,2 V."},
    {"LED_MAVI", "D", "IS=3.2e-19 N=3 RS=10 CJO=50p BV=5 IBV=10u", "", "Genel mavi LED, 20 mA'de yaklaşık 3,2 V. Üretici parçası değildir."},
    {"LED_BEYAZ", "D", "IS=4.1e-19 N=3 RS=7 CJO=60p BV=5 IBV=10u", "", "Genel beyaz LED, 20 mA'de yaklaşık 3,1 V. Üretici parçası değildir."},

    {"BC547B", "NPN", "IS=1.6e-14 BF=340 VAF=80 IKF=0.08 ISE=5e-14 NE=1.5 BR=5 RB=30 RE=0.2 RC=0.6 CJE=12p CJC=5p TF=0.45n TR=50n XTB=1.5",
     "onsemi BC546/D Rev. 8", "Küçük sinyal NPN. 45 V, 100 mA, hFE 200-450."},
    {"BC546B", "NPN", "IS=1.6e-14 BF=340 VAF=80 IKF=0.08 ISE=5e-14 NE=1.5 BR=5 RB=30 RE=0.2 RC=0.6 CJE=12p CJC=4p TF=0.45n TR=50n XTB=1.5",
     "onsemi BC546/D Rev. 8", "Küçük sinyal NPN, yüksek gerilimli tip. 65 V, 100 mA, hFE 200-450."},
    {"BC548B", "NPN", "IS=1.6e-14 BF=340 VAF=80 IKF=0.08 ISE=5e-14 NE=1.5 BR=5 RB=30 RE=0.2 RC=0.6 CJE=12p CJC=5p TF=0.45n TR=50n XTB=1.5",
     "onsemi BC546/D Rev. 8", "Küçük sinyal NPN. 30 V, 100 mA, hFE 200-450."},
    {"BC557B", "PNP", "IS=3.5e-14 BF=340 VAF=60 IKF=0.08 ISE=7e-14 NE=1.5 BR=5 RB=30 RE=0.2 RC=0.8 CJE=12p CJC=6p TF=0.42n TR=50n XTB=1.5",
     "onsemi BC556B/D Rev. 3", "Küçük sinyal PNP. 45 V, 100 mA, BC547B'nin tamamlayıcısı."},
    {"BC556B", "PNP", "IS=3.5e-14 BF=340 VAF=60 IKF=0.08 ISE=7e-14 NE=1.5 BR=5 RB=30 RE=0.2 RC=0.8 CJE=12p CJC=5p TF=0.42n TR=50n XTB=1.5",
     "onsemi BC556B/D Rev. 3", "Küçük sinyal PNP, yüksek gerilimli tip. 65 V, 100 mA, BC546B'nin tamamlayıcısı."},
    {"BC558B", "PNP", "IS=3.5e-14 BF=340 VAF=60 IKF=0.08 ISE=7e-14 NE=1.5 BR=5 RB=30 RE=0.2 RC=0.8 CJE=12p CJC=6p TF=0.42n TR=50n XTB=1.5",
     "onsemi BC556B/D Rev. 3", "Küçük sinyal PNP. 30 V, 100 mA, BC548B'nin tamamlayıcısı."},
    {"BC337-25", "NPN", "IS=5e-14 BF=300 VAF=100 IKF=0.6 ISE=1e-13 NE=1.5 BR=10 RB=5 RE=0.05 RC=0.25 CJE=50p CJC=25p TF=1.2n TR=100n XTB=1.5",
     "onsemi BC327-FCS/D Rev. 2 (tamamlayıcı tip)", "Orta akım NPN. 45 V, 800 mA. Değerler tamamlayıcısı BC327-25 sayfasından alınmıştır."},
    {"BC327-25", "PNP", "IS=5e-14 BF=300 VAF=80 IKF=0.6 ISE=1e-13 NE=1.5 BR=10 RB=5 RE=0.05 RC=0.25 CJE=50p CJC=28p TF=1.2n TR=100n XTB=1.5",
     "onsemi BC327-FCS/D Rev. 2", "Orta akım PNP. 45 V, 800 mA, hFE 160-400."},
    {"2N3904", "NPN", "IS=1e-14 BF=220 VAF=100 IKF=0.06 ISE=1e-14 NE=1.5 BR=4 RB=10 RE=0.1 RC=1 CJE=7p CJC=4p TF=0.33n TR=200n XTB=1.5",
     "onsemi 2N3903/D", "Küçük sinyal NPN. 40 V, 200 mA, hFE 100-300."},
    {"2N3906", "PNP", "IS=2e-14 BF=220 VAF=80 IKF=0.06 ISE=1e-14 NE=1.5 BR=4 RB=10 RE=0.1 RC=1 CJE=9p CJC=5p TF=0.4n TR=200n XTB=1.5",
     "onsemi 2N3906/D", "Küçük sinyal PNP. 40 V, 200 mA, 2N3904'ün tamamlayıcısı."},
    {"2N2222A", "NPN", "IS=2e-14 BF=220 VAF=100 IKF=0.5 ISE=2e-14 NE=1.5 BR=4 RB=3 RE=0.05 RC=0.4 CJE=22p CJC=12p TF=0.38n TR=80n XTB=1.5",
     "onsemi P2N2222A/D", "Genel amaçlı NPN. 40 V, 600 mA, 150 mA'de hFE 100-300."},
    {"2N2907A", "PNP", "IS=3e-14 BF=230 VAF=80 IKF=0.5 ISE=2e-14 NE=1.5 BR=4 RB=3 RE=0.05 RC=0.5 CJE=26p CJC=14p TF=0.45n TR=80n XTB=1.5",
     "onsemi P2N2907A/D", "Genel amaçlı PNP. 60 V, 600 mA, 2N2222A'nın tamamlayıcısı."},
    {"BD135-16", "NPN", "IS=1e-13 BF=190 VAF=120 IKF=0.9 ISE=2e-13 NE=1.5 BR=8 RB=3 RE=0.04 RC=0.15 CJE=120p CJC=35p TF=0.9n TR=200n XTB=1.5",
     "onsemi BD135/D", "Orta güç NPN. 45 V, 1,5 A. BD139-16 ile aynı yapıdadır, gerilim sınırı düşüktür."},
    {"BD136-16", "PNP", "IS=1e-13 BF=190 VAF=100 IKF=0.9 ISE=2e-13 NE=1.5 BR=8 RB=3 RE=0.04 RC=0.15 CJE=120p CJC=40p TF=1n TR=200n XTB=1.5",
     "onsemi BD136/D Rev. 2", "Orta güç PNP. 45 V, 1,5 A, BD135-16'nın tamamlayıcısı."},
    {"BD139-16", "NPN", "IS=1e-13 BF=190 VAF=120 IKF=0.9 ISE=2e-13 NE=1.5 BR=8 RB=3 RE=0.04 RC=0.15 CJE=120p CJC=35p TF=0.9n TR=200n XTB=1.5",
     "onsemi BD135/D", "Orta güç NPN. 80 V, 1,5 A. Kapasite ve geçiş süresi yaklaşıktır."},
    {"BD140-16", "PNP", "IS=1e-13 BF=190 VAF=100 IKF=0.9 ISE=2e-13 NE=1.5 BR=8 RB=3 RE=0.04 RC=0.15 CJE=120p CJC=40p TF=1n TR=200n XTB=1.5",
     "onsemi BD136/D Rev. 2", "Orta güç PNP. 80 V, 1,5 A, BD139-16'nın tamamlayıcısı. Kapasite ve geçiş süresi yaklaşıktır."},
    {"TIP31C", "NPN", "IS=1e-12 BF=75 VAF=100 IKF=2 ISE=2e-12 NE=1.6 BR=4 RB=1.2 RE=0.03 RC=0.12 CJE=300p CJC=150p TF=20n TR=1u XTB=1.5",
     "onsemi TIP31A/D", "Güç NPN. 100 V, 3 A. Kapasite yaklaşıktır."},
    {"TIP32C", "PNP", "IS=1e-12 BF=75 VAF=80 IKF=2 ISE=2e-12 NE=1.6 BR=4 RB=1.2 RE=0.03 RC=0.12 CJE=300p CJC=180p TF=20n TR=1u XTB=1.5",
     "onsemi TIP31A/D", "Güç PNP. 100 V, 3 A, TIP31C'nin tamamlayıcısı. Kapasite yaklaşıktır."},
    {"2N3055", "NPN", "IS=5e-12 BF=80 VAF=100 IKF=4 ISE=1e-11 NE=1.6 BR=4 RB=0.5 RE=0.02 RC=0.08 CJE=800p CJC=400p TF=35n TR=2u XTB=1.5",
     "onsemi 2N3055/D", "Yüksek güç NPN. 60 V, 15 A, 4 A'de hFE 20-70. Kapasite yaklaşıktır."},
    {"MJ2955", "PNP", "IS=5e-12 BF=80 VAF=100 IKF=4 ISE=1e-11 NE=1.6 BR=4 RB=0.5 RE=0.02 RC=0.08 CJE=800p CJC=500p TF=35n TR=2u XTB=1.5",
     "onsemi 2N3055/D", "Yüksek güç PNP, 2N3055'in tamamlayıcısı. Kapasite yaklaşıktır."},

    {"2N7000", "VDMOSN", "VTO=2 KP=0.11 RD=0.5 RS=0.05 RG=50 LAMBDA=0.005 CGS=25p CGDMAX=30p CGDMIN=4p A=0.6 CJO=40p VJ=0.8 M=0.4 IS=1p N=1.3 RB=0.3",
     "onsemi 2N7000/D Rev. 8", "Küçük sinyal NMOS. 60 V, 200 mA. Geçit 2 V dolayında açılır."},
    {"2N7002", "VDMOSN", "VTO=2 KP=0.11 RD=1.5 RS=0.05 RG=50 LAMBDA=0.005 CGS=20p CGDMAX=25p CGDMIN=3p A=0.6 CJO=30p VJ=0.8 M=0.4 IS=1p N=1.3 RB=0.3",
     "onsemi NDS7002A/D (2N7000, 2N7002)", "2N7000'in SOT-23 kılıflı tipi. 60 V, 115 mA, 200 mW. İletim direnci en çok 7,5 Ω."},
    {"BS170", "VDMOSN", "VTO=1.95 KP=0.085 RD=0.2 RS=0.05 RG=40 LAMBDA=0.005 CGS=24p CGDMAX=30p CGDMIN=4p A=0.6 CJO=40p VJ=0.8 M=0.4 IS=1p N=1.3 RB=0.3",
     "onsemi BS170/D Rev. 7", "Küçük sinyal NMOS. 60 V, 500 mA, gfs 200 mS."},
    {"IRF520", "VDMOSN", "VTO=3.2 KP=6 RD=0.15 RS=0.03 RG=4 LAMBDA=0.003 CGS=320p CGDMAX=500p CGDMIN=25p A=0.5 CJO=550p VJ=0.8 M=0.45 IS=10p N=1.2 RB=0.03",
     "Vishay IRF520, belge 91017", "Güç NMOS. 100 V, 9,2 A, RDS(on) en çok 0,27 Ω."},
    {"IRF540N", "VDMOSN", "VTO=3.2 KP=40 RD=0.022 RS=0.006 RG=2 LAMBDA=0.003 CGS=1.1n CGDMAX=1.5n CGDMIN=70p A=0.5 CJO=1n VJ=0.8 M=0.5 IS=20p N=1.2 RB=8m",
     "Fairchild IRF540N Rev. C", "Güç NMOS. 100 V, 33 A, RDS(on) en çok 40 mΩ."},
    {"IRFZ44N", "VDMOSN", "VTO=3 KP=30 RD=0.008 RS=0.003 RG=2 LAMBDA=0.003 CGS=1.4n CGDMAX=1.5n CGDMIN=80p A=0.5 CJO=1.2n VJ=0.8 M=0.5 IS=20p N=1.2 RB=8m",
     "Infineon IRFZ44NPbF", "Güç NMOS. 55 V, 49 A, RDS(on) en çok 17,5 mΩ (VGS 10 V). Geçit 10 V ile sürülmelidir."},
    {"IRLZ44", "VDMOSN", "VTO=1.6 KP=70 RD=0.013 RS=0.004 RG=2 LAMBDA=0.003 CGS=3n CGDMAX=3n CGDMIN=120p A=0.5 CJO=3.5n VJ=0.8 M=0.45 IS=30p N=1.2 RB=6m",
     "Vishay IRLZ44, belge 91328", "Mantık seviyeli güç NMOS. 60 V, 50 A, 5 V geçitle tam açılır."},
    {"BS250", "VDMOSP", "VTO=-2 KP=0.07 RD=3 RS=0.2 RG=50 LAMBDA=0.005 CGS=45p CGDMAX=40p CGDMIN=6p A=0.6 CJO=50p VJ=0.8 M=0.4 IS=1p N=1.3 RB=0.5",
     "Diodes Inc. BS250P, DS33014", "Küçük sinyal PMOS. 45 V, 230 mA."},
    {"IRF9540", "VDMOSP", "VTO=-3.2 KP=12 RD=0.11 RS=0.02 RG=2 LAMBDA=0.003 CGS=1.25n CGDMAX=1.8n CGDMIN=100p A=0.5 CJO=2.4n VJ=0.8 M=0.45 IS=20p N=1.2 RB=0.02",
     "Vishay IRF9540, belge 91078", "Güç PMOS. 100 V, 19 A, RDS(on) en çok 0,20 Ω."},

    {"2N3819", "NJF", "VTO=-3.5 BETA=0.82m LAMBDA=2m RD=5 RS=5 CGS=5p CGD=3p PB=0.8 IS=10f", "Central Semiconductor 2N3819",
     "Genel amaçlı N kanallı JFET. IDSS 2-20 mA aralığının ortası (10 mA) seçilmiştir."},
    {"2N5457", "NJF", "VTO=-2.1 BETA=0.68m LAMBDA=2m RD=5 RS=5 CGS=5p CGD=3p PB=0.8 IS=10f", "onsemi 2N5457/D Rev. 6",
     "N kanallı JFET. IDSS tipik 3 mA."},
    {"BF245B", "NJF", "VTO=-3.2 BETA=1m LAMBDA=2m RD=5 RS=5 CGS=4p CGD=2p PB=0.8 IS=10f", "onsemi BF245A/D Rev. 0",
     "Yüksek frekans N kanallı JFET. IDSS 6-15 mA."},
    {"J111", "NJF", "VTO=-5 BETA=5m LAMBDA=3m RD=2 RS=2 CGS=14p CGD=14p PB=0.8 IS=50f", "onsemi J111/D Rev. 2",
     "Anahtarlama JFET'i. İletim direnci en çok 30 Ω."},
    {"2N5460", "PJF", "VTO=-2 BETA=0.65m LAMBDA=3m RD=5 RS=5 CGS=6p CGD=3p PB=0.8 IS=50f", "onsemi 2N5460/D Rev. 5",
     "P kanallı JFET. IDSS 1-5 mA."},
};

const char kOpamp[] = R"(Vos p a DC {VOS}
Rin a n {RIN}
Ib1 p 0 DC {IB+IOS/2}
Ib2 n 0 DC {IB-IOS/2}
Bg 0 b I={SR}*1n*tanh(6.2831853*{GBW}*V(a,n)/{SR})
Ra b 0 {A/(6.2831853*GBW*1n)}
Ca b 0 1n
Dh b hi DC
Dl lo b DC
Bh hi 0 V=V(vp)-{VHI}-0.35
Bl lo 0 V=V(vn)+{VLO}+0.35
Bi c 0 V={IMAX}*tanh(V(b,out)/({RO}*{IMAX}))
Bp vp out I=0.5*(V(c)+sqrt(V(c)*V(c)+1e-12))
Bn out vn I=0.5*(-V(c)+sqrt(V(c)*V(c)+1e-12))
Bq vp vn I={IQ}*tanh(V(vp,vn))
.model DC D(IS=1e-14 N=0.5)
Co out 0 10p
.ends)";

const char kComparator[] = R"(Vos p a DC {VOS}
Rin a n {RIN}
Ib1 p 0 DC {IB}
Ib2 n 0 DC {IB}
Bg 0 b I=tanh({A}*V(a,n))
Rb b 0 1
Cb b 0 {TD/0.69}
Bo out vn I=0.5*(1-tanh(20*(V(b))))*{ISINK}*tanh(V(out,vn)/{VS})
Bq vp vn I={IQ}*tanh(V(vp,vn))
Co out 0 10p
.ends)";

// Ortak uç "com" adını taşır, ngspice "gnd" adını 0 düğümü sayar.
const char kRegulator[] = R"(Bt t 0 V={VO}-0.5*({VO+VD}-V(in,com)+sqrt(({VO+VD}-V(in,com))*({VO+VD}-V(in,com))+1e-4))
Bx x 0 V={ILIM}*tanh((V(t)-V(out,com))/({RO}*{ILIM}))
Bo in out I=0.5*(V(x)+sqrt(V(x)*V(x)+1e-10))
Bq in com I={IQ}*0.5*(1+tanh(4*(V(in,com)-1)))
Rk out com 1meg
Co out com 100p
.ends)";

const char kNegativeRegulator[] = R"(Bt t 0 V={VO}-0.5*({VO+VD}-V(com,in)+sqrt(({VO+VD}-V(com,in))*({VO+VD}-V(com,in))+1e-4))
Bx x 0 V={ILIM}*tanh((V(t)-V(com,out))/({RO}*{ILIM}))
Bo out in I=0.5*(V(x)+sqrt(V(x)*V(x)+1e-10))
Bq com in I={IQ}*0.5*(1+tanh(4*(V(com,in)-1)))
Rk out com 1meg
Co out com 100p
.ends)";

// Mandal, histerezisli anahtarın durumudur ve t = 0'da sıfırlanmış başlar. Çıkış, deşarj ve mandal girişindeki küçük
// kapasiteler ani geçişlerde zaman adımının sıfıra inmesini önler.
const char kTimer[] = R"(R1 vcc ctrl 5k
R2 ctrl m 5k
R3 m com 5k
Bs s 0 V=0.5*(1+tanh(200*V(m,trig)))
Br r 0 V=0.5*(1+tanh(200*V(thr,ctrl)))
Bk k 0 V=0.5*(1+tanh(20*(V(rst,com)-0.7)))
Bx xx 0 V=V(k)*(V(s)-(1-V(s))*V(r))-(1-V(k))
Rx xx x 1k
Cx x 0 300p
V1 bir 0 1
S1 bir z x 0 MANDAL OFF
Rz z 0 1k
.model MANDAL SW(VT=0 VH=0.5 RON=1 ROFF=1g)
Rq z q 1k
Cq q 0 100p
Rt trig com 20meg
Rh thr com 20meg
Bv v 0 V=0.05+V(q)*(V(vcc,com)-1.35)
Bi c 0 V=0.2*tanh((V(v)-V(out,com))/(8*0.2))
Bp vcc out I=0.5*(V(c)+sqrt(V(c)*V(c)+1e-12))
Bn out com I=0.5*(-V(c)+sqrt(V(c)*V(c)+1e-12))
Bd dis com I=0.5*(1-tanh(20*(V(q)-0.5)))*0.2*tanh(V(dis,com)/0.6)
Bc vcc com I=2m*tanh(V(vcc,com))
Cd dis com 20p
Co out com 20p
.ends)";

const Row kBlocks[] = {
    {"LM741", "OPAMP", "A=2e5 GBW=1.17meg SR=0.5meg VOS=2m IB=80n IOS=20n RIN=2meg VHI=1 VLO=1 IMAX=25m RO=75 IQ=1.7m", "Texas Instruments LM741",
     "Klasik genel amaçlı opamp. Kazanç bant çarpımı, sayfadaki 0,3 µs yükselme süresinden hesaplanmıştır. Çıkış ±15 V beslemede ±14 V'a ulaşır."},
    {"LM358", "OPAMP", "A=1.4e5 GBW=1.2meg SR=0.5meg VOS=0.3m IB=10n IOS=0.5n RIN=10meg VHI=1.35 VLO=20m IMAX=40m RO=100 IQ=0.3m", "Texas Instruments LM358B",
     "Tek beslemeli çalışmaya uygun ikili opampın bir yarısı. Çıkış alt beslemeye kadar iner, üst beslemenin yaklaşık 1,4 V altında kalır."},
    {"LM324", "OPAMP", "A=1e5 GBW=1.2meg SR=0.5meg VOS=0.6m IB=10n IOS=0.5n RIN=10meg VHI=1.35 VLO=20m IMAX=40m RO=100 IQ=0.24m", "Texas Instruments LM324B",
     "LM358 ailesinin dörtlü tipi, bir opampı temsil eder."},
    {"TL072", "OPAMP", "A=2e5 GBW=5.25meg SR=20meg VOS=3m IB=65p IOS=5p RIN=1e12 VHI=1.5 VLO=1.5 IMAX=26m RO=100 IQ=1.4m", "Texas Instruments TL071, TL072, TL074",
     "JFET girişli, hızlı opamp. Giriş akımı pikoamper düzeyindedir."},
    {"TL082", "OPAMP", "A=2e5 GBW=5.25meg SR=20meg VOS=3m IB=65p IOS=5p RIN=1e12 VHI=1.5 VLO=1.5 IMAX=26m RO=100 IQ=1.4m", "Texas Instruments TL08xx",
     "JFET girişli ikili opampın bir yarısı. TL072 ile aynı yapıdadır, gürültüsü daha yüksektir."},
    {"TL081", "OPAMP", "A=2e5 GBW=5.25meg SR=20meg VOS=3m IB=65p IOS=5p RIN=1e12 VHI=1.5 VLO=1.5 IMAX=26m RO=100 IQ=1.4m", "Texas Instruments TL081",
     "JFET girişli tekli opamp."},
    {"OP07", "OPAMP", "A=4e5 GBW=0.6meg SR=0.3meg VOS=60u IB=1.8n IOS=0.8n RIN=33meg VHI=2 VLO=2 IMAX=25m RO=60 IQ=2.7m", "Texas Instruments OP07",
     "Düşük ofsetli hassas opamp. Çıkış akım sınırı (25 mA) sayfada verilmediğinden varsayımdır."},
    {"NE5532", "OPAMP", "A=1e5 GBW=12meg SR=5meg VOS=0.5m IB=200n IOS=10n RIN=300k VHI=2 VLO=2 IMAX=38m RO=30 IQ=3m", "Texas Instruments NE5532",
     "Düşük gürültülü ses opampı. Gürültü bu modelde yer almaz."},
    {"LM393", "KARSILASTIRICI", "A=2e5 VOS=0.37m IB=3.5n RIN=100meg TD=1u ISINK=16m VS=0.59 IQ=0.2m", "Texas Instruments LM393B",
     "Açık kollektör çıkışlı karşılaştırıcı. Çıkıştan beslemeye çekme direnci ister."},
    {"LM7805", "REGULATOR", "VO=5 VD=2 ILIM=2.1 RO=8m IQ=6m", "Texas Instruments LM340, LM7805", "Sabit +5 V regülatör, 1,5 A. Giriş en az 7 V olmalıdır."},
    {"L7809", "REGULATOR", "VO=9 VD=2 ILIM=2.2 RO=17m IQ=8m", "STMicroelectronics L78", "Sabit +9 V regülatör, 1,5 A. Giriş en az 11 V olmalıdır."},
    {"LM7812", "REGULATOR", "VO=12 VD=2 ILIM=1.5 RO=18m IQ=6m", "Texas Instruments LM340, LM7812", "Sabit +12 V regülatör. Giriş en az 14 V olmalıdır."},
    {"LM7815", "REGULATOR", "VO=15 VD=2 ILIM=1.2 RO=19m IQ=6m", "Texas Instruments LM340, LM7815", "Sabit +15 V regülatör. Giriş en az 17 V olmalıdır."},
    {"LM317", "AYARLI_REGULATOR", "VO=1.25 VD=2 ILIM=2.2 RO=5m IQ=50u", "Texas Instruments LM317",
     "Ayarlanabilir pozitif regülatör. Çıkış ile ADJ arasını 1,25 V tutar, ADJ akımı 50 µA'dir. En küçük yük akımı (3,5 mA) denetlenmez."},
    {"LM7905", "NEGATIF_REGULATOR", "VO=5 VD=1.1 ILIM=2.2 RO=10m IQ=1m", "Texas Instruments LM79xx", "Sabit −5 V regülatör."},
    {"LM7912", "NEGATIF_REGULATOR", "VO=12 VD=1.1 ILIM=2.2 RO=10m IQ=1.5m", "Texas Instruments LM79xx", "Sabit −12 V regülatör."},
    {"NE555", "ZAMANLAYICI", "", "Texas Instruments NE555", "Zamanlayıcı. Eşikler besleme geriliminin 1/3 ve 2/3'üdür, çıkış 200 mA'de sınırlanır."},
};

const char kTip120[] = R"(.subckt TIP120 c b e
Q1 c b x Q1N
Q2 c x e Q2N
R1 b x 8k
R2 x e 120
D1 e c DS
.model Q1N NPN(IS=1e-13 BF=90 VAF=100 IKF=0.3 RB=20 RC=1 CJE=100p CJC=60p TF=10n)
.model Q2N NPN(IS=2e-12 BF=90 VAF=100 IKF=4 RB=1 RE=0.03 RC=0.12 CJE=400p CJC=120p TF=25n)
.model DS D(IS=1e-11 N=1.2 RS=0.05 BV=80)
.ends)";
const char kTip125[] = R"(.subckt TIP125 c b e
Q1 c b x Q1P
Q2 c x e Q2P
R1 b x 8k
R2 x e 120
D1 c e DS
.model Q1P PNP(IS=1e-13 BF=90 VAF=100 IKF=0.3 RB=20 RC=1 CJE=100p CJC=90p TF=10n)
.model Q2P PNP(IS=2e-12 BF=90 VAF=100 IKF=4 RB=1 RE=0.03 RC=0.12 CJE=400p CJC=180p TF=25n)
.model DS D(IS=1e-11 N=1.2 RS=0.05 BV=80)
.ends)";
const char kThyristor[] = R"(.subckt EDU_SCR a g k
Q1 b x a QP
Q2 x b s QN
Rg g b 30
Rk b k 300
Rs s k 20m
.model QP PNP(IS=1e-13 BF=1.5 RC=0.02 CJE=50p CJC=30p TF=200n BV=400)
.model QN NPN(IS=1e-13 BF=60 RC=0.02 CJE=80p CJC=30p TF=100n)
.ends)";
const char kOptocoupler[] = R"(.subckt EDU_OPTO a k c e
D1 a x DL
Vs x k 0
Rf f 0 1
Cf f 0 3u
Bf 0 f I=I(Vs)
Bc c e I={CTR}*0.5*(V(f)+sqrt(V(f)*V(f)+1e-14))*tanh(V(c,e)/0.12)
Rc c e 1g
.model DL D(IS=1e-14 N=1.6 RS=2 CJO=50p BV=6 IBV=10u)
.ends)";

ModelInfo info(const char* name, const char* type, const QString& text, const char* source, const char* notes)
{
    ModelInfo m;
    m.name = QString::fromUtf8(name);
    m.type = QString::fromUtf8(type);
    m.text = text;
    const bool generic = !*source;
    m.source = generic ? QStringLiteral("Devre Atölyesi, eğitim amaçlı genel parametreler")
                       : QString::fromUtf8(source) + QStringLiteral(" veri sayfası. Parametreler tablo değerlerinden hesaplandı");
    m.license = QStringLiteral("Projeyle birlikte dağıtılır, üretici SPICE dosyası içermez");
    m.verifiedOn = QStringLiteral("2026-12-17, ngspice 46");
    m.notes = QString::fromUtf8(notes);
    m.genericPart = generic;
    return m;
}

}

namespace Library {

QVector<ModelInfo> partModels()
{
    QVector<ModelInfo> out;
    for (const Row& r : kRows) {
        const QString type = QString::fromLatin1(r.type);
        const bool power = type.startsWith(QStringLiteral("VDMOS"));
        out << info(r.name, r.type,
                    QStringLiteral(".model %1 %2(%3%4)")
                        .arg(QString::fromLatin1(r.name), power ? QStringLiteral("VDMOS") : type,
                             !power ? QString() : type.endsWith(u'P') ? QStringLiteral("PCHAN ") : QStringLiteral("NCHAN "), QString::fromLatin1(r.params)),
                    r.source, r.notes);
    }
    for (const Row& r : kBlocks) {
        const QString type = QString::fromLatin1(r.type);
        const char *pins = "p n vp vn out", *body = kOpamp;
        if (type == u"KARSILASTIRICI") body = kComparator;
        else if (type == u"NEGATIF_REGULATOR") pins = "in com out", body = kNegativeRegulator;
        else if (type.endsWith(QStringLiteral("REGULATOR"))) pins = "in com out", body = kRegulator;
        else if (type == u"ZAMANLAYICI") pins = "com trig out rst ctrl thr dis vcc", body = kTimer;
        out << info(r.name, r.type,
                    QStringLiteral(".subckt %1 %2 %3\n%4").arg(QString::fromLatin1(r.name), QString::fromLatin1(pins), QString::fromLatin1(r.params), QString::fromLatin1(body)),
                    r.source, r.notes);
    }
    out << info("TIP120", "DARLINGTON_NPN", QString::fromLatin1(kTip120), "onsemi TIP120/D",
                "Darlington güç NPN. 60 V, 5 A. İki transistör ve iç dirençlerle (8 kΩ, 120 Ω) kurulmuştur. Kapasite yaklaşıktır.")
        << info("TIP125", "DARLINGTON_PNP", QString::fromLatin1(kTip125), "onsemi TIP120/D", "Darlington güç PNP, TIP120'nin tamamlayıcısı.")
        << info("TIP122", "DARLINGTON_NPN", QString::fromLatin1(kTip120).replace(QStringLiteral(".subckt TIP120"), QStringLiteral(".subckt TIP122")), "onsemi TIP120/D",
                "Darlington güç NPN. 100 V, 5 A. TIP120 ile aynı yapıdadır, gerilim sınırı yüksektir.")
        << info("TIP127", "DARLINGTON_PNP", QString::fromLatin1(kTip125).replace(QStringLiteral(".subckt TIP125"), QStringLiteral(".subckt TIP127")), "onsemi TIP120/D",
                "Darlington güç PNP. 100 V, 5 A, TIP122'nin tamamlayıcısı.")
        << info("EDU_SCR", "TRISTOR", QString::fromLatin1(kThyristor), "",
                "Genel tristör, iki transistörlü eşdeğer. Kapı akımıyla tetiklenir, akım tutma değerinin altına inince söner. Üretici parçası değildir.")
        << info("EDU_OPTO", "OPTOKUPLOR", QString::fromLatin1(kOptocoupler).replace(QStringLiteral("a k c e\n"), QStringLiteral("a k c e CTR=1\n")), "",
                "Genel optokuplör, akım aktarma oranı %100, gecikme yaklaşık 3 µs. Üretici parçası değildir.");
    return out;
}

}
