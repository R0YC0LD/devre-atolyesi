#include "app/Splash.h"
#include "app/Ornekler.h"
#include "library/Library.h"
#include "sim/Solver.h"
#include "ui/Icons.h"
#include "ui/Metin.h"
#include "ui/Theme.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QGuiApplication>
#include <QLocale>
#include <QProcess>
#include <QRegularExpression>
#include <QSet>
#include <QKeyEvent>
#include <QLinearGradient>
#include <QPainter>
#include <QScreen>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <memory>

namespace {

constexpr int kDuration = 10000;
constexpr int kStaticDuration = 3000;
constexpr double kW = 1280, kH = 720;

// Bir işi sürenin verilen dilimine yayar: 0 başlamadı, 1 bitti.
double stage(double progress, double from, double to) { return qBound(0.0, (progress - from) / (to - from), 1.0); }

// Çoklu çizginin baştan verilen oran kadarını çizer.
void drawPart(QPainter& p, const QPolygonF& line, double part)
{
    if (part <= 0) return;
    double total = 0;
    for (int i = 1; i < line.size(); ++i) total += QLineF(line[i - 1], line[i]).length();
    double left = total * part;
    QPolygonF drawn{line.first()};
    for (int i = 1; i < line.size() && left > 0; ++i) {
        const QLineF l(line[i - 1], line[i]);
        drawn << (l.length() <= left ? line[i] : l.pointAt(left / l.length()));
        left -= l.length();
    }
    p.drawPolyline(drawn);
}

// Yarım dalga doğrultucu önce telleriyle, sonra elemanlarıyla çizilir.
void drawCircuit(QPainter& p, double progress)
{
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(QColor("#8FB7AC"), 2, Qt::SolidLine, Qt::FlatCap, Qt::MiterJoin));
    drawPart(p, {{96, 124}, {96, 92}, {176, 92}}, stage(progress, 0.02, 0.10));
    drawPart(p, {{208, 92}, {300, 92}, {300, 122}}, stage(progress, 0.10, 0.18));
    drawPart(p, {{300, 170}, {300, 202}, {96, 202}, {96, 168}}, stage(progress, 0.18, 0.28));

    p.setPen(QPen(QColor("#D8B27A"), 2, Qt::SolidLine, Qt::FlatCap, Qt::MiterJoin));
    const double source = stage(progress, 0.24, 0.31);
    if (source > 0) p.drawArc(QRectF(74, 124, 44, 44), 90 * 16, int(-360 * 16 * source));
    QPolygonF wave;
    for (int x = -12; x <= 12; ++x) wave << QPointF(96 + x, 146 - 9 * std::sin(x * 3.14159265 / 12));
    drawPart(p, wave, stage(progress, 0.30, 0.34));
    drawPart(p, {{176, 92}, {180, 92}, {180, 80}, {204, 92}, {180, 104}, {180, 92}}, stage(progress, 0.31, 0.37));
    drawPart(p, {{204, 80}, {204, 104}}, stage(progress, 0.36, 0.39));
    drawPart(p, {{204, 92}, {208, 92}}, stage(progress, 0.38, 0.40));
    drawPart(p, {{300, 122}, {300, 126}, {309, 129}, {291, 136}, {309, 143}, {291, 150}, {309, 157}, {291, 163}, {300, 166}, {300, 170}}, stage(progress, 0.36, 0.43));
    const double ground = stage(progress, 0.42, 0.46);
    for (int i = 0; i < 3; ++i) {
        const double half = (13 - 4 * i) * ground;
        if (ground > 0) p.drawLine(QPointF(198 - half, 208 + 5 * i), QPointF(198 + half, 208 + 5 * i));
    }
    if (ground > 0) p.drawLine(QPointF(198, 202), QPointF(198, 202 + 6 * ground));
}

