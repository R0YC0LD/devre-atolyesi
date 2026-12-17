#include "ui/PlotWidget.h"
#include "domain/Units.h"
#include "sim/Measurement.h"
#include "ui/Theme.h"

#include <QContextMenuEvent>
#include <QLocale>
#include <QMenu>
#include <QMouseEvent>
#include <QPainter>
#include <algorithm>
#include <climits>
#include <cmath>

namespace {

constexpr int kRow = 20;
constexpr int kLegend = 220, kLegendCursors = 340;
constexpr double kCell = 78;

bool onLeft(const QString& unit) { return unit == u"V" || unit == u"dB"; }

double niceStep(double span, int divisions, const QString& unit = {})
{
    const double raw = span / divisions;
    if (unit == u"°")
        for (double m : {5.0, 15.0, 30.0, 45.0, 90.0, 180.0})
            if (m >= raw) return m;
    const double base = std::pow(10.0, std::floor(std::log10(raw)));
    for (double m : {1.0, 2.0, 5.0})
        if (m * base >= raw) return m * base;
    return 10 * base;
}

QString tick(double v, double step, const QString& unit) { return Units::format(std::abs(v) < step * 1e-6 ? 0.0 : v, unit, 5); }

void cells(QPainter& p, const QRectF& r, const QString& a, const QString& b, const QString& delta)
{
    QRectF box(r.right() - 3 * kCell, r.top(), kCell, r.height());
    for (const QString& s : {a, b, delta}) {
        p.drawText(box, Qt::AlignRight | Qt::AlignVCenter, s);
        box.translate(kCell, 0);
    }
}

}

PlotWidget::PlotWidget(QWidget* parent) : QWidget(parent)
{
    setMouseTracking(true);
    setFocusPolicy(Qt::StrongFocus);
    setMinimumHeight(110);
    setAccessibleName(QStringLiteral("Analiz grafiği"));
}

void PlotWidget::show(Session* session)
{
    if (session != session_) zoomed_ = false;
    session_ = session;
    refresh();
}

void PlotWidget::refresh()
{
    traces_ = session_ ? session_->traces() : QVector<Trace>();
    const bool ok = session_ && session_->result().ok;
    log_ = ok && session_->result().analysis.type == AnalysisSettings::Ac;
    axis_ = ok ? session_->result().axis : QVector<double>();
    if (log_)
        for (double& x : axis_) x = std::log10(x);
    for (Trace& t : traces_) {
        if (!t.kept) t.axis = axis_.size() > t.values.size() ? axis_.mid(0, t.values.size()) : axis_;
        else if (log_)
            for (double& x : t.axis) x = std::log10(x);
    }
    const QString key = axis_.isEmpty() ? QString() : QStringLiteral("%1 %2 %3").arg(unit()).arg(axis_.first()).arg(axis_.last());
    if (!axis_.isEmpty() && (!zoomed_ || key != axisKey_)) {
        from_ = axis_.first();
        to_ = axis_.last();
        zoomed_ = false;
        if (key != axisKey_) {
            cursor_[0] = from_ + (to_ - from_) * 0.25;
            cursor_[1] = from_ + (to_ - from_) * 0.75;
        }
    }
    axisKey_ = key;
    update();
}

void PlotWidget::syncReadPoint()
{
    if (session_) session_->setReadPoint(cursors_ && !axis_.isEmpty() ? shown(cursor_[0]) : std::nan(""));
}

bool PlotWidget::hasData() const
{
    if (axis_.size() < 2) return false;
    for (const Trace& t : traces_)
        if (!t.values.isEmpty()) return true;
    return false;
}

void PlotWidget::zoomAll()
{
    zoomed_ = false;
    refresh();
}

void PlotWidget::zoomBy(double factor, double center)
{
    if (axis_.size() < 2) return;
    const double full = axis_.last() - axis_.first(), span = qBound(full * 1e-4, (to_ - from_) / factor, full);
    const double ratio = (center - from_) / (to_ - from_);
    from_ = qBound(axis_.first(), center - span * ratio, axis_.last() - span);
    to_ = from_ + span;
    zoomed_ = span < full;
    update();
}

void PlotWidget::setCursorsVisible(bool on)
{
    cursors_ = on;
    syncReadPoint();
    update();
}

void PlotWidget::moveCursor(int which, double t)
{
    active_ = which;
    cursor_[which] = qBound(axis_.first(), t, axis_.last());
    if (which == 0) syncReadPoint();
    update();
}

