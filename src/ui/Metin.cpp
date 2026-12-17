#include "ui/Metin.h"

#include <cstring>

const QVector<Metin::Komut>& Metin::komutlar()
{
    static const QVector<Komut> liste{
        {"yeni", u"Yeni", "Ctrl+N", u"Yeni sekmede boş devre açar."},
        {"ac", u"Aç…", "Ctrl+O", u"Kayıtlı bir projeyi açar."},
        {"ornekler", u"Örnek aç…", "", u"Hazır ders devrelerini listeler."},
        {"kaydet", u"Kaydet", "Ctrl+S", u"Projeyi dosyasına yazar."},
        {"farkli", u"Farklı kaydet…", "Ctrl+Shift+S", u"Projeyi başka bir dosyaya yazar."},
        {"png", u"PNG görseli…", "", u"Şemayı resim olarak kaydeder."},
        {"svg", u"SVG çizimi…", "", u"Şemayı ölçeklenebilir çizim olarak kaydeder."},
        {"pdf", u"PDF belgesi…", "", u"Şemayı A4 sayfaya yazar."},
        {"rapor", u"Deney raporu…", "Ctrl+P", u"Şema, eleman listesi, grafik ve ölçümleri tek PDF belgesinde toplar."},
        {"semapano", u"Şemayı görsel olarak kopyala", "Ctrl+Shift+C", u"Beyaz zeminli şemayı panoya alır. Word'e yapıştırılabilir."},
        {"grafikpano", u"Grafiği görsel olarak kopyala", "", u"Beyaz zeminli grafiği panoya alır."},
        {"spice", u"SPICE netlisti…", "", u"Üretilen netlisti .cir dosyasına yazar."},
        {"sekmekapat", u"Sekmeyi kapat", "Ctrl+W", u"Geçerli projeyi kapatır."},
        {"cikis", u"Çıkış", "", u"Programı kapatır."},
        {"gerial", u"Geri al", "Ctrl+Z", u"Son değişikliği geri alır."},
        {"yinele", u"Yinele", "Ctrl+Y", u"Geri alınan değişikliği yineler."},
        {"sil", u"Sil", "Delete", u"Seçilen ögeleri siler."},
        {"dondur", u"Döndür", "R", u"Seçilen ögeleri 90° döndürür."},
        {"aynala", u"Aynala", "Shift+R", u"Seçilen ögeleri yatay eksende çevirir."},
        {"kes", u"Kes", "Ctrl+X", u"Seçilen ögeleri panoya alıp siler."},
        {"kopyala", u"Kopyala", "Ctrl+C", u"Seçilen ögeleri panoya alır. Başka sekmeye de yapıştırılır."},
        {"yapistir", u"Yapıştır", "Ctrl+V", u"Panodaki devre parçasını ekler."},
        {"cogalt", u"Çoğalt", "Ctrl+D", u"Seçilen ögelerin kopyasını ekler."},
        {"tumu", u"Tümünü seç", "Ctrl+A", u"Şemadaki bütün ögeleri seçer."},
        {"ozellik", u"Bileşen özellikleri", "E", u"Seçili elemanın değer alanına geçer."},
        {"yakin", u"Yakınlaştır", "F6", u"Şemayı büyütür."},
        {"uzak", u"Uzaklaştır", "F7", u"Şemayı küçültür."},
        {"sigdir", u"Tüm şemayı sığdır", "F8", u"Çizimin tamamını görünür alana getirir."},
        {"yuzde", u"Gerçek boyut", "Ctrl+0", u"Yakınlaştırmayı %100 yapar."},
        {"izgara", u"Izgarayı göster", "G", u"Izgara çizgilerini açar veya kapatır."},
        {"oturt", u"Yazıları ızgaraya oturt", "Shift+G", u"Etiket ve notları ızgara adımına hizalar. Bağlantı pinleri her zaman ızgaradadır."},
        {"gerilimler", u"Düğüm gerilimlerini göster", "", u"Çözülen gerilimleri netlerin yanına yazar."},
        {"akimlar", u"Dal akımlarını göster", "", u"Çözülen akımları elemanların yanına yazar."},
        {"sec", u"Seç", "", u"Öge seçer ve taşır. Çizim sırasında Esc de bu araca döner."},
        {"tel", u"Tel", "W", u"Pinler arasında tel çeker."},
        {"bilesen", u"Bileşen", "Ctrl+F", u"Kütüphane aramasına geçer."},
        {"prob", u"Prob", "P", u"Tıklanan netin gerilimini grafiğe ekler."},
        {"calistir", u"Çalıştır", "F5", u"Seçili analizi ngspice ile çözer."},
        {"durdur", u"Durdur", "Shift+F5", u"Süren çözümü iptal eder."},
        {"otomatik", u"Değişiklikte yeniden çöz", "", u"İlk çözümden sonra her değişiklikte analizi yeniler."},
        {"tara", u"Değer tara…", "F9", u"Bir elemanı birkaç değerle çözer ve eğrileri aynı grafikte karşılaştırır."},
        {"fark", u"İki nokta arası gerilim", "Shift+P", u"Sırayla tıklanan iki netin gerilim farkını grafiğe ekler."},
        {"sakla", u"Eğrileri sakla", "K", u"Ekrandaki eğrileri tutar. Değer değiştirince eskisiyle karşılaştırılır."},
        {"saklanansil", u"Saklanan eğrileri sil", "Shift+K", u"Karşılaştırma için tutulan eğrileri kaldırır."},
        {"imlec", u"Ölçüm imleçleri", "C", u"Grafikte A ve B imleçlerini açar. Şema okumaları A noktasını gösterir."},
        {"grafiksigdir", u"Tüm grafiği göster", "Shift+F8", u"Grafik yakınlaştırmasını sıfırlar."},
        {"izleritemizle", u"Tüm izleri kaldır", "", u"Grafikten elle eklenen izleri siler."},
        {"csv", u"CSV olarak aktar…", "", u"Grafik verisini birimli başlıklarla yazar."},
        {"modeller", u"Model yöneticisi…", "", u"Modellerin kaynağını ve lisansını gösterir."},
        {"iceal", u"SPICE modeli içe al…", "", u".model satırlarını projeye ekler."},
        {"ayarlar", u"Ayarlar…", "", u"Görünüm, kurtarma ve çözüm tercihlerini açar."},
        {"kisayollar", u"Kısayollar", "F1", u"Klavye ve fare kısayollarını listeler."},
        {"kilavuz", u"Kullanım kılavuzu", "", u"Program klasöründeki kılavuzu açar."},
        {"hakkinda", u"Hakkında", "", u"Proje künyesini, sürümleri ve lisansları gösterir."},
    };
    return liste;
}

