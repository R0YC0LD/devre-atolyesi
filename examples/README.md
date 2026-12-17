# Örnek devre dosyaları

Bu klasördeki .cir dosyaları ngspice uyumlu başlangıç netlistleridir; bitmiş GUI projesi veya üretici tarafından doğrulanmış parça modeli değillerdir. Uygulamada “Örnekler” menüsünde görünen şema projeleri ayrıca oluşturulmalı ve bu netlistlerle elektriksel olarak aynı bağlantıları taşımalıdır.

- **voltage-divider.cir** — 12 V, iki eşit dirençli bölücü; Vout yaklaşık 6 V.
- **rc-step.cir** — 1 kΩ / 1 µF RC basamak cevabı; τ yaklaşık 1 ms.
- **diode-rectifier.cir** — Basit genel diyotla yarım dalga doğrultma.
- **bjt-bias.cir** — Eğitim amaçlı generic NPN BJT çalışma noktası.

Netlistlerdeki model parametreleri didaktik başlangıç değerleridir. Üretici parçalarının garantili davranışını temsil etmez. GUI'ye dönüştürüldüklerinde component, pin sırası ve ground/net bağlantıları aynı tutulmalıdır.

