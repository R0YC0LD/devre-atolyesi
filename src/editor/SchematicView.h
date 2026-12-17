// Şema tuvali. Çizilen her şey Session içindeki modelden üretilir; görünüm veri saklamaz.
#pragma once
#include "editor/Session.h"

#include <QFrame>
#include <QGraphicsScene>
#include <QGraphicsView>
#include <QLabel>
#include <optional>

class SchematicView : public QGraphicsView {
public:
    enum Tool { Select, DrawWire, Place, PickNet };

    explicit SchematicView(Session* session, QWidget* parent = nullptr);

    void rebuild();
    void setTool(Tool tool, const QString& libraryId = {});
    Tool tool() const { return tool_; }
    // Sonraki tıklamada seçilen neti bildirir.
    void pickNet(const QString& prompt, std::function<void(int net)> picked);

    const QSet<QString>& selection() const { return selection_; }
    void setSelection(const QSet<QString>& ids);
    void selectAll();
    void rotateSelected();
    void mirrorSelected();
    void deleteSelected();
    void duplicateSelected();
    void copySelected() const;
    void paste();

    void zoomBy(double factor);
    void zoomToFit();
    void resetZoom();
    double zoom() const { return transform().m11(); }
    void showFinding(const Finding& f);

    QRectF contentBounds() const;
    QSizeF exportSize() const { return contentBounds().adjusted(-70, -50, 70, 50).size(); }
    // Açık temayla, seçim işaretleri olmadan çizer. Sonrasında rebuild() çağrılmalıdır.
    void renderTo(QPainter& painter, const QRectF& target);

    static bool gridVisible, snapEnabled, showVoltages, showCurrents;

    std::function<void()> selectionChanged;
    std::function<void()> toolChanged;
    std::function<void(QPointF)> cursorMoved;
    std::function<void()> zoomChanged;
    std::function<void(const QString&)> message;
    std::function<void()> editRequested;
    std::function<void(const QString& action, int net)> netAction;
    std::function<void(const TraceSpec&)> traceToggled;
    bool wiring() const { return tool_ == DrawWire || !wire_.isEmpty(); }

protected:
    void drawBackground(QPainter* p, const QRectF& rect) override;
    void drawForeground(QPainter* p, const QRectF& rect) override;
    void mousePressEvent(QMouseEvent* e) override;
    void mouseMoveEvent(QMouseEvent* e) override;
    void mouseReleaseEvent(QMouseEvent* e) override;
    void mouseDoubleClickEvent(QMouseEvent* e) override;
    void wheelEvent(QWheelEvent* e) override;
    void keyPressEvent(QKeyEvent* e) override;
    void keyReleaseEvent(QKeyEvent* e) override;
    void contextMenuEvent(QContextMenuEvent* e) override;
    void dragEnterEvent(QDragEnterEvent* e) override;
    void dragMoveEvent(QDragMoveEvent* e) override;
    void dropEvent(QDropEvent* e) override;
    void resizeEvent(QResizeEvent* e) override;

private:
    Document selectedPart() const;
    void insertPart(const Document& part, QPoint shift, const QString& action);
    enum Drag { None, Pending, Moving, Band, Pan, MovingLabel, Wiring };

    void populate(const Document& doc, bool decorations);
    QString itemAt(QPointF scene, bool* isLabel = nullptr, bool* isReference = nullptr) const;
    QPoint snapped(QPointF scene) const;
    QVector<QPoint> wirePath(QPoint to) const;
    void wireClick(QPoint at);
    // İmlece yakın uç. Bulunamazsa boş döner.
    std::optional<PinRef> pinNear(QPointF scene, double pixels) const;
    QPoint wireTarget(QPointF scene) const;
    void updateCursor();
    void finishWire(const QVector<QPoint>& points);
    void placeAt(QPoint at);
    void cancelAction();
    void updateHint();
    void updateSceneRect();
    bool connectsAt(QPoint p) const;

    Session* session_;
    QGraphicsScene scene_;
    QSet<QString> selection_;
    Tool tool_ = Select;
    QString placing_;
    int placeRotation_ = 0;
    bool placeMirrored_ = false;
    QVector<QPoint> wire_;
    std::optional<PinRef> hoverPin_;
    bool menuBlocked_ = false;
    QPointF cursor_;
    bool cursorInside_ = false;
    QString prompt_;
    std::function<void(int)> picked_;

    Drag drag_ = None;
    QPointF dragStart_;
    QPoint panStart_;
    QPoint lastDelta_;
    Document preview_;
    QString dragLabel_;
    bool dragReference_ = false;
    QPoint labelOrigin_;
    bool spaceDown_ = false;
    int hoverNet_ = -1;

    QFrame* hint_ = nullptr;
    bool hintDismissed_ = false;
};
