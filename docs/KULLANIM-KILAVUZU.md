# Devre Atölyesi kullanım kılavuzu

## Başlamak

`DevreAtolyesi.exe` dosyasını çalıştırın. Kurulum ve internet gerekmez. Klasördeki dosyaları birbirinden ayırmayın. Açılış ekranı bütün ekranı kaplar ve 10 saniye sürer. Bu sırada ayarlar, kütüphane, modeller ve hazır devreler okunur, çözücü küçük bir devreyle denenir; her adımın sonucu ve süresi "Başlatma kaydı" kutusunda yazar. Çözücü denemesi başarısız olursa orada kırmızıyla görünür. Tıklayarak veya Esc ile geçebilirsiniz. İlk pencerede boş devre, örnek veya son projeyi seçin.

## Devre çizmek

1. Soldaki listeden bir bileşene tıklayın, sonra tuvale tıklayın. Sürükleyip bırakmak da olur. R döndürür, Esc bitirir.
2. Tel çekmek için elemanın boş ucuna basıp başka bir uca veya tele sürükleyin. Uca bir kez tıklayıp hedefe tıklamak da olur. Araya köşe koymak için boş noktaya tıklayın. W tuşu tel aracını sürekli açık tutar.
3. Her devreye bir Toprak elemanı bağlayın.
4. Elemanı seçip E'ye basın ve değerini yazın. `4,7k`, `4k7`, `100n`, `1M` yazımları kabul edilir. Küçük m mili, büyük M megadır.

Kesişen teller nokta yoksa bağlı değildir. Bağlamak için kesişime sağ tıklayıp "Kesişen telleri burada bağla" komutunu seçin. Aynı adı taşıyan net etiketleri birbirine bağlı sayılır.

Ctrl+C, Ctrl+X ve Ctrl+V seçili devre parçasını sekmeler arasında da taşır.

## Kütüphane ve hazır devreler

Soldaki "Bileşenler" sekmesinde 162 satır vardır: pasif elemanlar, kaynaklar, diyot, zener, LED, BJT, MOSFET, JFET, opamp, regülatör, 555, tristör, optokuplör. Arama kutusu ad, parça numarası ve türe bakar.

"Hazır devreler" sekmesinde 60 devre konularına göre durur: doğrultucular, kırpıcılar, kenetleyiciler, opamp devreleri, filtreler, regülatörler, transistör devreleri, 555 ve karakteristik eğriler. Çift tıklayınca yeni sekmede açılır. "Ders notu" sekmesinde deney adımları yazar.

## Çözmek

Araç çubuğundan analizi seçin ve F5'e basın.

- **Çalışma noktası (.op):** DC gerilim ve akımlar.
- **Geçici rejim (.tran):** zamana bağlı çözüm. Süre ve en büyük adım sağdaki Çözücü bölümündedir.
- **Frekans analizi (.ac):** küçük sinyal frekans cevabı. Giriş kaynağına 1 birim genlik uygulanır, bu yüzden çıkış gerilimi doğrudan kazançtır. Kaynağın kendi genliği bu analizi etkilemez.
- **DC tarama (.dc):** bir kaynağın değerini adım adım değiştirir. "Eğri ailesi" ikinci kaynağın her değeri için ayrı eğri çizer. "Yük doğrusu" akım grafiğine I = (E − V) / R doğrusunu ekler.

İlk çözümden sonra değer değiştikçe analiz kendiliğinden yenilenir. Eski sonuçlar eğik ve soluk yazılır, "Güncel değil" işareti görünür. Bir sorun varsa alttaki Mesajlar sekmesi açılır. Satırı seçip "Ögeye git" düğmesine basın.

## Ölçmek

