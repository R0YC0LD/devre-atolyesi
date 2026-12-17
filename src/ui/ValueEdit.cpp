#include "ui/ValueEdit.h"
#include "domain/Units.h"

#include <QLocale>
#include <QStyle>

ValueEdit::ValueEdit(const QString& unit, QWidget* parent) : QLineEdit(parent), unit_(unit)
{
    connect(this, &QLineEdit::textEdited, this, [this](const QString& text) {
        const auto v = Units::parse(text, unit_);
        if (!v) {
            show(text.trimmed().isEmpty() ? QStringLiteral("Bir değer yazın.")
                                          : QStringLiteral("Sayı okunamadı. Örnek: 4,7 k%1").arg(unit_));
            return;
        }
        const QString reason = validate ? validate(*v) : QString();
        show(reason);
        if (!reason.isEmpty() || *v == value_) return;
        value_ = *v;
        if (changed) changed(value_);
    });
    connect(this, &QLineEdit::editingFinished, this, [this] {
        show({});
        setText(Units::format(value_, unit_));
    });
}

void ValueEdit::setValue(double v)
{
    setToolTip(QLocale(QLocale::Turkish).toString(v, 'g', 12) + (unit_.isEmpty() ? QString() : u' ' + unit_));
    if (hasFocus() && v == value_ && !text().isEmpty()) return;
    value_ = v;
    if (!bad_) setText(Units::format(v, unit_));
}

void ValueEdit::setUnit(const QString& unit)
{
    if (unit == unit_) return;
    unit_ = unit;
    if (!bad_) setText(Units::format(value_, unit_));
}

void ValueEdit::show(const QString& message)
{
    if (problem) problem(message);
    if (bad_ == !message.isEmpty()) return;
    bad_ = !message.isEmpty();
    setProperty("hatali", bad_);
    style()->unpolish(this);
    style()->polish(this);
}
