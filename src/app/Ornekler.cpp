#include "app/Ornekler.h"
#include "persist/ProjectFile.h"

#include <QCoreApplication>
#include <QCollator>
#include <QDir>

QString Ornekler::klasor() { return QCoreApplication::applicationDirPath() + QStringLiteral("/examples"); }

const QVector<Ornekler::Ornek>& Ornekler::liste()
{
    static const QVector<Ornek> hepsi = [] {
        QVector<Ornek> out;
        const QDir dir(klasor());
        QStringList adlar = dir.entryList({QStringLiteral("*.devreatolyesi")}, QDir::Files);
        QCollator sira;
        sira.setNumericMode(true);
        std::sort(adlar.begin(), adlar.end(), sira);
        for (const QString& ad : adlar) {
            QString hata;
            QStringList uyarilar;
            const auto belge = ProjectFile::load(dir.filePath(ad), &hata, &uyarilar);
            if (belge) out << Ornek{dir.filePath(ad), belge->title, belge->lesson.topic, belge->lesson.group.isEmpty() ? QStringLiteral("Temel devreler") : belge->lesson.group, *belge};
        }
        // Aynı başlıktaki devreler, başlığın ilk geçtiği yerde toplanır.
        QStringList gruplar;
        for (const Ornek& o : out)
            if (!gruplar.contains(o.grup)) gruplar << o.grup;
        std::stable_sort(out.begin(), out.end(), [&](const Ornek& a, const Ornek& b) { return gruplar.indexOf(a.grup) < gruplar.indexOf(b.grup); });
        return out;
    }();
    return hepsi;
}
