# Sürüm notları

## 1.4.0, 18 Aralık 2026

- Açılış ekranı bütün ekranı kaplar. Yükleme adımları gerçekten çalışır: ayarlar, bileşen kütüphanesi, SPICE modelleri, hazır devreler, çözücünün küçük bir gerilim bölücüyle denenmesi ve ana pencerenin kurulması. Her adımın sonucu ve süresi yazılır, hata varsa kırmızı görünür.
- Düğmeler, açılır listeler, sekmeler ve panel başlıkları hafif kabartmalı. Basılı ve seçili durumlar içe göçük çizilir. Paneller, üst şerit ve durum çubuğunda ince kâğıt dokusu var. Şema tuvali düz kaldı.
- Boş şemada ilk adımları anlatan not görünür.
- Geri al ve Yinele komutları neyi geri alacaklarını yazar ("Geri al: Değer değiştir"); geri alınca durum çubuğunda bildirilir.
- Program ilk açılışta ekranı kaplayacak büyüklükte açılır, sonra bırakılan boyut korunur.

## 1.3.0, 18 Aralık 2026

- Alt bölmede yeni "Hesap" sekmesi. Seçili elemanın uç gerilimleri, akımları ve gücü formülüyle, değerlerin yerine konduğu haliyle ve sonucuyla yazılır. Formülün sonucu simülatörün bulduğu değerle yan yana gösterilir, fark yüzde olarak yazılır.
- Hesaplanan elemanlar: direnç, lamba, NTC, LDR, potansiyometre, kondansatör, bobin, diyot, LED, Schottky, varikap, zener, BJT, Darlington, MOSFET, güç MOSFET'i, JFET, opamp, karşılaştırıcı, sabit ve ayarlı regülatör, 555, köprü diyot, trafo, kaynaklar ve bağımlı kaynaklar.
- Devreden tanınan düzenler: BJT gerilim bölücülü ve sabit baz kutuplaması (Thevenin eşdeğeri, yük doğrusu, Q noktası), zener regülatörü, RC ve RL zaman sabiti, eviren, evirmeyen, izleyici ve integral alıcı opamp, LM317 çıkış formülü, 555 kararsız ve tek kararlı çalışma.
- Parça numaralı 74 modelin veri sayfası kaydı: üretici belgesinin adı, adresi ve en büyük değerleri. Hesap sekmesinde ve Model yöneticisinde görünür. Gerilim, akım veya güç sınırı aşılırsa uyarı yazılır. PDF belgeleri pakete konmaz, üreticinin sitesine bağlantı verilir.
- Yeni parçalar: 1N4002, 1N4004, 1N5818, BAT54, BC546B, BC548B, BC556B, BC558B, BD135-16, BD136-16, TIP122, TIP127, 2N7002, IRFZ44N, TL082, L7809 ve 13 yeni 1N47xxA zener. Kütüphane 162 satır.
- Özellikler bölümüne "Formüllü hesap" düğmesi eklendi.

## 1.2.0, 17 Aralık 2026

- Kütüphane 133 satıra çıktı: parça numaralı diyot, zener, LED, BJT, Darlington, MOSFET, JFET, opamp, karşılaştırıcı, regülatör, 555, tristör, optokuplör, trafo ve bağımlı kaynaklar.
- 60 hazır devre, 11 başlık altında. Doğrultucu, kırpıcı ve kenetleyicilerin pozitif ve negatif halleri ayrı devrelerdir.
- Tel, elemanın boş ucundan sürüklenerek çekilir.
- Menü ve araç çubuğu tek satıra indi. Multimetre ve Çözücü bölümleri katlanır. Gerilim kutuları araç çubuğundan açılıp kapanır.
- Değer tarama, eğri saklama, iki nokta arası gerilim izi.
- Diyot ve transistörlerin çalışma bölgesi Özellikler bölümünde.
- PDF deney raporu, şema ve grafiği panoya kopyalama, sekmeler arası kes, kopyala, yapıştır.
- Ölçüm tablosuna ortalama, etkin değer, frekans ve güç eklendi.
- Çözücü hataları nedeni ve öneriyi birlikte yazar.
- Proje dosyası şeması 2 olarak kaldı. Gerilim farkı izi 1.1.0'da yalnız artı ucun gerilimi olarak görünür.