// Giriş ve çıkış gerilimi aynı eksende, devre tamamlandıktan sonra soldan sağa çizilir.
void drawScope(QPainter& p, double progress)
{
    const QRectF a(356, 78, 334, 142);
    p.setPen(QPen(QColor("#38565A"), 1));
    for (int i = 0; i <= 8; ++i) p.drawLine(QPointF(a.left() + a.width() * i / 8, a.top()), QPointF(a.left() + a.width() * i / 8, a.bottom()));
    for (int i = 0; i <= 4; ++i) p.drawLine(QPointF(a.left(), a.top() + a.height() * i / 4), QPointF(a.right(), a.top() + a.height() * i / 4));
    p.setPen(QPen(QColor("#64837F"), 1));
    p.drawLine(QPointF(a.left(), a.center().y()), QPointF(a.right(), a.center().y()));

    const double reach = stage(progress, 0.48, 0.94);
    if (reach <= 0) return;
    QPolygonF in, out;
    for (int x = 0; x <= int(a.width() * reach); ++x) {
        const double v = 5 * std::sin(x / a.width() * 5 * 3.14159265);
        in << QPointF(a.left() + x, a.center().y() - v * 11);
        out << QPointF(a.left() + x, a.center().y() - qMax(0.0, v - 0.7) * 11);
    }
    p.setPen(QPen(QColor("#86A7A0"), 1.4, Qt::DashLine));
    p.drawPolyline(in);
    p.setPen(QPen(QColor("#B9D68F"), 2.2, Qt::SolidLine, Qt::FlatCap, Qt::RoundJoin));
    p.drawPolyline(out);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor("#D4E5AD"));
    p.drawEllipse(out.last(), 3.5, 3.5);
}

}

namespace {

// Çözücü sürecini küçük bir gerilim bölücüyle bir kez çalıştırır: ngspice'ın yüklendiği ve çözdüğü buradan anlaşılır.
void cozucuDenemesi(const Splash::Bitti& bitti)
{
    const QString dll = QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("ngspice.dll"));
    if (!QFileInfo::exists(Solver::executablePath())) return bitti(false, QStringLiteral("cozucu.exe bulunamadı"));
    if (!QFileInfo::exists(dll)) return bitti(false, QStringLiteral("ngspice.dll bulunamadı"));
    auto* p = new QProcess;
    auto cikti = std::make_shared<QByteArray>();
    QObject::connect(p, &QProcess::readyReadStandardOutput, p, [p, cikti] { *cikti += p->readAllStandardOutput(); });
    QObject::connect(p, &QProcess::errorOccurred, p, [p, bitti](QProcess::ProcessError e) {
        if (e != QProcess::FailedToStart) return;
        bitti(false, QStringLiteral("cozucu.exe başlatılamadı"));
        p->deleteLater();
    });
    QObject::connect(p, &QProcess::finished, p, [p, cikti, bitti] {
        *cikti += p->readAllStandardOutput();
        static const QRegularExpression surum(QStringLiteral("ngspice-(\\d+)"));
        const QString surumAdi = surum.match(QString::fromUtf8(*cikti)).captured(0);
        double v2 = qQNaN();
        const qsizetype at = cikti->indexOf("VEC V(2)\t");
        if (at >= 0) {
            const qsizetype eol = cikti->indexOf('\n', at);
            if (eol > 0 && cikti->size() >= eol + 1 + qsizetype(sizeof(double))) std::memcpy(&v2, cikti->constData() + eol + 1, sizeof(double));
        }
        if (!cikti->contains("SON 0") || qIsNaN(v2))
            bitti(false, QStringLiteral("deneme çözümü başarısız; şemada çözüm hata verebilir"));
        else
            bitti(true, QStringLiteral("%1 · deneme: V(2) = %2 V").arg(surumAdi.isEmpty() ? QStringLiteral("ngspice") : surumAdi, QLocale().toString(v2, 'f', 3)));
        p->deleteLater();
    });
    p->setWorkingDirectory(QCoreApplication::applicationDirPath());
    p->start(Solver::executablePath(), QStringList());
    p->write("* Devre Atolyesi baslangic denemesi\nV1 1 0 5\nR1 1 2 1k\nR2 2 0 1k\n.op\n.end\n");
    p->closeWriteChannel();
}

}