QRectF PlotWidget::plotArea() const
{
    bool onL = false, onR = false;
    for (const Trace& t : traces_) (onLeft(t.unit) ? onL : onR) = true;
    const double left = onL || !onR ? 64 : 16, right = (onR ? 64 : 14) + (cursors_ ? kLegendCursors : kLegend);
    return QRectF(rect()).adjusted(left, 12, -right, -26);
}

QRectF PlotWidget::rowRect(int i) const
{
    const int w = cursors_ ? kLegendCursors : kLegend;
    return {double(width() - w), 10.0 + (i + (cursors_ ? 1 : 0)) * kRow, w - 12.0, double(kRow)};
}

PlotWidget::Range PlotWidget::rangeOf(const QString& unit) const
{
    Range out;
    double low = 1e300, high = -1e300;
    for (const Trace& t : traces_) {
        if (t.unit != unit) continue;
        out.used = true;
        const int n = int(qMin(t.values.size(), t.axis.size()));
        for (int i = 0; i < n; ++i) {
            if (t.axis[i] < from_ || t.axis[i] > to_) continue;
            low = qMin(low, t.values[i]);
            high = qMax(high, t.values[i]);
        }
    }
    if (low > high) return out;
    low = qMin(low, 0.0);
    high = qMax(high, 0.0);
    if (high - low < 1e-12) high = low + 1e-3;
    const double margin = (high - low) * 0.07;
    out.low = low < 0 ? low - margin : low;
    out.high = high > 0 ? high + margin : high;
    return out;
}

// Gerilim ve akım eksenlerinin sıfırı aynı yükseklikte durur.
void PlotWidget::alignZeros(Range& a, Range& b)
{
    // Sıfırın alttan oranı. İki iz aynı yönlüyse eksenlerden biri tam dolar, zıt yönlüyse sıfır ortada kalır.
    const double za = -a.low / (a.high - a.low), zb = -b.low / (b.high - b.low);
    double zero = qMax(za, zb);
    if (zero > 0.75 && qMin(za, zb) < 0.25) zero = 0.5;
    for (Range* r : {&a, &b}) {
        const double span = qMax(zero < 1 ? r->high / (1 - zero) : 0.0, zero > 0 ? -r->low / zero : 0.0);
        r->low = -zero * span;
        r->high = (1 - zero) * span;
    }
}

double PlotWidget::axisAt(double x) const
{
    const QRectF a = plotArea();
    return from_ + (x - a.left()) / a.width() * (to_ - from_);
}

double PlotWidget::xOf(double t) const
{
    const QRectF a = plotArea();
    return a.left() + (t - from_) / (to_ - from_) * a.width();
}

QString PlotWidget::emptyText() const
{
    if (!session_) return {};
    if (session_->doc().analysis.type == AnalysisSettings::OperatingPoint)
        return QStringLiteral("Çalışma noktası tek bir değerdir, grafiği yoktur.\nGrafik için araç çubuğundan başka bir analiz seçin.");
    if (session_->state() == Session::Running && axis_.isEmpty()) return QStringLiteral("Hesaplanıyor");
    if (axis_.isEmpty()) return QStringLiteral("Çözüm yok\nF5 ile seçili analizi çalıştırın.");
    return QStringLiteral("Grafikte iz yok\nGerilim için bir tele çift tıklayın, akım için elemana sağ tıklayın.");
}

void PlotWidget::drawLogTicks(QPainter& p, const QRectF& a) const
{
    const Theme& t = Theme::current();
    const double decade = a.width() / (to_ - from_);
    double lastLabel = -1e9;
    for (int d = int(std::floor(from_)); d <= int(std::ceil(to_)); ++d)
        for (int m = 1; m < 10; ++m) {
            const double v = d + std::log10(double(m));
            if (v < from_ - 1e-9 || v > to_ + 1e-9 || (m > 1 && decade < 40)) continue;
            const double x = xOf(v);
            p.setPen(m == 1 ? t.gridMajor : t.gridFine);
            p.drawLine(QPointF(x, a.top()), QPointF(x, a.bottom()));
            const bool label = m == 1 || (decade > 220 && (m == 2 || m == 5)) || decade > 900;
            if (!label || x - lastLabel < 56) continue;
            lastLabel = x;
            p.setPen(t.inkMuted);
            p.drawText(QRectF(x - 50, a.bottom() + 4, 100, 16), Qt::AlignCenter, Units::format(m * std::pow(10.0, d), unit(), 4));
        }
}

