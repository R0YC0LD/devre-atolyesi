# Derleme

Hedef: Windows 10/11, 64 bit. Dil C++17.

## Kullanılan araçlar

| Araç | Sürüm | Nereden |
|---|---|---|
| GCC (MinGW-w64) | 13.2 | GNU Octave 9.4 Windows paketi içindeki `mingw64` |
| Qt (Core, Gui, Widgets, Svg, Test) | 6.6.2 | Aynı paket, `mingw64/qt6` |
| ngspice | 46 | KiCad 10.0 kurulumundaki `ngspice.dll` |
| CMake | 3.21 veya üstü | cmake.org |
| Ninja | herhangi | Visual Studio Build Tools ile gelen |

Qt'nin bu derlemesinde `moc`, `rcc` ve `uic` bulunmadığı için kodda `Q_OBJECT`, `.qrc` ve `.ui` kullanılmaz. Olaylar lambda ve `std::function` ile bağlanır, ikonlar kodda çizilir. Standart bir Qt 6 kurulumuyla da derlenir.

## Adımlar

```bash
bash tools/derle.sh
```

Betik araçların varsayılan yerlerini kullanır. Başka yerdeyse ortam değişkeniyle verin: `MINGW`, `NGSPICE` (ngspice.dll yolu), `NINJA`, `CIKTI` (derleme klasörü). CMake'i doğrudan çağırmak için gereken değişkenler `DEVRE_QT_DIR` ve `DEVRE_NGSPICE_DLL`.

Çıktı `$CIKTI/bin` altındadır: `DevreAtolyesi.exe`, `cozucu.exe`, `ngspice.dll`, testler.

## Testler

- `cekirdek_testi.exe`: birimler, bağlantı çıkarımı, netlist, kural denetimi, dosya gidiş dönüşü, gerçek ngspice çözümleri, örnek projeler.
- `arayuz_testi.exe [klasör]`: gerçek pencereyi fare ve klavye olaylarıyla sürer, klasör verilirse ekran görüntüsü yazar.

## Taşınabilir paket

```bash
bash tools/paketle.sh
```

`dagitim/DevreAtolyesi-1.2.0/` klasörünü ve zip dosyasını üretir, içindeki DLL'leri `DLL-LISTESI.txt` dosyasına yazar.

## Yardımcı araçlar

- `ornek_uret <klasör>`: ders devrelerini yeniden üretir.
- `simge_uret <dosya.ico>`: program simgesini koddaki çizimden yazar.
- `tanitim_gorseli <klasör>`: README görsellerini programın kendi penceresinden üretir. Ayrıca derlenir: `bash tools/derle.sh tanitim_gorseli`.
