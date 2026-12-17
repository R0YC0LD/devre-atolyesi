#include "sim/Measurement.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace {

constexpr double kNone = std::numeric_limits<double>::quiet_NaN();

struct Averages {
    double mean = kNone;
    double square = kNone;
};

// Parçalı doğrusal y(t) için pencere içindeki y ve y² integralleri kesin hesaplanır.
Averages average(const QVector<double>& t, const QVector<double>& y, double from, double to)
{
    if (t.size() < 2 || t.size() != y.size()) return {};
    from = std::max(from, t.first());
    to = std::min(to, t.last());
    if (!(to > from)) return {};
    double area = 0.0, square = 0.0;
    for (qsizetype i = 1; i < t.size(); ++i) {
        const double a = std::max(t[i - 1], from), b = std::min(t[i], to);
        if (!(b > a)) continue;
        const double slope = (y[i] - y[i - 1]) / (t[i] - t[i - 1]);
        const double ya = y[i - 1] + slope * (a - t[i - 1]);
        const double yb = y[i - 1] + slope * (b - t[i - 1]);
        area += (ya + yb) / 2.0 * (b - a);
        square += (ya * ya + ya * yb + yb * yb) / 3.0 * (b - a);
    }
    return {area / (to - from), square / (to - from)};
}

}

double Measurement::valueAt(const QVector<double>& t, const QVector<double>& y, double at)
{
    if (t.isEmpty() || t.size() != y.size() || at < t.first() || at > t.last()) return kNone;
    const qsizetype i = std::lower_bound(t.begin(), t.end(), at) - t.begin();
    if (i == 0) return y.first();
    const double span = t[i] - t[i - 1];
    return span > 0 ? y[i - 1] + (y[i] - y[i - 1]) * (at - t[i - 1]) / span : y[i];
}

double Measurement::mean(const QVector<double>& t, const QVector<double>& y, double from, double to)
{
    return average(t, y, from, to).mean;
}

double Measurement::rms(const QVector<double>& t, const QVector<double>& y, double from, double to)
{
    return std::sqrt(average(t, y, from, to).square);
}

Measurement::Cycles Measurement::cycles(const QVector<double>& time, const QVector<double>& y, bool falling)
{
    const int n = int(qMin(time.size(), y.size()));
    Cycles out{std::nan(""), n ? time.first() : 0, n ? time[n - 1] : 0};
    if (n < 8) return out;
    // Düzeyler son yarıdan alınır, açılıştaki yükselme eşiği kaydırmaz.
    const int half = int(std::lower_bound(time.begin(), time.begin() + n, (time.first() + time[n - 1]) / 2) - time.begin());
    const auto [low, high] = std::minmax_element(y.begin() + half, y.begin() + n);
    const double span = *high - *low, middle = (*high + *low) / 2;
    if (span <= 1e-9 * qMax(1.0, std::fabs(middle)) || span < 1e-12) return out;
    QVector<double> rises;
    bool armed = false;
    for (int i = 1; i < n; ++i) {
        if (y[i] < middle - span * 0.1) armed = true;
        if (!armed || y[i] < middle) continue;
        const double d = y[i] - y[i - 1];
        rises << (d > 0 ? time[i] - (y[i] - middle) / d * (time[i] - time[i - 1]) : time[i]);
        armed = false;
    }
    if (rises.size() < 3) {
        // Sıfırdan başlayan üç periyotluk sinüste yükselen geçiş iki tanedir, düşen geçiş üç.
        if (!falling) {
            QVector<double> mirrored = y;
            for (double& v : mirrored) v = -v;
            return cycles(time, mirrored, true);
        }
        return out;
    }
    // Açılıştaki geçici rejim ölçümü bozmasın diye son periyotlara bakılır.
    const int first = int(qMax<qsizetype>(0, qMin(rises.size() - 3, rises.size() / 2)));
    const double period = (rises.last() - rises[first]) / double(rises.size() - 1 - first);
    for (int i = first + 1; i < rises.size(); ++i)
        if (std::fabs(rises[i] - rises[i - 1] - period) > 0.1 * period) return out;
    return {1 / period, rises[first], rises.last()};
}

QVector<double> Measurement::difference(const QVector<double>& a, const QVector<double>& b)
{
    if (a.size() != b.size()) return {};
    QVector<double> out(a.size());
    for (qsizetype i = 0; i < a.size(); ++i) out[i] = a[i] - b[i];
    return out;
}

QVector<double> Measurement::magnitude(const QVector<std::complex<double>>& w)
{
    QVector<double> out(w.size());
    std::transform(w.begin(), w.end(), out.begin(), [](const std::complex<double>& z) { return std::abs(z); });
    return out;
}

QVector<double> Measurement::decibel(const QVector<std::complex<double>>& w)
{
    QVector<double> out(w.size());
    std::transform(w.begin(), w.end(), out.begin(), [](const std::complex<double>& z) { return 20 * std::log10(std::max(std::abs(z), 1e-10)); });
    return out;
}

QVector<double> Measurement::phase(const QVector<std::complex<double>>& w)
{
    QVector<double> out(w.size());
    for (qsizetype i = 0; i < w.size(); ++i) {
        double degrees = std::arg(w[i]) * 180 / std::acos(-1.0);
        if (i > 0) degrees -= 360 * std::round((degrees - out[i - 1]) / 360);
        out[i] = degrees;
    }
    return out;
}

Measurement::Band Measurement::halfPower(const QVector<double>& x, const QVector<double>& y)
{
    Band out{kNone, kNone, kNone};
    if (x.isEmpty() || x.size() != y.size()) return out;
    const qsizetype top = std::max_element(y.begin(), y.end()) - y.begin();
    out.peak = y[top];
    const double level = out.peak - 10 * std::log10(2.0);
    auto cross = [&](qsizetype a, qsizetype b) { return x[a] + (x[b] - x[a]) * (level - y[a]) / (y[b] - y[a]); };
    for (qsizetype i = top; i > 0 && std::isnan(out.low); --i)
        if (y[i - 1] <= level) out.low = cross(i, i - 1);
    for (qsizetype i = top; i + 1 < y.size() && std::isnan(out.high); ++i)
        if (y[i + 1] <= level) out.high = cross(i, i + 1);
    return out;
}
