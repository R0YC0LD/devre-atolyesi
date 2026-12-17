# 3. Teknik mimari

## Önerilen teknoloji

- **Dil:** C++17+
- **Arayüz:** Qt 6 Widgets; özel şema çizim yüzeyi için **QGraphicsScene / QGraphicsView** ve özel **QGraphicsItem** sınıfları.
- **Derleme:** CMake; Windows x64 için tek bir toolchain seç (MSVC veya MinGW) ve README'de sabitle.
- **Çözücü:** ngspice shared library (**libngspice** / Windows DLL) üzerinden C API. İlk aşamada CLI fallback yalnızca hata ayıklama seçeneği olabilir.
- **Grafik:** Qt Charts kullanılacaksa seçilen sürüm ve lisansı ayrıca doğrula; lisans/kurulum karmaşası varsa uygulama içi **QPainter** tabanlı özel plot tercih et.
- **Proje verisi:** sürümlenmiş JSON şema; proje dosyası **.devreatolyesi**. Otomatik kaydetme ayrı kurtarma kopyasıdır.
- **Dağıtım:** Qt çalışma zamanı ve ngspice bağımlılıklarını içeren taşınabilir klasör ve/veya Windows installer. Kurulum paketi oluşturulmadan önce tüm üçüncü taraf bildirimleri eklenmiş olmalı.

Qt Graphics View, seçilebilir ve etkileşimli 2B nesneler, zoom/rotation ve sahne çizimi için uygundur. ngspice, kütüphane biçiminde başka uygulamalarla entegre edilebilir; paylaşımlı kütüphane API'si için resmi kullanıcı kılavuzunun ilgili bölümü incelenmelidir. Her iki öneri de prototipte küçük bir dikdörtgen/direnç sahnesi ve bir RC transient ile doğrulansın.

## Katmanlar

1. **Domain / CircuitModel:** Component, Pin, Net, WireSegment, Probe, AnalysisSettings. Arayüz kütüphanesinden ve çözücü adaptöründen bağımsız.
2. **Library:** symbol geometry, default properties, SPICE mapping, parameter validation, provenance/license metadata.
3. **Editor:** component/wire items, grid, selection, property panel, undo stack, autosave.
4. **Connectivity:** fiziksel pinler ve wire-segment uçlarından net çıkarımı; birleşen noktalar ve kesişen ama bağlanmayan çizgiler ayrımı.
5. **NetlistBuilder:** modelden deterministik SPICE netlisti üretir; harita tablosuyla refdes ↔ SPICE device ↔ pin/net bağını korur.
6. **SimulatorAdapter:** ngspice başlatma, komutlar, callback'ler, veri toplama, hata çevirisi, temiz kapatma. UI thread'den ayrı worker.
7. **Measurement:** node voltajı, dal akımı, direnç ölçümü, SI önekleri, tazelik/çözüm kimliği.
8. **Results UI:** mesaj günlüğü, multimetre, scope ve plot.
9. **Persistence:** JSON serialize/deserialize, schema migration, autosave/recovery, dışa aktarım.

## Devre veri modeli

Her bileşende sabit ID, refdes, libraryId, sembol yönü/konumu, pin listesi, kullanıcı özellikleri ve SPICE model eşlemesi olur. Görsel sembolün pin koordinatı ayrı tanımlanır; pin adı ve elektriksel düğüm id'si net modelinden gelir. Tel, eklem ve köşeleriyle saklanır. Aynı düğüme bağlanan farklı çizim segmentleri tek elektriksel nete dönüşür.

Model olay güdümlü olmalı: **componentPropertyChanged**, **topologyChanged**, **analysisSettingsChanged**. Bu olaylar kaydetme, ERC, şema görünümü ve simülasyon geçersizleştirmesini günceller. UI item veriyi sahiplenmez; yalnız modelin görünümüdür.

Önerilen dosya alanları: **schemaVersion**, **applicationVersion**, **title**, **sheets**, **components**, **wires**, **junctions**, **netLabels**, **probes**, **analysis**, **viewState**, **librarySources**. Dosyaya her değer için birim ve gösterim biçimi kaydedilsin; ör. 10 kΩ hem SI sayısı **10000** hem birim **ohm**, ekran etiketi ayrıca türetilebilir.

## Anlık güncelleme ve yarış durumu

1. Kullanıcı özellik alanını onaylar veya geçerli değeri girer.
2. Domain modeli değeri doğrular; geçersiz girdide eski değer korunur ve açıklayıcı hata gösterilir.
3. Etiket/Properties görünümü aynı event loop turunda yenilenir.
4. Önceki çözücü işi varsa iptal işareti verilir veya sonuç eskidi diye atılır.
5. Kısa debounce (öneri 150–300 ms) sonrası en yeni model sürümü için netlist üretilir ve worker'a iletilir.
6. Worker sonucu **modelRevision** ve **simulationRunId** ile yollar. Görünüm yalnız son revizyona ait sonucu kabul eder.
7. Zaman grafiği eski sonucu gri/soluk gösterip yeni çözüm gelene kadar “güncel değil” diye işaretleyebilir; eski veri yeni veri gibi sunulmaz.

## SPICE ve analiz

