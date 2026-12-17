#include "domain/Units.h"

#include <QRegularExpression>
#include <algorithm>
#include <cmath>

namespace Units {
namespace {

struct Prefix {
    const char16_t* symbol;
    int exponent;
};

const Prefix kPrefixes[] = {
    {u"f", -15}, {u"p", -12}, {u"n", -9}, {u"µ", -6}, {u"m", -3}, {u"", 0},
    {u"k", 3},   {u"M", 6},   {u"G", 9},  {u"T", 12},
};

std::optional<int> prefixExponent(const QString& s)
{
    if (s.isEmpty()) return 0;
    if (s.compare(QLatin1String("meg"), Qt::CaseInsensitive) == 0) return 6;
    if (s == u"u" || s == u"μ") return -6;
    if (s == u"K") return 3;
    for (const Prefix& p : kPrefixes)
        if (s == QString::fromUtf16(p.symbol)) return p.exponent;
    return std::nullopt;
}

QString stripUnit(QString s, const QString& unit)
{
    QStringList spellings{unit};
    if (unit == u"Ω") spellings << u"Ω"_qs << QStringLiteral("ohm") << QStringLiteral("Ohm") << QStringLiteral("R");
    if (unit == u"%") spellings << QStringLiteral("yüzde");
    for (const QString& u : spellings)
        if (!u.isEmpty() && s.endsWith(u)) {
            s.chop(u.size());
            return s.trimmed();
        }
    return s;
}

QString withComma(QString s) { return s.replace(QLatin1Char('.'), QLatin1Char(',')); }

int engineeringExponent(double magnitude)
{
    if (magnitude == 0.0) return 0;
    int e = int(std::floor(std::log10(magnitude) / 3.0)) * 3;
    return std::clamp(e, -15, 12);
}

QString prefixFor(int exponent)
{
    for (const Prefix& p : kPrefixes)
        if (p.exponent == exponent) return QString::fromUtf16(p.symbol);
    return {};
}

bool takesPrefix(const QString& unit) { return unit != u"%" && unit != u"°" && unit != u"dB"; }

}

std::optional<double> parse(const QString& text, const QString& unit)
{
    static const QRegularExpression infix(QStringLiteral("^([+-]?\\d+)([kKMmunpµμRG])(\\d+)$"));
    static const QRegularExpression plain(
        QStringLiteral("^([+-]?(?:\\d+(?:\\.\\d*)?|\\.\\d+)(?:[eE][+-]?\\d+)?)\\s*(\\S*)$"));

    QString s = text.trimmed();
    s.replace(QLatin1Char(','), QLatin1Char('.'));
    s.replace(QChar(0x2212), QLatin1Char('-'));
    if (const auto m = infix.match(s); m.hasMatch()) {
        const auto e = m.captured(2) == u"R" ? std::optional<int>(0) : prefixExponent(m.captured(2));
        if (!e) return std::nullopt;
        return (m.captured(1) + QLatin1Char('.') + m.captured(3)).toDouble() * std::pow(10.0, *e);
    }

    const auto m = plain.match(stripUnit(s, unit));
    if (!m.hasMatch()) return std::nullopt;
    const auto e = takesPrefix(unit) ? prefixExponent(m.captured(2))
                                     : (m.captured(2).isEmpty() ? std::optional<int>(0) : std::nullopt);
    if (!e) return std::nullopt;
    bool ok = false;
    // Üs metne eklenir; 4.7 * 1e-6 gibi çarpımların yuvarlama artığı etikete yansımaz.
    QString number = m.captured(1);
    if (!number.contains(QLatin1Char('e'), Qt::CaseInsensitive)) {
        const double v = QString(number + QLatin1Char('e') + QString::number(*e)).toDouble(&ok);
        return ok ? std::optional<double>(v) : std::nullopt;
    }
    const double v = number.toDouble(&ok) * std::pow(10.0, *e);
    return ok && std::isfinite(v) ? std::optional<double>(v) : std::nullopt;
}

QString format(double value, const QString& unit, int significant)
{
    if (!std::isfinite(value)) return QStringLiteral("-");
    if (!takesPrefix(unit)) return withComma(QString::number(value, 'g', significant)) + QLatin1Char(' ') + unit;
    int e = engineeringExponent(std::fabs(value));
    QString n = QString::number(value / std::pow(10.0, e), 'g', significant);
    if (std::fabs(n.toDouble()) >= 1000.0 && e < 12) {
        e += 3;
        n = QString::number(value / std::pow(10.0, e), 'g', significant);
    }
    const QString tail = prefixFor(e) + unit;
    return withComma(n) + (tail.isEmpty() ? QString() : QLatin1Char(' ') + tail);
}

QString formatReading(double value, const QString& unit)
{
    if (!std::isfinite(value)) return QStringLiteral("-");
    if (!takesPrefix(unit)) return withComma(QString::number(std::fabs(value) < 0.005 ? 0.0 : value, 'f', 2)) + QLatin1Char(' ') + unit;
    const double magnitude = std::fabs(value);
    if (magnitude < 1e-12) return QStringLiteral("0,000 ") + unit;
    int e = engineeringExponent(magnitude);
    double m = value / std::pow(10.0, e);
    if (std::fabs(m) >= 999.95 && e < 12) {
        e += 3;
        m = value / std::pow(10.0, e);
    }
    const double a = std::fabs(m);
    const int decimals = a >= 99.995 ? 1 : a >= 9.9995 ? 2 : 3;
    return withComma(QString::number(m, 'f', decimals)) + QLatin1Char(' ') + prefixFor(e) + unit;
}

QString spice(double value) { return QString::number(value, 'g', 12); }

}