// Her gerilim izinin tepe kazancı ve 3 dB noktaları, iz listesinin altında.
void PlotWidget::drawBands(QPainter& p) const
{
    const Theme& t = Theme::current();
    int row = int(traces_.size());
    for (const Trace& tr : traces_) {
        if (tr.unit != u"dB" || tr.kept) continue;
        const Measurement::Band b = Measurement::halfPower(tr.axis, tr.values);
        QStringList edges;
        for (double x : {b.low, b.high})
            if (!std::isnan(x)) edges << Units::format(std::pow(10.0, x), unit(), 3);
        if (edges.isEmpty() || rowRect(row + 1).bottom() > height() - 26) continue;
        p.setFont(Theme::uiFont(12));
        p.setPen(t.ink);
        p.drawText(rowRect(row++), Qt::AlignLeft | Qt::AlignVCenter, QStringLiteral("%1 tepe %2").arg(tr.name, Units::formatReading(b.peak, tr.unit)));
        p.setPen(t.inkMuted);
        p.drawText(rowRect(row++), Qt::AlignLeft | Qt::AlignVCenter, QStringLiteral("−3 dB: ") + edges.join(QStringLiteral(" ve ")));
    }
}

void PlotWidget::drawAxes(QPainter& p, const QRectF& a, const Range& left, const Range& right) const
{
    const Theme& t = Theme::current();
    p.setFont(Theme::uiFont(11));
    const double ts = niceStep(to_ - from_, qMax(2, int(a.width() / 90)));
    if (log_) drawLogTicks(p, a);
    else for (double v = std::ceil(from_ / ts - 1e-9) * ts; v <= to_ + ts * 1e-6; v += ts) {
        const double x = xOf(v);
        p.setPen(t.gridMajor);
        p.drawLine(QPointF(x, a.top()), QPointF(x, a.bottom()));
        p.setPen(t.inkMuted);
        p.drawText(QRectF(x - 50, a.bottom() + 4, 100, 16), Qt::AlignCenter, tick(v, ts, unit()));
    }
    auto axis = [&](const Range& r, const QString& unit, bool left, bool lines) {
        const double step = niceStep(r.high - r.low, qMax(2, int(a.height() / 30)), unit);
        for (double v = std::ceil(r.low / step - 1e-9) * step; v <= r.high + step * 1e-6; v += step) {
            const double y = a.bottom() - (v - r.low) / (r.high - r.low) * a.height();
            if (lines) {
                p.setPen(std::abs(v) < step * 1e-6 ? t.inkMuted : t.gridMajor);
                p.drawLine(QPointF(a.left(), y), QPointF(a.right(), y));
            }
            p.setPen(t.inkMuted);
            const QRectF box = left ? QRectF(a.left() - 64, y - 8, 58, 16) : QRectF(a.right() + 6, y - 8, 58, 16);
            p.drawText(box, (left ? Qt::AlignRight : Qt::AlignLeft) | Qt::AlignVCenter, tick(v, step, unit));
        }
    };
    if (left.used) axis(left, log_ ? QStringLiteral("dB") : QStringLiteral("V"), true, true);
    if (right.used) axis(right, log_ ? QStringLiteral("°") : QStringLiteral("A"), false, !left.used);
    p.setPen(t.frame);
    p.setBrush(Qt::NoBrush);
    p.drawRect(a);
}

