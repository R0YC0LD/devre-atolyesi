#pragma once
#include <QSettings>
#include <QString>
#include <QStringList>

// Kullanıcı tercihleri %APPDATA%\DevreAtolyesi\ayarlar.ini dosyasında durur.
struct Tercihler {
    enum Tema { Sistem, Acik, Koyu };
    Tema tema = Acik;
    int kurtarmaSaniye = 60;
    bool otomatikCoz = true;
    bool hareketAzalt = false;
    bool baslangicSor = true;

    static QString klasor();
    static QSettings& depo();
    static Tercihler oku();
    void yaz() const;
    bool koyuMu() const;
    bool hareketsizMi() const;

    static QStringList sonDosyalar();
    static void sonDosyaEkle(const QString& yol);
};