- Netlistte referans düğüm **0** olmalı; bir toprak sembolü tek başına yoksa ERC bildirimi.
- İlk sürümde çalışma noktası **.op**, transient **.tran**. Analiz ayarı birimleri ve makul sınırları kontrol eder.
- Bileşen pin-net sırası sembol çizimine göre sabit dokümante edilir. Direnç R, kapasitör C, bobin L, kaynak V/I, diyot D, BJT Q, MOSFET M olarak eşlenir.
- Her komponent türü için basit doğrulanmış SPICE fixture'ı ve beklenen temel ilişki/formül dokümante edilir; karşılaştırma gerçek ngspice sonuçlarında yapılır.
- İlk sürümde AC multimetre, transient sonucunun seçili zaman penceresindeki RMS değerini hesaplar. Frekans-domain küçük-sinyal analizi ayrı sonraki özellik olarak ele alınır.
- Opamp ve üretici makromodeli ancak model uyumluluk katmanı ve lisans doğrulaması varsa eklenir.
- Düğüm gerilimi ngspice vector'den okunur. Akım için ilgili source branch current okunur; başka tür dallarda netlist oluştururken küçük perturbative shunt gizlice eklenmesin. Kullanıcıya görünür sıfır volt sense source veya çözücü desteğiyle ölç.
- Yakınsamama mesajı ilet; otomatik gizli devre değiştirme yok. İleri aşamada “günlükte sıralama/initial condition” seçenekleri ayrı ayarlar olarak sunulabilir.
- SPICE modeli, gerçek parçanın tüm fiziksel özelliklerini kapsamayabilir. Her modelin **modelType**, **sourceUrl**, **license**, **verifiedOn**, **notes** alanları bulunmalı.

## Mesajlar ve doğrulama

Şema kural denetimi çözücüden önce çalışabilir: açık pin, toprak yok, kullanılmayan kaynak, çakışan refdes, bağlantı noktası yanlış, uygunsuz birim, desteklenmeyen model, devreye bağlı olmayan eleman. Uyarı ve hata seviyelerini ayır. Satır tıklanınca şemadaki ilgili elemana git. Kullanıcı belirli bir hatayı çözmeden çalıştırmayı denemek isterse kritik netlist hatalarında çalıştırma engellenir; pedagojik uyarılar çalışmayı engellemez.

## Kalite ve bakım

- Derleme adımları ve sürüm sabitleme açıkça belgelenir; kaynak ve runtime lisans metinleri paketlenir.
- **.devreatolyesi** açma/kaydetme hata durumları kullanıcıya okunur biçimde gösterilir; kayıplı migration sessiz yapılmaz.
- Dosya biçimi küçük bir örnek devreyle dokümante edilir; sürüm geçişleri migration fonksiyonlarıyla yapılır.
- Loglar yerel kalır; varsayılan olarak kişisel devre dosyası dışarı gönderilmez.
- Arayüz, fiziksel devre, çözücü adaptörü ve dosya biçimi ayrı modüllerdir; simulator yoksa editör yine açılır ve çevrimiçi olmak gerekmez.


## Uygulama kararları (17 Aralık 2026)

- **Araç zinciri:** Önerilen yapı korundu: C++17, Qt 6 Widgets, Graphics View, CMake, ngspice paylaşımlı kütüphanesi. Qt 6.6.2 ve GCC 13.2 bilgisayarda kurulu GNU Octave 9.4 paketinden alındı. Bağlantı saniyede birkaç KB olduğu için güncel Qt kurulumu indirilemedi.
- **Ayrı çözücü süreci:** ngspice `cozucu.exe` içinde çalışır. Bozuk bir devrede ngspice'ın süreci düşürdüğü görüldü, bu durumda arayüz ve açık proje etkilenmez. İptal, sürecin sonlandırılmasıdır, bu yüzden geç gelen sonuç oluşamaz.
- **Güncellik:** Bir sonuç, üretildiği netlist o anki netlistle aynıysa günceldir. Yalnız konum değiştiren düzenlemeler sonucu eskitmez.
- **Geri alma:** Her düzenleme belgenin önceki ve sonraki halini saklar. Bir alana art arda yazmak tek adım sayılır.
- **Ölçüm:** Akımlar ngspice'ın kendi `@eleman[i]` vektörlerinden ve kaynak akımlarından okunur, netliste gizli eleman eklenmez. Ampermetre görünür bir 0 V kaynaktır.
- **Katmanlar:** `src/domain` devre modeli, `src/library` bileşenler, `src/spice` netlist ve kural denetimi, `src/sim` çözücü adaptörü, `src/persist` dosya, `src/editor` şema, `src/ui` paneller, `src/app` pencere ve diyaloglar, `src/solver` çözücü süreci.
- **Renkler:** Tasarım şartnamesindeki `ink-muted`, `success`, `warning` ve `grid-fine` tonları 4,5:1 metin kontrastı ve okunur ızgara için biraz ayarlandı. Diğer token'lar aynıdır.
- **ngspice sürümü:** 46 kullanıldı. Güncel 47'nin resmi Windows DLL'i, pakette bulunmayan `sndfile.dll` ve `samplerate.dll` dosyalarını istediği için yüklenmedi. Kaynaktan XSPICE'sız derleme de `cktsopt.c` içindeki eksik tanım yüzünden tamamlanmadı. DLL ayrı durduğu için sonradan değiştirilebilir.
- **Frekans analizi ve DC tarama (1.1.0):** Seçilen kaynağa `AC 1` yazılır. ngspice frekans analizinde direnç ve kondansatör için `@eleman[i]` vermediğinden bu akımlar çözülen karmaşık uç gerilimlerinden admitansla hesaplanır. Diyot ve transistörlerde güvenilir değer olmadığı için akım boş bırakılır. Yük doğrusu çözücü sonucu değildir, grafikte hesaplanır ve ayrı adla gösterilir.
- **Arayüz ölçüleri (1.2.0):** Tasarım şartnamesindeki 48 px araç çubuğu ve 1,5-2,5 saniyelik açılış 36 px tek şerit ve 10 saniye oldu. Açılış tıklamayla geçilir. Görseli programın çizdiği devredir.
- **Değer tarama (1.2.0):** Her değer ayrı netlistle, arayüzden bağımsız süreçte sırayla çözülür. Belge değişmez.