void PlotWidget::drawTraces(QPainter& p, const QRectF& a, const Range& left, const Range& right, bool stale) const
{
    p.save();
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setClipRect(a);
    for (int i = 0; i < traces_.size(); ++i) {
        const Trace& tr = traces_[i];
        const Range& r = onLeft(tr.unit) ? left : right;
        const QVector<double>& axis = tr.axis;
        const int n = int(qMin(tr.values.size(), axis.size()));
        if (n < 2) continue;
        auto yOf = [&](double v) { return a.bottom() - (v - r.low) / (r.high - r.low) * a.height(); };
        const int begin = qMax(0, int(std::lower_bound(axis.begin(), axis.begin() + n, from_) - axis.begin()) - 1);
        const int end = qMin(n, int(std::upper_bound(axis.begin(), axis.begin() + n, to_) - axis.begin()) + 1);
        QPolygonF line;
        if (end - begin <= 3 * a.width()) {
            for (int k = begin; k < end; ++k) line << QPointF(xOf(axis[k]), yOf(tr.values[k]));
        } else {
            // Piksel sütunu başına en küçük ve en büyük değer korunur, tepe kaybolmaz.
            int column = INT_MIN;
            double low = 0, high = 0, last = 0;
            auto flush = [&] {
                if (column == INT_MIN) return;
                line << QPointF(column, yOf(low)) << QPointF(column, yOf(high)) << QPointF(column, yOf(last));
            };
            for (int k = begin; k < end; ++k) {
                const int c = int(std::floor(xOf(axis[k])));
                last = tr.values[k];
                if (c != column) {
                    flush();
                    column = c;
                    low = high = last;
                }
                low = qMin(low, last);
                high = qMax(high, last);
            }
            flush();
        }
        QPen pen(stale ? Theme::current().inkMuted : Theme::trace(i), 1.8, Theme::traceStyle(i));
        pen.setJoinStyle(Qt::RoundJoin);
        p.setPen(pen);
        p.drawPolyline(line);
    }
    p.restore();
}

void PlotWidget::drawLegend(QPainter& p, bool stale) const
{
    const Theme& t = Theme::current();
    if (cursors_) {
        p.setFont(Theme::uiFont(11, QFont::DemiBold));
        p.setPen(t.inkMuted);
        cells(p, rowRect(-1), QStringLiteral("A"), QStringLiteral("B"), QStringLiteral("B − A"));
    }
    for (int i = 0; i < traces_.size(); ++i) {
        const QRectF r = rowRect(i);
        if (r.bottom() > height() - 26 || (i + 1 < traces_.size() && rowRect(i + 1).bottom() > height() - 26)) {
            p.setPen(t.inkMuted);
            p.setFont(Theme::uiFont(12));
            p.drawText(r, Qt::AlignLeft | Qt::AlignVCenter, QStringLiteral("%1 iz daha, paneli yükseltin").arg(traces_.size() - i));
            break;
        }
        const Trace& tr = traces_[i];
        p.setPen(QPen(stale ? t.inkMuted : Theme::trace(i), 2, Theme::traceStyle(i)));
        p.drawLine(QPointF(r.left(), r.center().y()), QPointF(r.left() + 24, r.center().y()));
        p.setPen(t.ink);
        p.setFont(Theme::uiFont(12));
        const double room = r.width() - 30 - (cursors_ ? 3 * kCell : hovering() ? kCell : 0);
        p.drawText(QRectF(r.left() + 30, r.top(), room, r.height()), Qt::AlignVCenter | Qt::AlignLeft,
                   p.fontMetrics().elidedText(tr.name, Qt::ElideRight, int(room)));
        if (hovering() && !tr.values.isEmpty()) {
            p.setFont(Theme::digitFont(12));
            p.drawText(r, Qt::AlignRight | Qt::AlignVCenter, Units::formatReading(Measurement::valueAt(tr.axis, tr.values, axisAt(now_.x())), tr.unit));
        }
        if (!cursors_ || tr.values.isEmpty()) continue;
        const double x = Measurement::valueAt(tr.axis, tr.values, cursor_[0]), y = Measurement::valueAt(tr.axis, tr.values, cursor_[1]);
        p.setFont(Theme::digitFont(12));
        cells(p, r, Units::formatReading(x, tr.unit), Units::formatReading(y, tr.unit), Units::formatReading(y - x, tr.unit));
    }
    const QRectF foot(rowRect(0).left(), height() - 24, rowRect(0).width(), 18);
    if (stale) {
        p.setFont(Theme::uiFont(12, QFont::DemiBold));
        p.setPen(t.warning);
        p.drawText(foot, Qt::AlignLeft | Qt::AlignVCenter, QStringLiteral("Güncel değil"));
    } else if (cursors_) {
        auto s = [this](double v) { return Units::format(v, unit(), 4); };
        const QString a = s(shown(cursor_[0])), b = s(shown(cursor_[1]));
        p.setPen(t.ink);
        p.setFont(Theme::uiFont(12));
        p.drawText(foot, Qt::AlignLeft | Qt::AlignVCenter,
                   log_ ? QStringLiteral("A %1    B %2").arg(a, b)
                        : QStringLiteral("A %1    B %2    Δ %3").arg(a, b, s(cursor_[1] - cursor_[0])));
    } else {
        if (log_) drawBands(p);
        if (hovering()) {
            p.setPen(t.ink);
            p.setFont(Theme::uiFont(12));
            const QString name = session_->result().netlist.axisUnit == u"s" ? QStringLiteral("t") : log_ ? QStringLiteral("f") : session_->result().netlist.axisName;
            p.drawText(foot, Qt::AlignLeft | Qt::AlignVCenter, QStringLiteral("%1 = %2").arg(name, Units::format(shown(axisAt(now_.x())), unit(), 4)));
        }
    }
}