## 1.1.0, 17 Aralık 2026

- Frekans analizi: kazanç (dB) ve faz eğrisi, tepe kazanç ve −3 dB frekansları.
- DC tarama: bir kaynağı tarayıp I-V veya geçiş eğrisi çizer. İkinci kaynakla eğri ailesi, isteğe bağlı yük doğrusu.
- Eleman akımları sağ tık menüsünden grafiğe eklenir.
- Dört yeni ders devresi: RC alçak geçiren filtre, ortak emiterli yükselteç, diyot eğrisi, transistör çıkış eğrileri.
- Sağ bölmedeki çözücü ayarları küçük ekranda kayar.
- Proje dosyası şeması 2 oldu. 1.0.0 dosyaları açılır. 1.1.0 ile kaydedilen dosyayı 1.0.0 açmaz.

## 1.0.0, 17 Aralık 2026

İlk sürüm. Şema düzenleyici, 21 bileşen, ngspice ile çalışma noktası ve geçici rejim çözümü, multimetre, osiloskop grafiği, 6 ders devresi, model içe alma, PNG/SVG/PDF/CSV/SPICE aktarımı, kurtarma kaydı, açık ve koyu tema.

## Sistem gereksinimleri

- 64 bit Windows 10 (1809) veya Windows 11
- 1280 × 720 veya üstü ekran (etkin çözünürlük)
- 200 MB boş alan. İnternet gerekmez.

## Bilinen sınırlar

- Kullanıcının alt devre (`.subckt`) modeli içe alınamaz. Opamp, regülatör ve 555 programın kendi modelleriyle çalışır.
- Değer tarama bir seferde tek özellik ve en çok 10 değer alır.
- Ω modu opamp, regülatör ve 555 gibi blok elemanları hesaba katmaz.
- Frekans analizi küçük sinyal çözümüdür, kırpılma ve bozulmayı göstermez. Diyot, BJT ve MOSFET akımları bu analizde okunamaz. Bunlarda uç gerilimleri veya seri ampermetre kullanılır.
- Eğri ailesinde şemadaki değerler, Ölçümler tablosu ve multimetre ilk eğriye aittir. En çok 12 eğri ve 20 000 tarama noktası kabul edilir.
- Parça numaralı modeller veri sayfası değerlerinden hesaplandı, üreticinin SPICE modeli değildir. `EDU_` ile başlayanlar genel modeldir. Sıcaklık sabittir (27 °C). Tolerans alanı çözüme etki etmez.
- Anahtarın durumu çözüm boyunca değişmez.
- Hesap sekmesi devre düzenini bağlantılardan tanır. Tanımadığı düzende yalnız elemanın kendi formüllerini yazar, kutuplama veya kazanç formülü uydurmaz. Frekans analizinde yalnız direnç, kondansatör ve bobin hesaplanır.
- Geçici rejimde ngspice'ın trapez yöntemi kondansatör ve diyot akımında adım adım küçük salınım üretebilir. Hesap sekmesi kondansatör akımını kısa bir aralığın ortalamasıyla karşılaştırır; multimetre ve şemadaki anlık akım bu salınımı gösterebilir.
- Elektriksel elemanlar her zaman 12 birimlik ızgaraya oturur. "Yazıları ızgaraya oturt" yalnız etiketleri etkiler.
- Bir proje tek şema sayfasıdır. Birden çok proje sekmelerde açılabilir.
- Program dijital imza taşımaz, SmartScreen ilk açılışta uyarı gösterebilir.
- Program ayrı, temiz bir Windows kurulumunda denenmedi. Paket, PATH'te Qt ve ngspice yokken bu bilgisayarda denendi.
- ngspice 46 ve Qt 6.6.2 kullanıldı, ikisi de son sürüm değildir. Gerekçe docs/03-TEKNIK-MIMARI.md sonundadır.