const Metin::Komut& Metin::komut(const char* anahtar)
{
    for (const Komut& k : komutlar())
        if (std::strcmp(k.anahtar, anahtar) == 0) return k;
    qFatal("Tanımsız komut: %s", anahtar);
}

QString Metin::durum(Session::SimState state)
{
    switch (state) {
    case Session::NoResult: return QStringLiteral("Çözüm yok");
    case Session::Running: return QStringLiteral("Hesaplanıyor");
    case Session::Current: return QStringLiteral("Simülasyon güncel");
    case Session::Stale: return QStringLiteral("Simülasyon güncel değil");
    case Session::Blocked: return QStringLiteral("Devre hatası, çözülmedi");
    case Session::Failed: return QStringLiteral("Çözücü hatası");
    }
    return {};
}

QString Metin::analiz(AnalysisSettings::Type type)
{
    switch (type) {
    case AnalysisSettings::OperatingPoint: return QStringLiteral("Çalışma noktası (.op)");
    case AnalysisSettings::Transient: return QStringLiteral("Geçici rejim (.tran)");
    case AnalysisSettings::Ac: return QStringLiteral("Frekans analizi (.ac)");
    case AnalysisSettings::DcSweep: return QStringLiteral("DC tarama (.dc)");
    }
    return {};
}
