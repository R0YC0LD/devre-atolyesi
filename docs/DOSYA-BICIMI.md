# .devreatolyesi dosya biçimi

UTF-8 JSON. Güncel `schemaVersion` değeri 2. Sürüm 1 dosyaları açılır, eksik analiz alanları varsayılan değeri alır. Daha yeni sürümle yazılmış dosya açılmaz, kullanıcıya bildirilir. Tanınmayan alanlar ve parametreler korunur ve tekrar kaydedilirken geri yazılır.

| Alan | Anlamı |
|---|---|
| `schemaVersion`, `applicationVersion` | Biçim ve programın sürümü |
| `title` | Belge başlığı |
| `components[]` | `id`, `libraryId`, `refdes`, `position` [x, y], `rotation` (0-3, 90° adım), `mirrored`, `properties` |
| `components[].refOffset`, `valueOffset` | Elle taşınan etiketlerin elemana göre konumu |
| `wires[]` | `id` ve `points` köşe listesi |
| `analysis` | `type` (`op`, `tran`, `ac` veya `dc`), `stopTime`, `maxStep`, `useInitialConditions` |
| `analysis.ac` | `source` (giriş kaynağının `id` değeri, boşsa program seçer), `start`, `stop` (Hz), `pointsPerDecade` |
| `analysis.sweep` | `source`, `start`, `stop`, `step`. Birim kaynağa göre V veya A |
| `analysis.family` | `enabled` ve `sweep` ile aynı alanlar, ikinci kaynak için |
| `analysis.loadLine` | `enabled`, `voltage`, `resistance`. Yalnız grafikte çizilir, netliste girmez |
| `traces[]` | Grafik izleri: `kind` (`voltage`, `current` veya `difference`), `component`, `pin`. Farkta eksi uç `minusComponent`, `minusPin` |
| `librarySources[]` | Kullanıcı modelleri: `name`, `modelType`, `text`, `sourceFile`, `sourceUrl`, `license`, `verifiedOn`, `notes` |
| `lesson` | `topic`, `group` (hazır devre başlığı), `purpose`, `steps` |

Konumlar ızgara birimine oturan sahne pikselidir, ızgara adımı 12'dir. Sayısal değerler SI biriminde `value` alanında tutulur. `display` yalnız okunabilirlik içindir, okunurken dikkate alınmaz.

Örnek eleman:

```json
{
  "id": "c2",
  "libraryId": "res",
  "refdes": "R1",
  "position": [372, 168],
  "rotation": 0,
  "mirrored": false,
  "properties": {
    "deger": { "value": 1000, "unit": "Ω", "display": "1 kΩ" },
    "tolerans": { "value": 5, "unit": "%", "display": "5 %" }
  }
}
```

Tam örnekler `examples` klasöründedir. Netlist dosyada saklanmaz, her zaman bu modelden üretilir.