- **Multimetre:** Modu seçin, + ve − uç düğmelerine basıp şemada tel veya pin tıklayın. AC modları geçici rejim çözümünün seçtiğiniz aralıktaki RMS değeri, frekans analizinde okunan frekanstaki genliktir. Ω modunda bütün kaynaklar kapatılır ve 1 mA test akımı verilir.
- **Voltmetre elemanı** paralel, **Ampermetre elemanı** seri bağlanır. Eksi akım, akımın ok yönünün tersine aktığını gösterir.
- **Grafik:** Tele çift tıklayın veya P ile Prob aracını seçin. Grafikte sürüklemek seçilen süreye yakınlaşır, çift tıklama geri döner. C ile açılan A ve B imleçlerini sürükleyerek fark ölçün. Şemadaki gerilimler A imlecinin bulunduğu noktayı gösterir.
- **Bode eğrisi:** Frekans analizinde sol eksen dB, sağ eksen fazdır. Tepe kazanç ve −3 dB frekansları iz adlarının altında yazar, imleçler açıkken yerlerini imleç tablosu alır.
- **Akım izi:** Elemana sağ tıklayın ve "akımını grafiğe ekle veya kaldır" komutunu seçin.
- **İki nokta arası gerilim:** Shift+P ile önce artı, sonra eksi ucu tıklayın. Farkın eğrisi grafiğe eklenir.
- **Ölçüm tablosu:** Her gerilim, akım ve güç için en küçük, en büyük, tepeden tepeye, ortalama, etkin değer ve frekans. "Tabloyu kopyala" ile Excel'e yapıştırılır.
- **Çalışma bölgesi:** Diyot veya transistör seçiliyken Özellikler bölümünde kesim, aktif, doyma veya kırılma durumu ve uç gerilimleri yazar.
- **Hesap:** Bir eleman seçip alt bölmedeki "Hesap" sekmesini açın (veya Özellikler'deki "Formüllü hesap" düğmesine basın). Her satırda formül, değerlerin yerine konmuş hali ve sonuç yazar. Örneğin transistörde V<sub>BE</sub> = V<sub>B</sub> − V<sub>E</sub>, β = I<sub>C</sub>/I<sub>B</sub>, g<sub>m</sub> = I<sub>C</sub>/V<sub>T</sub>; gerilim bölücülü kutuplamada Thevenin eşdeğeri ve yük doğrusu. Formülün sonucu simülatörün değeriyle karşılaştırılır. Geçici rejimde değerler okuma noktasındandır; grafikte tıklayarak noktayı değiştirin. Parça numaralı elemanlarda veri sayfasının en büyük değerleri ve üreticinin PDF bağlantısı en altta yazar, sınır aşılırsa kırmızı uyarı çıkar.
- **CSV:** Grafik > CSV olarak aktar. Ayırıcı noktalı virgül, ondalık ayırıcı virgüldür; Türkçe Excel doğrudan açar.

## Değerleri karşılaştırmak

- **Değer tara (F9):** Bir eleman seçip değerleri yazın, örneğin `1k; 2k2; 4k7`. Devre her değerle çözülür, eğriler aynı grafikte görünür. Şemadaki değer değişmez.
- **Eğrileri sakla (K):** Ekrandaki eğriyi tutar. Değeri değiştirip yeniden çözünce eskisiyle yan yana kalır. Shift+K siler.

## Kaydetmek ve aktarmak

Ctrl+S projeyi `.devreatolyesi` dosyasına yazar. Dosya > Dışa aktar altında PNG, SVG, PDF ve SPICE netlisti vardır. Ctrl+P şema, eleman listesi, grafik, ölçümler ve yorumunuzla PDF deney raporu hazırlar. Ctrl+Shift+C şemayı, Grafik menüsündeki komut grafiği görsel olarak panoya alır. Program beklenmedik biçimde kapanırsa sonraki açılışta kaydedilmemiş çalışmayı geri getirmeyi önerir.

## Kendi modelinizi eklemek

Kütüphane > SPICE modeli içe al. D, NPN, PNP, NMOS ve PMOS türündeki `.model` satırları alınır. Kaynağı ve lisansı yazın; bu bilgiler Model yöneticisinde görünür. Aynı adda model varsa yeni ad, değiştirme veya atlama seçenekleri sunulur.

Bütün kısayollar F1 ile açılır. Windows "bilinmeyen yayımcı" uyarısı verirse bunun nedeni programın dijital imza taşımamasıdır.

Sonuçlar eğitim amaçlı simülasyondur, gerçek donanım ölçümü veya güvenlik onayı yerine geçmez.
