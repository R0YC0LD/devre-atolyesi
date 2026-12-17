// Zaman, frekans ve tarama grafiği: V veya dB solda, A veya faz sağda.
#pragma once
#include "editor/Session.h"

#include <QImage>
#include <QWidget>
#include <cmath>

class PlotWidget : public QWidget {
public:
    explicit PlotWidget(QWidget* parent = nullptr);

    void show(Session* session);
    void refresh();
    void zoomAll();
    void zoomBy(double factor, double center);
    void setCursorsVisible(bool on);
    bool cursorsVisible() const { return cursors_; }
    bool hasData() const;

    static QByteArray csv(const Session& session);
    // Rapor ve pano için açık temalı görüntü. Grafik yoksa boş döner.
    static QImage image(Session* session, QSize size, double scale);

    QSize sizeHint() const override { return {700, 190}; }

protected:
    void paintEvent(QPaintEvent*) override;
    void mousePressEvent(QMouseEvent* e) override;
    void mouseMoveEvent(QMouseEvent* e) override;
    void mouseReleaseEvent(QMouseEvent* e) override;
    void mouseDoubleClickEvent(QMouseEvent* e) override;
    void wheelEvent(QWheelEvent* e) override;
    void keyPressEvent(QKeyEvent* e) override;
    void contextMenuEvent(QContextMenuEvent* e) override;
    void leaveEvent(QEvent* e) override;

private:
    struct Range {
        double low = 0.0;
        double high = 1.0;
        bool used = false;
    };
    QRectF plotArea() const;
    QRectF rowRect(int trace) const;
    Range rangeOf(const QString& unit) const;
    static void alignZeros(Range& a, Range& b);
    bool hovering() const;
    double axisAt(double x) const;
    double xOf(double t) const;
    void moveCursor(int which, double t);
    // Frekans analizinde axis_, imleçler ve yakınlaştırma log10(f) ile tutulur.
    double shown(double x) const { return log_ ? std::pow(10.0, x) : x; }
    QString unit() const { return session_->result().netlist.axisUnit; }
    void syncReadPoint();
    QString emptyText() const;
    void drawLogTicks(QPainter& p, const QRectF& a) const;
    void drawBands(QPainter& p) const;
    void drawAxes(QPainter& p, const QRectF& a, const Range& left, const Range& right) const;
    void drawTraces(QPainter& p, const QRectF& a, const Range& left, const Range& right, bool stale) const;
    void drawLegend(QPainter& p, bool stale) const;

    Session* session_ = nullptr;
    QVector<Trace> traces_;
    QVector<double> axis_;
    double from_ = 0.0, to_ = 1.0;
    QString axisKey_;
    bool log_ = false;
    bool zoomed_ = false;
    bool cursors_ = false;
    bool inside_ = false;
    double cursor_[2] = {0.0, 0.0};
    int active_ = 0;
    int grabbed_ = -1;
    enum Drag { None, Cursor, Zoom, Pan } drag_ = None;
    QPointF press_, now_;
    double panFrom_ = 0.0, panTo_ = 0.0;
};
