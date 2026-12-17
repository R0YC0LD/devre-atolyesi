// .devreatolyesi proje dosyası: sürümlenmiş JSON. Biçim docs/DOSYA-BICIMI.md içinde anlatılır.
#pragma once
#include "domain/Document.h"

#include <optional>

namespace ProjectFile {

constexpr int kSchemaVersion = 2;

QByteArray serialize(const Document& doc);
// Başarısızsa "error", kayıpsız fakat dikkat isteyen durumlarda "warnings" doldurulur.
std::optional<Document> deserialize(const QByteArray& json, QString* error, QStringList* warnings);

bool save(const Document& doc, const QString& path, QString* error);
std::optional<Document> load(const QString& path, QString* error, QStringList* warnings);

}
