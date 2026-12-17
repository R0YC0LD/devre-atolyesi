#include "app/Rapor.h"
#include "domain/Units.h"
#include "library/Library.h"
#include "ui/Metin.h"
#include "ui/PlotWidget.h"

#include <QCollator>
#include <QFileInfo>
#include <QLocale>
#include <QPageLayout>
#include <QPdfWriter>
#include <QTextDocument>
#include <algorithm>

namespace {

constexpr int kGenislik = 600;  // A4 sayfanın yazı alanı, 96 dpi

QString tablo(const QVector<QStringList>& satirlar, int punto)
{
    QString out = QStringLiteral("<table width='100%' cellspacing='0' cellpadding='3' style='font-size:%1pt'>").arg(punto);
    for (int i = 0; i < satirlar.size(); ++i) {
        out += i ? QStringLiteral("<tr>") : QStringLiteral("<tr style='background-color:#E3E8E0'>");
        for (const QString& h : satirlar[i])
            out += i ? QStringLiteral("<td>%1</td>").arg(h.toHtmlEscaped()) : QStringLiteral("<td><b>%1</b></td>").arg(h.toHtmlEscaped());
        out += QStringLiteral("</tr>");
    }
    return out + QStringLiteral("</table>");
}

QString resim(QTextDocument& belge, const QImage& image, const char* ad, int enCok)
{
    belge.addResource(QTextDocument::ImageResource, QUrl(QLatin1String(ad)), image);
    QSizeF boyut = QSizeF(image.size()) / image.devicePixelRatio();
    if (boyut.width() > kGenislik || boyut.height() > enCok) boyut.scale(kGenislik, enCok, Qt::KeepAspectRatio);
    return QStringLiteral("<p align='center'><img src='%1' width='%2' height='%3'></p>").arg(QLatin1String(ad)).arg(int(boyut.width())).arg(int(boyut.height()));
}

QString baslik(const QString& s) { return QStringLiteral("<h3 style='color:#284C47'>%1</h3>").arg(s); }

QString paragraf(const QString& s) { return QStringLiteral("<p>%1</p>").arg(s.toHtmlEscaped().replace(u'\n', QStringLiteral("<br>"))); }

}

bool Rapor::yaz(Session* session, const Icerik& icerik, const QString& yol)
{
    const Document& doc = session->doc();
    QPdfWriter pdf(yol);
    pdf.setCreator(Metin::kUygulama);
    pdf.setTitle(session->displayName());
    pdf.setResolution(300);
    pdf.setPageLayout(QPageLayout(QPageSize(QPageSize::A4), QPageLayout::Portrait, QMarginsF()));

    QTextDocument belge;
    belge.setDefaultFont(QFont(QStringLiteral("Segoe UI"), 10));
    QString html = QStringLiteral("<h2>%1</h2>").arg((doc.title.isEmpty() ? session->displayName() : doc.title).toHtmlEscaped());
    const QString tarih = QLocale(QLocale::Turkish).toString(QDate::currentDate(), QStringLiteral("d MMMM yyyy"));
    html += paragraf(icerik.hazirlayan.isEmpty() ? tarih : icerik.hazirlayan + QStringLiteral(" · ") + tarih);
    if (!doc.lesson.purpose.isEmpty()) html += baslik(QStringLiteral("Amaç")) + paragraf(doc.lesson.purpose);
    html += baslik(QStringLiteral("Şema"));
    // 3 kat büyük çizilen şema, ekrandaki ölçüsünün 1,2 katını geçmez.
    QImage sema = icerik.sema;
    sema.setDevicePixelRatio(2.5);
    html += resim(belge, sema, "sema", 420);

    QVector<QStringList> elemanlar;
    for (const Component& c : doc.components) {
        const PartDef* def = Library::part(c.libraryId);
        if (def && !c.refdes.isEmpty() && def->spice != PartDef::Rail && def->spice != PartDef::Probe) elemanlar << QStringList{c.refdes, def->name, Library::valueLabel(c)};
    }
    QCollator sira;
    sira.setNumericMode(true);
    std::sort(elemanlar.begin(), elemanlar.end(), [&](const QStringList& a, const QStringList& b) { return sira.compare(a[0], b[0]) < 0; });
    elemanlar.prepend({QStringLiteral("Referans"), QStringLiteral("Tür"), QStringLiteral("Değer")});
    html += baslik(QStringLiteral("Elemanlar")) + tablo(elemanlar, 9);

    const SimulationResult& r = session->result();
    if (r.ok) {
        html += baslik(QStringLiteral("Analiz"));
        QString analiz = Metin::analiz(r.analysis.type);
        if (r.analysis.type == AnalysisSettings::Transient)
            analiz += QStringLiteral(", süre %1, en büyük adım %2").arg(Units::format(r.analysis.stopTime, QStringLiteral("s"), 4), Units::format(r.analysis.maxStep, QStringLiteral("s"), 4));
        else if (r.analysis.type == AnalysisSettings::Ac)
            analiz += QStringLiteral(", %1 ile %2 arası").arg(Units::format(r.analysis.acStart, QStringLiteral("Hz"), 4), Units::format(r.analysis.acStop, QStringLiteral("Hz"), 4));
        if (session->state() != Session::Current) analiz += QStringLiteral(". Bu çözüm şemanın son hâline ait değildir.");
        html += paragraf(analiz);
        const QImage grafik = PlotWidget::image(session, {900, 380}, 3);
        if (!grafik.isNull()) html += resim(belge, grafik, "grafik", 300);
        if (icerik.olcumler.size() > 1) html += baslik(QStringLiteral("Ölçümler")) + tablo(icerik.olcumler, icerik.olcumler.first().size() > 5 ? 7 : 9);
    }
    if (!icerik.yorum.isEmpty()) html += baslik(QStringLiteral("Yorum")) + paragraf(icerik.yorum);
    html += QStringLiteral("<p style='font-size:8pt; color:#5A6B68'>%1</p>").arg(Metin::kEgitimNotu.toHtmlEscaped());
    belge.setHtml(html);
    belge.print(&pdf);
    return QFileInfo(yol).size() > 0;
}
