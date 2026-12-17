#pragma once
#include <QVector>
#include <complex>

// Düzgün aralıklı olmayan örnekler üzerinde ölçüm. Veri yoksa NaN döner.
namespace Measurement {

double valueAt(const QVector<double>& time, const QVector<double>& y, double t);
double mean(const QVector<double>& time, const QVector<double>& y, double from, double to);
double rms(const QVector<double>& time, const QVector<double>& y, double from, double to);
QVector<double> magnitude(const QVector<std::complex<double>>& w);
QVector<double> decibel(const QVector<std::complex<double>>& w);
// Derece cinsinden, ±180° atlamaları açılmış faz.
QVector<double> phase(const QVector<std::complex<double>>& w);

struct Band {
    double peak;
    double low;   // tepenin 3 dB altına inilen noktalar, yoksa NaN
    double high;
};
Band halfPower(const QVector<double>& x, const QVector<double>& decibels);
// Orta düzeyi yukarı geçişlerden bulunan tam periyotlar. Sinyal periyodik değilse frequency NaN olur, aralık tüm süredir.
struct Cycles {
    double frequency;
    double from;
    double to;
};
Cycles cycles(const QVector<double>& time, const QVector<double>& y, bool falling = false);
QVector<double> difference(const QVector<double>& a, const QVector<double>& b);

}
