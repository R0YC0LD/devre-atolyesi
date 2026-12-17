// Kaydedilmemiş projelerin kurtarma kopyaları. Her çalışan program kendi klasörünü kilitler;
// kilidi boşta kalan klasör, beklenmedik kapanmadan kalmıştır.
#pragma once
#include "domain/Document.h"

#include <QLockFile>
#include <memory>

class Kurtarma {
public:
    struct Kayit {
        QString dosya;
        QString asilYol;
        Document belge;
    };

    Kurtarma();
    ~Kurtarma();

    QString yeniDosya();
    void yaz(const QString& dosya, const Document& belge, const QString& asilYol) const;
    // Kayıtlar, kullanıcı karar verene kadar diskte kalır.
    QVector<Kayit> oncekiler();
    void oncekileriSil();

private:
    QString klasor_;
    std::unique_ptr<QLockFile> kilit_;
    QStringList eskiler_;
    int sayac_ = 0;
};