void PlotWidget::paintEvent(QPaintEvent*)
{
    const Theme& t = Theme::current();
    QPainter p(this);
    p.fillRect(rect(), t.field);
    if (!hasData()) {
        p.setPen(t.inkMuted);
        p.setFont(Theme::uiFont(13));
        p.drawText(rect(), Qt::AlignCenter, emptyText());
    } else {
        const QRectF a = plotArea();
        const bool stale = session_->state() != Session::Current;
        Range left = rangeOf(log_ ? QStringLiteral("dB") : QStringLiteral("V"));
        Range right = rangeOf(log_ ? QStringLiteral("°") : QStringLiteral("A"));
        if (!log_ && left.used && right.used) alignZeros(left, right);
        drawAxes(p, a, left, right);
        drawTraces(p, a, left, right, stale);
        for (int k = 0; cursors_ && k < 2; ++k) {
            const double x = xOf(cursor_[k]);
            if (x < a.left() - 0.5 || x > a.right() + 0.5) continue;
            p.setPen(QPen(t.selection, k == active_ ? 2 : 1, k ? Qt::DashLine : Qt::SolidLine));
            p.drawLine(QPointF(x, a.top()), QPointF(x, a.bottom()));
            const QRectF tag(x + 2, a.top() + 2, 16, 16);
            p.fillRect(tag, t.selection);
            p.setPen(t.field);
            p.setFont(Theme::uiFont(11, QFont::DemiBold));
            p.drawText(tag, Qt::AlignCenter, k ? QStringLiteral("B") : QStringLiteral("A"));
        }
        if (hovering()) {
            p.setPen(QPen(t.inkMuted, 1, Qt::DotLine));
            p.drawLine(QPointF(now_.x(), a.top()), QPointF(now_.x(), a.bottom()));
        }
        if (drag_ == Zoom) {
            QColor fill = t.selection;
            fill.setAlpha(36);
            p.fillRect(QRectF(QPointF(press_.x(), a.top()), QPointF(qBound(a.left(), now_.x(), a.right()), a.bottom())).normalized(), fill);
        }
        drawLegend(p, stale);
    }
    if (hasFocus()) {
        p.setBrush(Qt::NoBrush);
        p.setPen(t.selection);
        p.drawRect(rect().adjusted(0, 0, -1, -1));
    }
}

void PlotWidget::mousePressEvent(QMouseEvent* e)
{
    if (!hasData() || !plotArea().contains(e->position())) return;
    press_ = now_ = e->position();
    if (e->button() == Qt::MiddleButton) {
        drag_ = Pan;
        panFrom_ = from_;
        panTo_ = to_;
    } else if (e->button() == Qt::LeftButton) {
        grabbed_ = -1;
        for (int k = 0; cursors_ && k < 2; ++k)
            if (std::abs(xOf(cursor_[k]) - press_.x()) < 6) grabbed_ = k;
        drag_ = grabbed_ >= 0 ? Cursor : Zoom;
    }
}

void PlotWidget::mouseMoveEvent(QMouseEvent* e)
{
    now_ = e->position();
    inside_ = true;
    if (drag_ == Cursor) {
        moveCursor(grabbed_, axisAt(now_.x()));
    } else if (drag_ == Zoom) {
        update();
    } else if (drag_ == Pan) {
        const double span = panTo_ - panFrom_, d = (press_.x() - now_.x()) / plotArea().width() * span;
        from_ = qBound(axis_.first(), panFrom_ + d, axis_.last() - span);
        to_ = from_ + span;
        update();
    } else if (hasData()) {
        bool near = false;
        for (double c : cursor_) near = near || (cursors_ && std::abs(xOf(c) - now_.x()) < 6);
        setCursor(near ? Qt::SizeHorCursor : plotArea().contains(now_) ? Qt::CrossCursor : Qt::ArrowCursor);
        if (!cursors_) update();
    }
}

