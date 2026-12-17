#include "app/Splash.h"
#include "ui/Icons.h"
#include "ui/Metin.h"
#include "ui/Theme.h"

#include <QGuiApplication>
#include <QKeyEvent>
#include <QPainter>
#include <QScreen>
#include <cmath>

namespace {

constexpr int kDuration = 10000;
constexpr int kStaticDuration = 4000;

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

Splash::Splash(bool reducedMotion)
    : QWidget(nullptr, Qt::SplashScreen | Qt::FramelessWindowHint), static_(reducedMotion)
{
    setFixedSize(760, 480);
    setWindowTitle(Metin::kUygulama);
    setAccessibleName(Metin::kProje);
    if (const QScreen* s = QGuiApplication::primaryScreen()) move(s->availableGeometry().center() - rect().center());
    connect(&timer_, &QTimer::timeout, this, [this] {
        if (clock_.elapsed() >= (static_ ? kStaticDuration : kDuration)) finish();
        else if (!static_) update();
    });
}

void Splash::start(std::function<void()> done)
{
    done_ = std::move(done);
    clock_.start();
    show();
    raise();
    activateWindow();
    setFocus();
    timer_.start(16);
}

void Splash::finish()
{
    timer_.stop();
    if (!done_) return;
    const auto done = std::move(done_);
    done_ = nullptr;
    done();
    close();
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
    p.fillRect(rect(), QColor("#1F3940"));
    p.setPen(QColor("#94AAA2"));
    p.drawRect(QRectF(13.5, 13.5, 733, 453));
    p.fillRect(QRectF(14, 14, 732, 30), QColor("#D7DDD4"));
    p.fillRect(QRectF(14, 14, 7, 30), QColor("#B58145"));
    Icons::paintAppMark(p, QRectF(29, 20, 18, 18));
    p.setPen(QColor("#24383D"));
    p.setFont(Theme::uiFont(13, QFont::DemiBold));
    p.drawText(QRectF(55, 14, 500, 30), Qt::AlignVCenter, Metin::kUygulama);
    p.setPen(QColor("#54716E"));
    p.setBrush(QColor("#263F44"));
    p.drawRect(QRectF(36.5, 61.5, 687, 357));

    drawCircuit(p, progress);
    drawScope(p, progress);

    auto text = [&](double x, double baseline, const QString& s, const QFont& f, const char* color) {
        p.setFont(f);
        p.setPen(QColor(color));
        p.drawText(QPointF(x, baseline), s);
    };
    text(69, 256, Metin::kProje, Theme::uiFont(34, QFont::Bold), "#F1F0DF");
    text(70, 285, QStringLiteral("Devre şeması ve simülasyon programı"), Theme::uiFont(16), "#C3D2C7");
    p.setPen(QColor("#5A7773"));
    p.drawLine(QPointF(70, 310.5), QPointF(690, 310.5));
    text(70, 342, Metin::kOgrenci, Theme::uiFont(15), "#E2E5D8");
    const int okul = Metin::kOgrenci.isEmpty() ? 70 : 330;
    text(okul, 342, Metin::kUniversite, Theme::uiFont(15), "#E2E5D8");
    text(okul, 366, Metin::kBolum, Theme::uiFont(14), "#B9C9BB");
    p.fillRect(QRectF(70, 391, 620, 7), QColor("#3D5B5A"));
    p.fillRect(QRectF(70, 391, 620 * progress, 7), QColor("#B58145"));
    text(70, 446, QStringLiteral("Geçmek için tıklayın veya Esc tuşuna basın."), Theme::uiFont(12), "#AFC0B7");
    p.setFont(Theme::uiFont(12));
    p.drawText(QRectF(490, 432, 200, 18), Qt::AlignRight | Qt::AlignVCenter, QStringLiteral("Sürüm " APP_VERSION));
}
