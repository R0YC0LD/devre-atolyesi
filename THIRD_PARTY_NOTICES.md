# Üçüncü taraf bildirimleri

Devre Atölyesi aşağıdaki yazılımları değiştirmeden, ayrı DLL dosyaları olarak kullanır. Lisans metinleri `licenses` klasöründedir (kaynak ağacında `packaging/licenses`).

| Yazılım | Sürüm | Lisans | Kaynak |
|---|---|---|---|
| Qt (Core, Gui, Widgets, Svg, windows, svg, vista eklentileri) | 6.6.2 | LGPL 3.0 | https://download.qt.io/archive/qt/6.6/6.6.2/ |
| ngspice | 46 | Modified BSD, bazı bölümler LGPL 2, MPL 2.0 ve kamu malı | https://sourceforge.net/projects/ngspice/ |
| ICU | 74.2 | Unicode / ICU | https://icu.unicode.org/ |
| FreeType | 2.13.2 | FreeType License (FTL) | https://freetype.org/ |
| libpng | 1.6.42 | PNG Reference Library License | http://www.libpng.org/ |
| zlib | 1.3.1 | zlib | https://zlib.net/ |
| zstd | 1.5.5 | BSD 3-Clause | https://github.com/facebook/zstd |
| bzip2 | 1.0 | bzip2 | https://sourceware.org/bzip2/ |
| PCRE2 | 10.42 | BSD 3-Clause | https://www.pcre.org/ |
| double-conversion | araç zinciriyle gelen | BSD 3-Clause | https://github.com/google/double-conversion |
| GCC çalışma zamanı (libgcc, libstdc++) | 13.2 | GPL 3.0 + GCC Runtime Library Exception | https://gcc.gnu.org/ |
| winpthreads | araç zinciriyle gelen | MIT / BSD | https://www.mingw-w64.org/ |

Qt ve bağlı kitaplıkların derlenmiş halleri GNU Octave 9.4 Windows paketinden alınmıştır (https://octave.org/, derleme tarifleri https://hg.octave.org/mxe-octave/). `ngspice.dll`, KiCad 10.0 Windows kurulumundan alınmıştır (https://www.kicad.org/). `licenses/ngspice.txt` dosyası ngspice 47 kaynak paketindeki COPYING metnidir.

LGPL gereği Qt ve ngspice DLL'lerini uyumlu başka bir derlemeyle değiştirebilirsiniz; dosyalar program klasöründe ayrı durur ve değiştirilmeleri engellenmez. Kaynak kodlarına yukarıdaki adreslerden ulaşılır.

## Projenin kendi içeriği

Devre sembolleri, ikonlar, program simgesi, açılış çizimi, örnek devreler ve `EDU_*`, `DEDU`, `LED_KIRMIZI` modelleri bu proje için hazırlandı. Parça numaralı modeller, veri sayfalarındaki tipik ve sınır değerlerden bu proje için hesaplandı. Hangi veri sayfasına bakıldığı Model yöneticisinde ve Hesap sekmesinde yazar; adresler üreticilerin kendi siteleridir (onsemi, Vishay, Infineon, Texas Instruments, STMicroelectronics, Diodes Inc., Central Semiconductor, Kingbright, Micro Commercial Components) ve 18 Aralık 2026'da açılıp tablolar okunarak denetlendi. Veri sayfası PDF dosyaları programla dağıtılmaz; programda yalnız en büyük değerler ve bağlantı bulunur. Üretici SPICE dosyası, KiCad sembolü veya Proteus içeriği kullanılmadı. Parça adları sahiplerinin markası olabilir, yalnız tanımlamak için yazılmıştır. Arayüz yazı tipi Windows ile gelen Segoe UI ve Consolas'tır, pakete eklenmez.
