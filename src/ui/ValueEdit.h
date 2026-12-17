// Birimli sayı alanı. Geçerli her yazımda değeri bildirir, geçersiz metni odaktan çıkınca geri alır.
#pragma once
#include <QLineEdit>
#include <functional>

class ValueEdit : public QLineEdit {
public:
    ValueEdit(const QString& unit, QWidget* parent = nullptr);

    void setValue(double v);
    void setUnit(const QString& unit);
    double value() const { return value_; }

    // Boş dönerse değer kabul edilir.
    std::function<QString(double)> validate;
    std::function<void(double)> changed;
    std::function<void(const QString&)> problem;

private:
    void show(const QString& message);

    QString unit_;
    double value_ = 0.0;
    bool bad_ = false;
};