void Splash::standartAdimlar(const Tercihler& tercih, std::function<void()> pencereKur)
{
    adimEkle(QStringLiteral("Ayarlar"), [tercih](const Splash::Bitti& bitti) {
        bitti(true, QStringLiteral("tema %1, otomatik çözüm %2, kurtarma %3 sn")
                        .arg(tercih.koyuMu() ? QStringLiteral("koyu") : QStringLiteral("açık"),
                             tercih.otomatikCoz ? QStringLiteral("açık") : QStringLiteral("kapalı"))
                        .arg(tercih.kurtarmaSaniye));
    });
    adimEkle(QStringLiteral("Bileşen kütüphanesi"), [](const Splash::Bitti& bitti) {
        bitti(true, QStringLiteral("%1 satır, %2 eleman türü").arg(Library::items().size()).arg(Library::parts().size()));
    });
    adimEkle(QStringLiteral("SPICE modelleri"), [](const Splash::Bitti& bitti) {
        const auto& m = Library::builtInModels();
        bitti(!m.isEmpty(), QStringLiteral("%1 model, %2 veri sayfası kaydı").arg(m.size()).arg(Library::veriSayfasiSayisi()));
    });
    adimEkle(QStringLiteral("Hazır devreler"), [](const Splash::Bitti& bitti) {
        const auto& l = Ornekler::liste();
        QSet<QString> gruplar;
        for (const auto& o : l) gruplar.insert(o.grup);
        if (l.isEmpty()) bitti(false, QStringLiteral("examples klasöründe devre bulunamadı"));
        else bitti(true, QStringLiteral("%1 devre, %2 konu").arg(l.size()).arg(gruplar.size()));
    });
    adimEkle(QStringLiteral("Simülasyon çözücüsü"), cozucuDenemesi, true);
    adimEkle(QStringLiteral("Ana pencere"), [pencereKur](const Splash::Bitti& bitti) {
        pencereKur();
        bitti(true, QStringLiteral("şema alanı, araç çubuğu ve paneller kuruldu"));
    });

}

Splash::Splash(bool reducedMotion)
    : QWidget(nullptr, Qt::SplashScreen | Qt::FramelessWindowHint), static_(reducedMotion)
{
    setWindowTitle(Metin::kUygulama);
    setAccessibleName(Metin::kProje);
    setCursor(Qt::BusyCursor);
    if (const QScreen* s = QGuiApplication::primaryScreen()) setGeometry(s->geometry());
    connect(&timer_, &QTimer::timeout, this, [this] {
        ilerle();
        update();
    });
}

void Splash::adimEkle(const QString& ad, Is is, bool atlanabilir)
{
    Adim a;
    a.ad = ad;
    a.is = std::move(is);
    a.atlanabilir = atlanabilir;
    adimlar_.append(a);
}

void Splash::start(std::function<void()> done)
{
    done_ = std::move(done);
    clock_.start();
    showFullScreen();
    raise();
    activateWindow();
    setFocus();
    timer_.start(16);
}

int Splash::bitenSayisi() const
{
    return int(std::count_if(adimlar_.begin(), adimlar_.end(), [](const Adim& a) { return a.bitti; }));
}

// Adımlar süreye yayılır ki okunabilsin; her adımın kendi işi ancak sırası gelince çalışır.
void Splash::ilerle()
{
    const qint64 t = clock_.elapsed();
    const int n = int(adimlar_.size());
    for (int i = 0; i < n; ++i) {
        if (adimlar_[i].bitti) continue;
        if (adimlar_[i].basladi) return;
        const qint64 sira = static_ || skipping_ ? 0 : qint64(kDuration * (0.06 + 0.74 * i / qMax(1, n)));
        if (t >= sira) baslat(i);
        return;
    }
    if (t >= (static_ ? kStaticDuration : kDuration)) finish();
}

