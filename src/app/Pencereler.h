// Yardımcı pencereler: başlangıç, örnekler, hakkında, kısayollar, ayarlar, model yöneticisi.
#pragma once
#include "app/Tercihler.h"
#include "editor/Session.h"

#include <QDialog>

class QListWidget;
class QTextBrowser;

class BaslangicPenceresi : public QDialog {
public:
    enum Secim { BosDevre, OrnekAc, SonProje };
    BaslangicPenceresi(const QString& sonProje, QWidget* parent);
    Secim secim() const { return secim_; }
    bool tekrarSor() const;

private:
    Secim secim_ = BosDevre;
    class QCheckBox* sor_;
};

class OrnekPenceresi : public QDialog {
public:
    explicit OrnekPenceresi(QWidget* parent);
    QString dosya() const;

private:
    QListWidget* liste_;
};

class HakkindaPenceresi : public QDialog {
public:
    explicit HakkindaPenceresi(QWidget* parent);
};

class KisayolPenceresi : public QDialog {
public:
    explicit KisayolPenceresi(QWidget* parent);
};

class AyarPenceresi : public QDialog {
public:
    AyarPenceresi(const Tercihler& t, QWidget* parent);
    Tercihler tercihler() const;

private:
    Tercihler t_;
    class QComboBox* tema_;
    class QComboBox* kurtarma_;
    class QCheckBox* coz_;
    class QCheckBox* hareket_;
    class QCheckBox* sor_;
};

class ModelPenceresi : public QDialog {
public:
    ModelPenceresi(Session* session, const QString& secili, QWidget* parent);
    // Yol verilmezse dosya seçtirir, çakışmaları sorar ve modelleri projeye ekler.
    void iceAl(QString yol = {});

private:
    void doldur(const QString& secili);
    void goster();

    Session* session_;
    QListWidget* liste_;
    QTextBrowser* ayrinti_;
    class QPushButton* sil_;
};

class TaramaPenceresi : public QDialog {
public:
    TaramaPenceresi(Session* session, const QString& secili, QWidget* parent);
    QString eleman() const;
    QString ozellik() const;
    const QVector<double>& degerler() const { return degerler_; }

private:
    void elemanDegisti();
    void denetle();

    Session* session_;
    class QComboBox* eleman_;
    class QComboBox* ozellik_;
    class QLineEdit* liste_;
    class QLabel* onizleme_;
    class QPushButton* coz_;
    QVector<double> degerler_;
};

class RaporPenceresi : public QDialog {
public:
    RaporPenceresi(Session* session, QWidget* parent);
    QString hazirlayan() const;
    QString yorum() const;

private:
    class QLineEdit* hazirlayan_;
    class QPlainTextEdit* yorum_;
};