void PlotWidget::mouseReleaseEvent(QMouseEvent* e)
{
    if (drag_ == Zoom) {
        const double a = axisAt(press_.x()), b = axisAt(e->position().x());
        if (std::abs(e->position().x() - press_.x()) > 6) {
            const double full = axis_.last() - axis_.first();
            from_ = qMax(axis_.first(), qMin(a, b));
            to_ = qMax(qMin(axis_.last(), qMax(a, b)), from_ + full * 1e-4);
            zoomed_ = true;
        } else if (cursors_) {
            moveCursor(e->modifiers() & Qt::ControlModifier ? 1 : 0, a);
        }
    }
    drag_ = None;
    update();
}

void PlotWidget::mouseDoubleClickEvent(QMouseEvent*) { zoomAll(); }

void PlotWidget::wheelEvent(QWheelEvent* e)
{
    if (hasData() && plotArea().contains(e->position())) zoomBy(std::pow(1.0015, e->angleDelta().y()), axisAt(e->position().x()));
    e->accept();
}

void PlotWidget::keyPressEvent(QKeyEvent* e)
{
    const bool arrow = e->key() == Qt::Key_Left || e->key() == Qt::Key_Right;
    if (!cursors_ || !hasData() || !arrow) return QWidget::keyPressEvent(e);
    const int which = e->modifiers() & Qt::ControlModifier ? 1 : 0;
    const double step = (to_ - from_) / (e->modifiers() & Qt::ShiftModifier ? 20 : 200);
    moveCursor(which, cursor_[which] + (e->key() == Qt::Key_Left ? -step : step));
}

bool PlotWidget::hovering() const { return inside_ && !cursors_ && drag_ == None && plotArea().contains(now_); }

void PlotWidget::leaveEvent(QEvent*)
{
    inside_ = false;
    update();
}

void PlotWidget::contextMenuEvent(QContextMenuEvent* e)
{
    for (int i = 0; i < traces_.size(); ++i) {
        if (!rowRect(i).contains(e->pos())) continue;
        const Trace t = traces_[i];
        QMenu menu(this);
        if (t.kept) {
            menu.addAction(QStringLiteral("Saklanan eğrileri sil"), this, [this] { session_->clearKept(); });
            menu.exec(e->globalPos());
            return;
        }
        QAction* remove = menu.addAction(t.calculated ? QStringLiteral("Yük doğrusu Çözücü bölümünden kapatılır")
                                         : t.fromProbe ? QStringLiteral("Bu iz şemadaki proba bağlı") : QStringLiteral("%1 izini kaldır").arg(t.name));
        remove->setEnabled(!t.fromProbe && !t.calculated);
        connect(remove, &QAction::triggered, this, [this, t] { session_->toggleTrace(t.spec); });
        menu.exec(e->globalPos());
        return;
    }
}

QImage PlotWidget::image(Session* session, QSize size, double scale)
{
    const LightThemeScope light;
    PlotWidget w;
    w.setAttribute(Qt::WA_DontShowOnScreen);
    w.resize(size);
    w.show(session);
    if (!w.hasData()) return {};
    QImage out(size * scale, QImage::Format_RGB32);
    out.setDevicePixelRatio(scale);
    out.fill(Qt::white);
    w.render(&out);
    return out;
}

QByteArray PlotWidget::csv(const Session& session)
{
    const QVector<double>& axis = session.result().axis;
    const QVector<Trace> traces = session.traces();
    // Türkçe Excel noktalı virgül ayırıcı ve ondalık virgül bekler.
    auto number = [](double v) { return QString::number(v, 'g', 10).replace(u'.', u','); };
    const Netlist& n = session.result().netlist;
    QString out = QStringLiteral("%1 (%2)").arg(n.axisName, n.axisUnit);
    for (const Trace& t : traces)
        if (!t.values.isEmpty()) out += QStringLiteral(";%1 (%2)").arg(t.name, t.unit);
    out += QStringLiteral("\r\n");
    for (int i = 0; i < axis.size(); ++i) {
        out += number(axis[i]);
        for (const Trace& t : traces)
            if (!t.values.isEmpty()) out += u';' + (t.kept ? number(Measurement::valueAt(t.axis, t.values, axis[i])) : i < t.values.size() ? number(t.values[i]) : QString());
        out += QStringLiteral("\r\n");
    }
    return QByteArrayLiteral("\xEF\xBB\xBF") + out.toUtf8();
}
