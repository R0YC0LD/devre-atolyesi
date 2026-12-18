# Devre Atölyesi

**Elektronik 1 dersi proje ödevi.** Marmara Üniversitesi, Elektrik-Elektronik Mühendisliği, 3. dönem.

Hazırlayan: **Onur Teryakioğlu**

Windows'ta çalışan Türkçe devre çizim ve simülasyon programı. Devreyi çizersiniz, program ngspice ile çözer, gerilim ve akımları şemada, grafikte ve multimetrede gösterir. İnternet gerekmez.

<a href="https://github.com/R0YC0LD/devre-atolyesi/releases/latest/download/DevreAtolyesi.zip"><img src="docs/gorseller/indir.svg" alt="Windows için indir" width="340"></a>

Zip dosyasını bir klasöre çıkarın ve `DevreAtolyesi.exe` dosyasını çalıştırın. Kurulum yoktur. Program dijital imza taşımadığı için Windows ilk açılışta "bilinmeyen yayımcı" uyarısı verebilir.

![Açılış ekranı: başlatma kaydı ve proje künyesi](docs/gorseller/acilis.png)

Açılış ekranında program kütüphaneyi, modelleri ve hazır devreleri okur, çözücüyü küçük bir devreyle dener. Her adımın sonucu ve süresi sağdaki kayıtta yazar; bir şey eksikse orada kırmızıyla görünür.

## Ana pencere

![Simetrik besleme devresi ve geçici rejim grafiği](docs/gorseller/ana-pencere.png)

## İlk devre

![Köprü doğrultucunun adım adım çizilip çözülmesi](docs/gorseller/kurulum.gif)

Boş şemada bu adımlar tuvalin ortasında da yazar.

1. Soldaki **Bileşenler** listesinden elemana, sonra tuvalde koyacağınız yere tıklayın. Yerleştirirken `R` döndürür.
2. Elemanın boş ucuna basın, başka bir uca sürükleyip bırakın. Tel çekilir.
3. Devreye bir **Toprak** elemanı bağlayın.
4. Elemanı seçip `E` ile değerini yazın: `4k7`, `100n`, `2,2M`.
5. Üstten analiz türünü seçin, `F5` ile çözün.
6. Grafikte görmek istediğiniz tele çift tıklayın.

Çizmeden denemek için **Hazır devreler** sekmesinden bir devreye çift tıklayıp `F5`'e basın.

## 60 hazır devre

![Hazır devreler listesi ve zenerli kırpıcı](docs/gorseller/hazir-devreler.png)

| Başlık | Örnekler |
|---|---|
| Doğrultucular | Yarım dalga, orta uçlu, köprü, filtreli, simetrik besleme, gerilim katlayıcı. Pozitif ve negatif çıkışlı |
| Kırpıcılar | Seri, paralel ve öngerilimli. Pozitif ve negatif, çift taraflı, zenerli |
| Kenetleyiciler | Pozitif ve negatif, öngerilimli |
| Opamp | Eviren, evirmeyen, izleyici, toplayıcı, fark, integral, türev, karşılaştırıcı, Schmitt, hassas doğrultucu |
| Transistör | Kutuplama, ortak emiterli yükselteç, emiter izleyici, akım aynası, fark çifti, JFET yükselteç, CMOS evirici |
| Filtre, besleme, 555 | RC, RLC, Sallen-Key, LM7805, LM317, kare dalga üreteci, tek darbe |
| Karakteristik eğriler | Diyot, zener, BJT, MOSFET, JFET |

Her devrenin **Ders notu** sekmesinde amacı ve deney adımları yazar.

## Neler yapılır

### Değerleri karşılaştırma

`F9` bir elemanı birkaç değerle çözer ve eğrileri üst üste çizer. `K` o anki eğriyi saklar.

![R1 direncinin dört değeri için RC eğrileri](docs/gorseller/deger-tarama.png)

### Frekans cevabı

