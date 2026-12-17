#include "app/Tercihler.h"

#include <QDir>
#include <QFileInfo>
#include <QStandardPaths>
#include <windows.h>

QString Tercihler::klasor()
{
    const QString yol = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(yol);
    return yol;
}

QSettings& Tercihler::depo()
{
    static QSettings s(klasor() + QStringLiteral("/ayarlar.ini"), QSettings::IniFormat);
    return s;
}

Tercihler Tercihler::oku()
{
    Tercihler t;
    const QSettings& s = depo();
    t.tema = Tema(qBound(0, s.value(QStringLiteral("tema"), int(t.tema)).toInt(), 2));
    t.kurtarmaSaniye = qBound(0, s.value(QStringLiteral("kurtarmaSaniye"), t.kurtarmaSaniye).toInt(), 3600);
    t.otomatikCoz = s.value(QStringLiteral("otomatikCoz"), t.otomatikCoz).toBool();
    t.hareketAzalt = s.value(QStringLiteral("hareketAzalt"), t.hareketAzalt).toBool();
    t.baslangicSor = s.value(QStringLiteral("baslangicSor"), t.baslangicSor).toBool();
    return t;
}

void Tercihler::yaz() const
{
    QSettings& s = depo();
    s.setValue(QStringLiteral("tema"), int(tema));
    s.setValue(QStringLiteral("kurtarmaSaniye"), kurtarmaSaniye);
    s.setValue(QStringLiteral("otomatikCoz"), otomatikCoz);
    s.setValue(QStringLiteral("hareketAzalt"), hareketAzalt);
    s.setValue(QStringLiteral("baslangicSor"), baslangicSor);
    s.sync();
}

bool Tercihler::koyuMu() const
{
    if (tema != Sistem) return tema == Koyu;
    const QSettings kisisel(QStringLiteral("HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize"), QSettings::NativeFormat);
    return kisisel.value(QStringLiteral("AppsUseLightTheme"), 1).toInt() == 0;
}

bool Tercihler::hareketsizMi() const
{
    BOOL animasyon = TRUE;
    SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &animasyon, 0);
    return hareketAzalt || !animasyon;
}

QStringList Tercihler::sonDosyalar()
{
    QStringList var;
    for (const QString& yol : depo().value(QStringLiteral("sonDosyalar")).toStringList())
        if (QFileInfo::exists(yol)) var << yol;
    return var;
}

void Tercihler::sonDosyaEkle(const QString& yol)
{
    QStringList liste = sonDosyalar();
    liste.removeAll(yol);
    liste.prepend(yol);
    depo().setValue(QStringLiteral("sonDosyalar"), liste.mid(0, 8));
}
