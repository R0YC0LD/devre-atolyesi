# Sürüm notları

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
- Elektriksel elemanlar her zaman 12 birimlik ızgaraya oturur. "Yazıları ızgaraya oturt" yalnız etiketleri etkiler.
- Bir proje tek şema sayfasıdır. Birden çok proje sekmelerde açılabilir.
- Program dijital imza taşımaz, SmartScreen ilk açılışta uyarı gösterebilir.
- Program ayrı, temiz bir Windows kurulumunda denenmedi. Paket, PATH'te Qt ve ngspice yokken bu bilgisayarda denendi.
- ngspice 46 ve Qt 6.6.2 kullanıldı, ikisi de son sürüm değildir. Gerekçe docs/TEKNIK-MIMARI.md sonundadır.