void Splash::baslat(int i)
{
    Adim& a = adimlar_[i];
    a.basladi = true;
    a.baslangic = clock_.elapsed();
    QElapsedTimer olcum;
    olcum.start();
    a.is([this, i, olcum](bool ok, const QString& sonuc) {
        Adim& b = adimlar_[i];
        if (b.bitti) return;
        b.bitti = true;
        b.ok = ok;
        b.sonuc = sonuc;
        b.ms = olcum.elapsed();
        update();
    });
}

void Splash::finish()
{
    if (!done_) return;
    // Atlanınca kalan adımlar hemen çalışır; yalnız beklemesi uzun süren deneme çözümü atlanır.
    skipping_ = true;
    for (int i = 0; i < adimlar_.size(); ++i) {
        Adim& a = adimlar_[i];
        if (a.bitti) continue;
        if (a.atlanabilir) {
            a.bitti = a.basladi = true;
            a.ok = true;
            a.sonuc = QStringLiteral("atlandı, ilk çözümde denenecek");
            continue;
        }
        if (!a.basladi) baslat(i);
    }
    timer_.stop();
    const auto done = std::move(done_);
    done_ = nullptr;
    // Ana pencere açılırken başlangıç sorusu kendi döngüsünü çalıştırır; açılış önce kapanmalı.
    close();
    done();
}

void Splash::keyPressEvent(QKeyEvent* e)
{
    if (e->key() == Qt::Key_Escape || e->key() == Qt::Key_Return || e->key() == Qt::Key_Space) finish();
}

void Splash::mousePressEvent(QMouseEvent*) { finish(); }

