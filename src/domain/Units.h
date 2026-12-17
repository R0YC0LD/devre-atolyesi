#pragma once
#include <QString>
#include <optional>

namespace Units {

// "10k", "4,7 kΩ", "1 MΩ", "100n", "4k7" gibi yazımları SI değerine çevirir.
// Küçük m mili, büyük M mega demektir; SPICE'taki "Meg" yazımı da kabul edilir.
std::optional<double> parse(const QString& text, const QString& unit);

// 10000, "Ω" -> "10 kΩ". Ondalık ayırıcı virgüldür.
QString format(double value, const QString& unit, int significant = 6);

// Ölçü aleti okuması: basamak sayısı sabit tutulur ("4,545 V").
QString formatReading(double value, const QString& unit);

// SPICE netlisti için yerelden bağımsız yazım.
QString spice(double value);

}