Kazanç, faz, tepe kazanç ve −3 dB frekansları.

![Ortak emiterli yükselteç ve Bode eğrisi](docs/gorseller/bode.png)

### Karakteristik eğriler

Kaynak tarama, eğri ailesi ve yük doğrusu.

![Transistör çıkış eğrileri](docs/gorseller/transistor-egrileri.png)

### Çalışma bölgesi

Transistör veya diyot seçiliyken kesim, aktif, doyma ya da kırılma durumu ile uç gerilimleri sağda yazar.

![Aktif bölgedeki transistörün değerleri](docs/gorseller/calisma-bolgesi.png)

### Formüllü hesap

Bir eleman seçip alttaki "Hesap" sekmesini açın. Her satırda formül, değerlerin yerine konmuş hali ve sonuç yazar; sonuç simülatörün bulduğu değerle karşılaştırılır. Transistörde V<sub>BE</sub>, V<sub>CE</sub>, β, g<sub>m</sub>, r<sub>π</sub>, gerilim bölücülü kutuplamanın Thevenin eşdeğeri ve yük doğrusu; zenerde regülatör hesabı; opampta kazanç; 555'te frekans ve doluluk oranı bulunur. Parça numaralı elemanlarda veri sayfasının en büyük değerleri ve üreticinin PDF bağlantısı da yazar, sınır aşılırsa uyarı çıkar.

![Ortak emiterli devrede transistörün formüllü hesabı](docs/gorseller/hesap-transistor.png)

![555 kararsız çalışmada frekans hesabı](docs/gorseller/hesap-555.png)

### Deney raporu ve koyu tema

`Ctrl+P` şemayı, eleman listesini, grafiği, ölçümleri ve yorumunuzu tek PDF'te toplar. Koyu tema Araçlar > Ayarlar altındadır.

![Koyu temada 555 kare dalga üreteci](docs/gorseller/koyu-tema.png)

## Kütüphane

162 satır: direnç, kondansatör, bobin, trafo, kaynaklar, 1N4148 ve 1N4007 gibi diyotlar, Schottky, zener, LED, BC547 ve 2N3904 gibi transistörler, Darlington, MOSFET, JFET, opamp, regülatör, 555, tristör, optokuplör. Parça numaralı modeller veri sayfalarındaki değerlerden hesaplandı, üreticinin kendi SPICE modeli değildir. 74 parçanın veri sayfası kaydı (en büyük değerler ve üreticinin bağlantısı) programdadır; PDF dosyaları pakete konmaz. Kendi `.model` satırlarınızı da ekleyebilirsiniz.

## Kısayollar

| Tuş | İş |
|---|---|
| `F5` | Çöz |
| `W` | Tel aracı |
| `P`, `Shift+P` | Net gerilimini, iki nokta arası gerilimi grafiğe ekle |
| `R` | Döndür |
| `E` | Değeri düzenle |
| `Ctrl+Z`, `Ctrl+Y` | Geri al, yinele. Menüde neyin geri alınacağı yazar |
| `F9`, `K` | Değer tara, eğrileri sakla |
| `C` | Grafik imleçleri |
| `Ctrl+P` | Deney raporu |
| `F1` | Bütün kısayollar |

## Belgeler

- [Kullanım kılavuzu](docs/KULLANIM-KILAVUZU.md)
- [Sürüm notları, sistem gereksinimleri ve bilinen sınırlar](docs/SURUM-NOTLARI.md)
- [Kaynaktan derleme](docs/DERLEME.md)
- [Teknik mimari](docs/TEKNIK-MIMARI.md) ve [dosya biçimi](docs/DOSYA-BICIMI.md)
- [Üçüncü taraf yazılımlar ve lisansları](THIRD_PARTY_NOTICES.md)

Sonuçlar eğitim amaçlı simülasyondur, gerçek donanım ölçümü veya güvenlik onayı yerine geçmez.