void Splash::paintEvent(QPaintEvent*)
{
    const double progress = static_ ? 1.0 : qBound(0.0, double(clock_.elapsed()) / kDuration, 1.0);
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    // Bütün ekran çizim kâğıdı gibi ızgaralıdır; içerik ortadaki 1280 × 720 alana ölçeklenir.
    p.fillRect(rect(), QColor("#1D363C"));
    for (int x = 0, k = 0; x < width(); x += 12, ++k) {
        p.setPen(QColor(k % 10 ? "#223E45" : "#29484F"));
        p.drawLine(QPointF(x + 0.5, 0), QPointF(x + 0.5, height()));
    }
    for (int y = 0, k = 0; y < height(); y += 12, ++k) {
        p.setPen(QColor(k % 10 ? "#223E45" : "#29484F"));
        p.drawLine(QPointF(0, y + 0.5), QPointF(width(), y + 0.5));
    }
    const double s = qMin(width() / kW, height() / kH);
    p.translate((width() - kW * s) / 2, (height() - kH * s) / 2);
    p.scale(s, s);

    auto text = [&](const QRectF& r, int flags, const QString& str, const QFont& f, const QColor& c) {
        p.setFont(f);
        p.setPen(c);
        p.drawText(r, flags, str);
    };

    // Sayfa kenar çizgisi ve köşe işaretleri
    p.setPen(QPen(QColor("#7E9C95"), 1.2));
    p.setBrush(Qt::NoBrush);
    p.drawRect(QRectF(24, 24, kW - 48, kH - 48));
    p.setPen(QPen(QColor("#4E6E6A"), 1));
    p.drawRect(QRectF(32, 32, kW - 64, kH - 64));

    Icons::paintAppMark(p, QRectF(64, 66, 40, 40));
    text(QRectF(120, 56, 700, 56), Qt::AlignLeft | Qt::AlignVCenter, Metin::kUygulama, Theme::uiFont(44, QFont::Bold), QColor("#F1F0DF"));
    text(QRectF(66, 116, 700, 26), Qt::AlignLeft | Qt::AlignVCenter, QStringLiteral("Devre şeması ve simülasyon programı"), Theme::uiFont(19), QColor("#C3D2C7"));
    text(QRectF(66, 142, 700, 24), Qt::AlignLeft | Qt::AlignVCenter, Metin::kProje, Theme::uiFont(16, QFont::DemiBold), QColor("#D8B27A"));

    // Devre ve osiloskop çizimi, sol alanda
    p.save();
    p.setPen(QPen(QColor("#54716E"), 1));
    p.setBrush(QColor("#22424A"));
    p.drawRect(QRectF(64.5, 196.5, 700, 270));
    p.translate(8, 150);
    drawCircuit(p, progress);
    drawScope(p, progress);
    p.restore();
    text(QRectF(80, 418, 330, 20), Qt::AlignLeft | Qt::AlignVCenter, QStringLiteral("Yarım dalga doğrultucu"), Theme::uiFont(13), QColor("#AFC0B7"));
    text(QRectF(364, 418, 380, 20), Qt::AlignLeft | Qt::AlignVCenter, QStringLiteral("giriş: kesikli · çıkış: düz çizgi"), Theme::digitFont(12), QColor("#8FA9A2"));

    // Başlatma kaydı
    const QRectF log(800, 196, 416, 270);
    p.setPen(QPen(QColor("#54716E"), 1));
    p.setBrush(QColor("#183036"));
    p.drawRect(log.adjusted(0.5, 0.5, -0.5, -0.5));
    p.fillRect(QRectF(log.left() + 1, log.top() + 1, log.width() - 2, 28), QColor("#2A4A50"));
    text(QRectF(log.left() + 12, log.top(), 300, 30), Qt::AlignLeft | Qt::AlignVCenter, QStringLiteral("BAŞLATMA KAYDI"), Theme::uiFont(12, QFont::DemiBold), QColor("#D7DDD4"));
    text(QRectF(log.right() - 112, log.top(), 100, 30), Qt::AlignRight | Qt::AlignVCenter, QStringLiteral("süre"), Theme::uiFont(12), QColor("#9DB7AE"));
    const double rowH = qMin(34.0, (log.height() - 36) / qMax(1, int(adimlar_.size())));
    for (int i = 0; i < adimlar_.size(); ++i) {
        const Adim& a = adimlar_[i];
        const double y = log.top() + 34 + i * rowH;
        QColor mark("#3E5C5E"), title("#7F9893");
        QString state = QStringLiteral("bekliyor");
        if (a.bitti) {
            mark = a.ok ? QColor("#8DB67A") : QColor("#D9735F");
            title = QColor("#E8EADF");
            state = a.ok ? QStringLiteral("tamam") : QStringLiteral("hata");
        } else if (a.basladi) {
            mark = QColor("#D8B27A");
            title = QColor("#F1F0DF");
            state = QStringLiteral("çalışıyor");
        }
        p.fillRect(QRectF(log.left() + 12, y + 6, 8, 8), mark);
        text(QRectF(log.left() + 30, y, 250, 20), Qt::AlignLeft | Qt::AlignVCenter, a.ad, Theme::uiFont(14, a.basladi && !a.bitti ? QFont::DemiBold : QFont::Normal), title);
        text(QRectF(log.right() - 152, y, 140, 20), Qt::AlignRight | Qt::AlignVCenter,
             a.bitti ? QStringLiteral("%1  %2 ms").arg(state).arg(a.ms) : state, Theme::digitFont(12), mark.lighter(115));
        if (a.bitti && !a.sonuc.isEmpty())
            text(QRectF(log.left() + 30, y + 17, log.width() - 42, 16), Qt::AlignLeft | Qt::AlignVCenter,
                 QFontMetrics(Theme::digitFont(11)).elidedText(a.sonuc, Qt::ElideRight, int(log.width() - 42)), Theme::digitFont(11),
                 a.ok ? QColor("#9DB7AE") : QColor("#E79A88"));
    }

    // İlerleme çubuğu: tamamlanan adım sayısı, kabartmalı oluk içinde
    const int total = int(adimlar_.size());
    const int done = bitenSayisi();
    const QRectF bar(64, 500, kW - 128, 18);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor("#132A2F"));
    p.drawRect(bar);
    p.setPen(QPen(QColor("#0E1F23"), 1));
    p.drawLine(bar.topLeft() + QPointF(0, 0.5), bar.topRight() + QPointF(0, 0.5));
    p.setPen(QPen(QColor("#3F5F62"), 1));
    p.drawLine(bar.bottomLeft() - QPointF(0, 0.5), bar.bottomRight() - QPointF(0, 0.5));
    const double frac = total ? double(done) / total : 1.0;
    if (frac > 0) {
        const QRectF fill(bar.left() + 2, bar.top() + 2, (bar.width() - 4) * frac, bar.height() - 4);
        QLinearGradient g(fill.topLeft(), fill.bottomLeft());
        g.setColorAt(0, QColor("#C99659"));
        g.setColorAt(1, QColor("#9C6D37"));
        p.fillRect(fill, g);
        p.setPen(QPen(QColor("#E0BC86"), 1));
        p.drawLine(fill.topLeft() + QPointF(0, 0.5), fill.topRight() + QPointF(0, 0.5));
    }
    QString current;
    for (const Adim& a : adimlar_)
        if (a.basladi && !a.bitti) current = a.ad + QStringLiteral("…");
    if (current.isEmpty() && done < total) current = QStringLiteral("Sırada: ") + adimlar_[done].ad;
    if (current.isEmpty()) current = QStringLiteral("Hazır. Ana pencere açılıyor.");
    text(QRectF(64, 524, 700, 22), Qt::AlignLeft | Qt::AlignVCenter, current, Theme::uiFont(14), QColor("#E2E5D8"));
    text(QRectF(kW - 364, 524, 300, 22), Qt::AlignRight | Qt::AlignVCenter, QStringLiteral("%1 / %2 adım").arg(done).arg(total), Theme::digitFont(13), QColor("#C3D2C7"));

    // Teknik resim antedi
    const QRectF tb(kW - 520, 572, 456, 104);
    p.setPen(QPen(QColor("#7E9C95"), 1));
    p.setBrush(QColor("#1A3237"));
    p.drawRect(tb.adjusted(0.5, 0.5, -0.5, -0.5));
    p.drawLine(QPointF(tb.left() + 110.5, tb.top()), QPointF(tb.left() + 110.5, tb.bottom()));
    const QStringList keys{QStringLiteral("Proje"), QStringLiteral("Okul"), QStringLiteral("Bölüm"), Metin::kOgrenci.isEmpty() ? QStringLiteral("Sürüm") : QStringLiteral("Öğrenci")};
    const QStringList vals{Metin::kProje, Metin::kUniversite, Metin::kBolum,
                           Metin::kOgrenci.isEmpty() ? QStringLiteral(APP_VERSION) : Metin::kOgrenci};
    for (int i = 0; i < 4; ++i) {
        const double y = tb.top() + i * 26;
        if (i) p.drawLine(QPointF(tb.left(), y + 0.5), QPointF(tb.right(), y + 0.5));
        text(QRectF(tb.left() + 10, y, 96, 26), Qt::AlignLeft | Qt::AlignVCenter, keys[i], Theme::uiFont(12), QColor("#9DB7AE"));
        text(QRectF(tb.left() + 120, y, tb.width() - 128, 26), Qt::AlignLeft | Qt::AlignVCenter,
             QFontMetrics(Theme::uiFont(13)).elidedText(vals[i], Qt::ElideRight, int(tb.width() - 128)), Theme::uiFont(13), QColor("#E2E5D8"));
    }
    text(QRectF(64, 600, 560, 22), Qt::AlignLeft | Qt::AlignVCenter, QStringLiteral("Geçmek için tıklayın veya Esc tuşuna basın."), Theme::uiFont(13), QColor("#AFC0B7"));
    if (!Metin::kOgrenci.isEmpty())
        text(QRectF(64, 624, 560, 22), Qt::AlignLeft | Qt::AlignVCenter, QStringLiteral("Sürüm " APP_VERSION), Theme::digitFont(12), QColor("#8FA9A2"));
    text(QRectF(64, 650, 560, 22), Qt::AlignLeft | Qt::AlignVCenter, QStringLiteral("Eğitim amaçlı simülasyon; sonuçlar gerçek ölçüm yerine geçmez."), Theme::uiFont(12), QColor("#8FA9A2"));
}
