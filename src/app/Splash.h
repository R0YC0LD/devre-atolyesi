#pragma once
#include "app/Tercihler.h"

#include <QElapsedTimer>
#include <QTimer>
#include <QWidget>
#include <functional>

// Tam ekran açılış. Yükleme adımları gerçekten çalışır; süresi ve sonucu ekrana yazılır.
class Splash : public QWidget {
public:
    using Bitti = std::function<void(bool ok, const QString& sonuc)>;
    using Is = std::function<void(Bitti)>;

    explicit Splash(bool reducedMotion);
    // Programın açılış adımları: ayarlar, kütüphane, modeller, hazır devreler, çözücü denemesi, ana pencere.
    void standartAdimlar(const Tercihler& tercih, std::function<void()> pencereKur);
    void adimEkle(const QString& ad, Is is, bool atlanabilir = false);
    void start(std::function<void()> done);

protected:
    void paintEvent(QPaintEvent*) override;
    void keyPressEvent(QKeyEvent* e) override;
    void mousePressEvent(QMouseEvent* e) override;

private:
    struct Adim {
        QString ad;
        Is is;
        bool atlanabilir = false;
        bool basladi = false;
        bool bitti = false;
        bool ok = false;
        QString sonuc;
        qint64 baslangic = 0;
        qint64 ms = 0;
    };

    void ilerle();
    void baslat(int i);
    void finish();
    int bitenSayisi() const;

    bool static_;
    bool skipping_ = false;
    QElapsedTimer clock_;
    QTimer timer_;
    QVector<Adim> adimlar_;
    std::function<void()> done_;
};
