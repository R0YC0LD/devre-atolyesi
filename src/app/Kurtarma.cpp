#include "app/Kurtarma.h"
#include "app/Tercihler.h"
#include "persist/ProjectFile.h"

#include <QDir>
#include <QJsonDocument>
#include <QSaveFile>
#include <QUuid>

namespace {

const QString kKilit = QStringLiteral("oturum.lock");

QString kok() { return Tercihler::klasor() + QStringLiteral("/kurtarma"); }

}

Kurtarma::Kurtarma() : klasor_(kok() + u'/' + QUuid::createUuid().toString(QUuid::WithoutBraces))
{
    QDir().mkpath(klasor_);
    kilit_ = std::make_unique<QLockFile>(klasor_ + u'/' + kKilit);
    kilit_->setStaleLockTime(0);
    kilit_->tryLock(0);
}

Kurtarma::~Kurtarma()
{
    kilit_->unlock();
    QDir(klasor_).removeRecursively();
}

QString Kurtarma::yeniDosya() { return klasor_ + QStringLiteral("/%1.json").arg(++sayac_); }

void Kurtarma::yaz(const QString& dosya, const Document& belge, const QString& asilYol) const
{
    QJsonObject zarf;
    zarf[QStringLiteral("yol")] = asilYol;
    zarf[QStringLiteral("proje")] = QJsonDocument::fromJson(ProjectFile::serialize(belge)).object();
    QSaveFile f(dosya);
    if (f.open(QIODevice::WriteOnly)) {
        f.write(QJsonDocument(zarf).toJson(QJsonDocument::Compact));
        f.commit();
    }
}

QVector<Kurtarma::Kayit> Kurtarma::oncekiler()
{
    QVector<Kayit> out;
    for (const QFileInfo& k : QDir(kok()).entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot)) {
        if (k.absoluteFilePath() == QFileInfo(klasor_).absoluteFilePath()) continue;
        QDir dir(k.absoluteFilePath());
        {
            QLockFile kilit(dir.filePath(kKilit));
            kilit.setStaleLockTime(0);
            if (!kilit.tryLock(0)) continue;
            for (const QString& ad : dir.entryList({QStringLiteral("*.json")}, QDir::Files, QDir::Time)) {
                QFile f(dir.filePath(ad));
                if (!f.open(QIODevice::ReadOnly)) continue;
                const QJsonObject zarf = QJsonDocument::fromJson(f.readAll()).object();
                QString hata;
                QStringList uyarilar;
                const auto belge = ProjectFile::deserialize(QJsonDocument(zarf[QStringLiteral("proje")].toObject()).toJson(), &hata, &uyarilar);
                if (belge) out << Kayit{f.fileName(), zarf[QStringLiteral("yol")].toString(), *belge};
            }
        }
        eskiler_ << dir.absolutePath();
    }
    return out;
}

void Kurtarma::oncekileriSil()
{
    for (const QString& k : eskiler_) QDir(k).removeRecursively();
    eskiler_.clear();
}
