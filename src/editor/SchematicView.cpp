#include "editor/SchematicView.h"
#include "domain/Router.h"
#include "domain/WireOps.h"
#include "editor/SceneItems.h"
#include "editor/SymbolPainter.h"
#include "library/Library.h"
#include "persist/ProjectFile.h"
#include "ui/Metin.h"
#include "ui/Theme.h"

#include <QClipboard>
#include <QApplication>
#include <QGraphicsItem>
#include <QHBoxLayout>
#include <QMenu>
#include <QMimeData>
#include <QMouseEvent>
#include <QScrollBar>
#include <QToolButton>
#include <cmath>

bool SchematicView::gridVisible = true;
bool SchematicView::snapEnabled = true;
bool SchematicView::showVoltages = true;
bool SchematicView::showCurrents = false;

namespace {

constexpr char kMime[] = "application/x-devreatolyesi";

const QRect kSheet(0, 0, 80 * kGrid, 50 * kGrid);
const QString kPartMime = QStringLiteral("application/x-devre-parca");
constexpr double kMinZoom = 0.25, kMaxZoom = 4.0;

QRect sheetFor(const QRectF& content)
{
    QRect r = kSheet;
    const int step = 10 * kGrid;
    const QRectF c = content.adjusted(-3 * kGrid, -5 * kGrid, 3 * kGrid, 3 * kGrid);
    while (c.left() < r.left()) r.setLeft(r.left() - step);
    while (c.top() < r.top()) r.setTop(r.top() - step);
    while (c.right() > r.right()) r.setRight(r.right() + step);
    while (c.bottom() > r.bottom()) r.setBottom(r.bottom() + step);
    return r;
}

}

SchematicView::SchematicView(Session* session, QWidget* parent) : QGraphicsView(parent), session_(session)
{
    setScene(&scene_);
    scene_.setItemIndexMethod(QGraphicsScene::NoIndex);
    setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);
    setViewportUpdateMode(FullViewportUpdate);
    setFrameShape(NoFrame);
    setMouseTracking(true);
    viewport()->setMouseTracking(true);
    setAcceptDrops(true);
    setFocusPolicy(Qt::StrongFocus);
    setTransformationAnchor(NoAnchor);
    setAccessibleName(QStringLiteral("Şema tuvali"));

    hint_ = new QFrame(this);
    hint_->setObjectName(QStringLiteral("ipucu"));
    auto* row = new QHBoxLayout(hint_);
    row->setContentsMargins(16, 12, 8, 12);
    auto* text = new QLabel(QStringLiteral("Soldan bir bileşen seçip tuvale yerleştirin.\nBağlamak için bir uçtan diğerine sürükleyin."), hint_);
    auto* close = new QToolButton(hint_);
    close->setText(QStringLiteral("Kapat"));
    row->addWidget(text);
    row->addSpacing(16);
    row->addWidget(close);
    connect(close, &QToolButton::clicked, this, [this] {
        hintDismissed_ = true;
        updateHint();
    });
    rebuild();
}

void SchematicView::rebuild()
{
    QSet<QString> alive;
    for (const Component& c : session_->doc().components) alive.insert(c.id);
    for (const Wire& w : session_->doc().wires) alive.insert(w.id);
    const int before = int(selection_.size());
    selection_.intersect(alive);
    populate(drag_ == Moving || drag_ == MovingLabel ? preview_ : session_->doc(), true);
    updateSceneRect();
    updateHint();
    if (before != selection_.size() && selectionChanged) selectionChanged();
}

void SchematicView::populate(const Document& doc, bool decorations)
{
    SceneItems::Options o;
    o.decorations = decorations;
    o.voltages = showVoltages;
    o.currents = showCurrents;
    o.highlightNet = decorations ? hoverNet_ : -1;
    SceneItems::populate(scene_, *session_, doc, decorations ? selection_ : QSet<QString>(), o);
    viewport()->update();
}

void SchematicView::updateSceneRect()
{
    const QRect sheet = sheetFor(contentBounds());
    const QRectF r = QRectF(sheet).adjusted(-400, -400, 400, 400);
    if (r != sceneRect()) setSceneRect(r);
}

void SchematicView::updateHint()
{
    const bool show = !hintDismissed_ && tool_ == Select && session_->doc().components.isEmpty() && session_->doc().wires.isEmpty();
    hint_->setVisible(show);
    if (!show) return;
    const Theme& t = Theme::current();
    hint_->setStyleSheet(QStringLiteral("QFrame#ipucu { background: %1; border: 1px solid %2; }").arg(t.field.name(), t.border.name()));
    hint_->adjustSize();
    hint_->move((width() - hint_->width()) / 2, (height() - hint_->height()) / 2);
}

QRectF SchematicView::contentBounds() const
{
    QRectF r;
    for (const Component& c : session_->doc().components) r |= SymbolPainter::sceneBounds(c);
    for (const Wire& w : session_->doc().wires)
        for (const QPoint& p : w.points) r |= QRectF(p.x() - 1, p.y() - 1, 2, 2);
    return r;
}

void SchematicView::setTool(Tool tool, const QString& libraryId)
{
    tool_ = tool;
    placing_ = tool == Place ? libraryId : QString();
    placeRotation_ = 0;
    placeMirrored_ = false;
    wire_.clear();
    if (tool != PickNet) {
        picked_ = nullptr;
        prompt_.clear();
    }
    if (tool == Place && message) message(QStringLiteral("Yerleştirmek için tıklayın. R döndürür, Esc bitirir."));
    if (tool == DrawWire && message) message(QStringLiteral("Başlangıç noktasını tıklayın. Köşe için boş yere tıklayın, uç veya tel üzerinde biter."));
    hoverPin_.reset();
    updateCursor();
    hoverNet_ = -1;
    updateHint();
    viewport()->update();
    if (toolChanged) toolChanged();
}

void SchematicView::pickNet(const QString& prompt, std::function<void(int)> picked)
{
    setTool(PickNet);
    prompt_ = prompt;
    picked_ = std::move(picked);
    if (message) message(prompt);
    setFocus();
}

void SchematicView::cancelAction()
{
    if (drag_ == Moving || drag_ == MovingLabel || drag_ == Band) {
        drag_ = None;
        rebuild();
        return;
    }
    if (!wire_.isEmpty()) {
        drag_ = None;
        wire_.clear();
        updateCursor();
        if (message && tool_ == Select) message({});
        viewport()->update();
        return;
    }
    if (tool_ != Select) {
        setTool(Select);
        if (message) message({});
        return;
    }
    setSelection({});
}

void SchematicView::setSelection(const QSet<QString>& ids)
{
    selection_ = ids;
    rebuild();
    if (selectionChanged) selectionChanged();
}

void SchematicView::selectAll()
{
    QSet<QString> ids;
    for (const Component& c : session_->doc().components) ids.insert(c.id);
    for (const Wire& w : session_->doc().wires) ids.insert(w.id);
    setSelection(ids);
}

void SchematicView::rotateSelected()
{
    if (tool_ == Place) {
        placeRotation_ = (placeRotation_ + 1) % 4;
        viewport()->update();
        return;
    }
    if (selection_.isEmpty()) return;
    Document next = session_->doc();
    WireOps::rotateSelection(next, selection_);
    session_->commit(QStringLiteral("Döndür"), next);
}

void SchematicView::mirrorSelected()
{
    if (tool_ == Place) {
        placeMirrored_ = !placeMirrored_;
        viewport()->update();
        return;
    }
    if (selection_.isEmpty()) return;
    Document next = session_->doc();
    WireOps::mirrorSelection(next, selection_);
    session_->commit(QStringLiteral("Aynala"), next);
}

void SchematicView::deleteSelected()
{
    if (selection_.isEmpty()) return;
    Document next = session_->doc();
    WireOps::removeSelection(next, selection_);
    session_->commit(QStringLiteral("Sil"), next);
}

Document SchematicView::selectedPart() const
{
    Document part;
    const Document& doc = session_->doc();
    for (const Component& c : doc.components)
        if (selection_.contains(c.id)) part.components << c;
    for (const Wire& w : doc.wires)
        if (selection_.contains(w.id)) part.wires << w;
    for (const UserModel& m : doc.userModels)
        for (const Component& c : part.components)
            if (c.text(QStringLiteral("model")) == m.name) {
                part.userModels << m;
                break;
            }
    part.idCounter = doc.idCounter;
    return part;
}

void SchematicView::insertPart(const Document& part, QPoint shift, const QString& action)
{
    Document next = session_->doc();
    QSet<QString> created;
    for (Component c : part.components) {
        c.id = next.nextId(QLatin1Char('c'));
        c.pos += shift;
        bool taken = c.refdes.isEmpty();
        for (const Component& other : next.components) taken = taken || other.refdes.compare(c.refdes, Qt::CaseInsensitive) == 0;
        if (const PartDef* def = Library::part(c.libraryId); def && taken) c.refdes = next.nextRefdes(def->prefix);
        next.components << c;
        created.insert(c.id);
    }
    for (const Wire& w : part.wires) {
        Wire copy{next.nextId(QLatin1Char('w')), w.points};
        for (QPoint& p : copy.points) p += shift;
        next.wires << copy;
        created.insert(copy.id);
    }
    for (const UserModel& m : part.userModels)
        if (!Library::findModel(next, m.name)) next.userModels << m;
    WireOps::normalize(next);
    session_->commit(action, next);
    setSelection(created);
}

void SchematicView::duplicateSelected()
{
    if (!selection_.isEmpty()) insertPart(selectedPart(), QPoint(4 * kGrid, 4 * kGrid), QStringLiteral("Çoğalt"));
}

void SchematicView::copySelected() const
{
    if (selection_.isEmpty()) return;
    auto* data = new QMimeData;
    data->setData(QLatin1String(kMime), ProjectFile::serialize(selectedPart()));
    QApplication::clipboard()->setMimeData(data);
}

void SchematicView::paste()
{
    const QMimeData* data = QApplication::clipboard()->mimeData();
    if (!data || !data->hasFormat(QLatin1String(kMime))) {
        if (message) message(QStringLiteral("Panoda devre parçası yok. Önce elemanları seçip Ctrl+C ile kopyalayın."));
        return;
    }
    QString error;
    QStringList warnings;
    const auto part = ProjectFile::deserialize(data->data(QLatin1String(kMime)), &error, &warnings);
    if (!part) return;
    QPoint shift;
    auto covered = [&] {
        for (const Component& c : part->components)
            for (const Component& other : session_->doc().components)
                if (other.pos == c.pos + shift) return true;
        return false;
    };
    while (covered()) shift += QPoint(4 * kGrid, 4 * kGrid);
    insertPart(*part, shift, QStringLiteral("Yapıştır"));
}

void SchematicView::zoomBy(double factor)
{
    const QPointF center = mapToScene(viewport()->rect().center());
    const double z = qBound(kMinZoom, zoom() * factor, kMaxZoom);
    setTransform(QTransform::fromScale(z, z));
    centerOn(center);
    if (zoomChanged) zoomChanged();
}

void SchematicView::resetZoom()
{
    zoomBy(1.0 / zoom());
}

void SchematicView::zoomToFit()
{
    QRectF content = contentBounds();
    for (const QGraphicsItem* i : scene_.items())
        if (const int role = i->data(SceneItems::RoleKey).toInt(); role == SceneItems::ReferenceRole || role == SceneItems::ValueRole) content |= i->sceneBoundingRect();
    const QRectF r = content.isEmpty() ? QRectF(kSheet) : content.adjusted(-40, -40, 40, 40);
    const double z = content.isEmpty() ? 1.0 : qBound(kMinZoom, qMin(viewport()->width() / r.width(), viewport()->height() / r.height()), 1.6);
    setTransform(QTransform::fromScale(z, z));
    centerOn(r.center());
    if (zoomChanged) zoomChanged();
}

void SchematicView::showFinding(const Finding& f)
{
    if (!f.hasPosition) return;
    centerOn(f.position);
    setSelection(f.componentId.isEmpty() ? QSet<QString>() : QSet<QString>{f.componentId});
    setFocus();
}

void SchematicView::renderTo(QPainter& painter, const QRectF& target)
{
    const LightThemeScope light;
    populate(session_->doc(), false);
    QRectF source = scene_.itemsBoundingRect().adjusted(-12, -12, 12, 12);
    scene_.render(&painter, target.isEmpty() ? QRectF(QPointF(), source.size()) : target, source, Qt::KeepAspectRatio);
}

QPoint SchematicView::snapped(QPointF p) const { return WireOps::snap(p); }

void SchematicView::updateCursor()
{
    viewport()->setCursor(spaceDown_ ? Qt::OpenHandCursor : tool_ == Select && wire_.isEmpty() && !hoverPin_ ? Qt::ArrowCursor : Qt::CrossCursor);
}

std::optional<PinRef> SchematicView::pinNear(QPointF at, double pixels) const
{
    std::optional<PinRef> found;
    double best = std::pow(qMin(pixels / zoom(), 0.9 * kGrid), 2);
    for (const Component& c : session_->doc().components) {
        const PartDef* def = Library::part(c.libraryId);
        if (!def || std::abs(c.pos.x() - at.x()) > 100 || std::abs(c.pos.y() - at.y()) > 100) continue;
        for (int i = 0; i < def->pins.size(); ++i) {
            const QPointF d = QPointF(c.toScene(def->pins[i].pos)) - at;
            const double distance = QPointF::dotProduct(d, d);
            if (distance > best) continue;
            best = distance;
            found = PinRef{c.id, i};
        }
    }
    return found;
}

QPoint SchematicView::wireTarget(QPointF at) const
{
    const Document& doc = session_->doc();
    auto position = [&](const PinRef& p) {
        const Component* c = doc.find(p.componentId);
        return c->toScene(Library::part(c->libraryId)->pins[p.pin].pos);
    };
    // Telin başladığı uçta dururken aynı elemanın öbür ucu önerilmez.
    if (!wire_.isEmpty() && std::hypot(wire_.first().x() - at.x(), wire_.first().y() - at.y()) <= 14) return snapped(at);
    if (const auto pin = pinNear(at, 14)) return position(*pin);
    if (connectsAt(snapped(at))) return snapped(at);
    // Elemanın gövdesine tıklanınca en yakın boş ucuna bağlanır.
    const Component* c = doc.find(itemAt(at));
    const PartDef* def = c ? Library::part(c->libraryId) : nullptr;
    if (!def || !SymbolPainter::sceneBounds(*c).contains(at)) return snapped(at);
    QPoint nearest = snapped(at);
    double best = 1e9;
    for (int i = 0; i < def->pins.size(); ++i) {
        const QPoint p = position({c->id, i});
        if (!wire_.isEmpty() && p == wire_.first()) continue;
        const int net = session_->netlist().nets.netOf(c->id, i);
        const bool taken = net >= 0 && session_->netlist().nets.nets[net].pins.size() > 1;
        const double distance = std::hypot(p.x() - at.x(), p.y() - at.y()) + (taken ? 1000 : 0);
        if (distance >= best) continue;
        best = distance;
        nearest = p;
    }
    return nearest;
}

bool SchematicView::connectsAt(QPoint p) const
{
    if (WireOps::allPins(session_->doc()).contains(p)) return true;
    return session_->netlist().nets.at(session_->doc(), p) >= 0;
}

QString SchematicView::itemAt(QPointF at, bool* isLabel, bool* isReference) const
{
    const double slack = 3.0 / zoom();
    const auto hits = scene_.items(QRectF(at - QPointF(slack, slack), QSizeF(2 * slack, 2 * slack)), Qt::IntersectsItemShape,
                                   Qt::DescendingOrder);
    QString wire;
    for (QGraphicsItem* item : hits) {
        const int role = item->data(SceneItems::RoleKey).toInt();
        const QString id = item->data(SceneItems::IdKey).toString();
        if (role == SceneItems::ReferenceRole || role == SceneItems::ValueRole) {
            if (isLabel) *isLabel = true;
            if (isReference) *isReference = role == SceneItems::ReferenceRole;
            return id;
        }
        if (role == SceneItems::ComponentRole) return id;
        if (role == SceneItems::WireRole && wire.isEmpty()) wire = id;
    }
    return wire;
}

QVector<QPoint> SchematicView::wirePath(QPoint to) const
{
    if (wire_.isEmpty()) return {};
    const QPoint from = wire_.last();
    if (from == to) return wire_;
    QVector<QPoint> path = wire_;
    if (wire_.size() == 1) {
        const QVector<QPoint> routed = Router::route(session_->doc(), from, to);
        if (!routed.isEmpty()) return routed;
    }
    if (from.x() != to.x() && from.y() != to.y()) {
        bool horizontalFirst = std::abs(to.x() - from.x()) >= std::abs(to.y() - from.y());
        if (wire_.size() >= 2) horizontalFirst = wire_[wire_.size() - 2].x() == from.x();
        path << (horizontalFirst ? QPoint(to.x(), from.y()) : QPoint(from.x(), to.y()));
    }
    path << to;
    return path;
}

void SchematicView::wireClick(QPoint at)
{
    if (wire_.isEmpty()) {
        wire_ << at;
        viewport()->update();
        return;
    }
    if (at == wire_.last()) return;
    const QVector<QPoint> path = wirePath(at);
    if (connectsAt(at)) finishWire(path);
    else wire_ = path;
    viewport()->update();
}

void SchematicView::finishWire(const QVector<QPoint>& points)
{
    wire_.clear();
    updateCursor();
    if (points.size() < 2) return;
    Document next = session_->doc();
    next.wires << Wire{next.nextId(QLatin1Char('w')), points};
    WireOps::normalize(next);
    session_->commit(QStringLiteral("Tel çek"), next);
}

void SchematicView::placeAt(QPoint at)
{
    Document next = session_->doc();
    Component c = Library::create(next, placing_, at);
    c.rotation = placeRotation_;
    c.mirrored = placeMirrored_;
    next.components << c;
    WireOps::normalize(next);
    session_->commit(QStringLiteral("Bileşen ekle"), next);
    setSelection({c.id});
}

void SchematicView::mousePressEvent(QMouseEvent* e)
{
    setFocus();
    const QPointF at = mapToScene(e->pos());
    if (e->button() == Qt::MiddleButton || (e->button() == Qt::LeftButton && spaceDown_)) {
        drag_ = Pan;
        panStart_ = e->pos();
        viewport()->setCursor(Qt::ClosedHandCursor);
        return;
    }
    if (e->button() == Qt::RightButton) {
        menuBlocked_ = tool_ != Select || !wire_.isEmpty();
        if (menuBlocked_) cancelAction();
        return;
    }
    if (e->button() != Qt::LeftButton) return;

    if (wiring()) return wireClick(wireTarget(at));
    if (tool_ == Place) return placeAt(snapped(at));
    if (tool_ == PickNet) {
        const int net = session_->netlist().nets.at(session_->doc(), snapped(at));
        if (net < 0 || session_->netlist().nets.nets[net].pins.isEmpty()) {
            if (message) message(QStringLiteral("Burada bağlı bir net yok. ") + prompt_);
            return;
        }
        const auto done = picked_;
        setTool(Select);
        if (message) message({});
        if (done) done(net);
        return;
    }

    if (!(e->modifiers() & Qt::ControlModifier))
        if (const auto pin = pinNear(at, 8)) {
            const Component* c = session_->doc().find(pin->componentId);
            wire_ = {c->toScene(Library::part(c->libraryId)->pins[pin->pin].pos)};
            drag_ = Wiring;
            panStart_ = e->pos();
            if (message) message(QStringLiteral("Bağlanacak uca sürükleyin veya tıklayın. Boş yere tıklamak köşe ekler, Esc vazgeçer."));
            updateCursor();
            viewport()->update();
            return;
        }

    bool label = false, reference = false;
    const QString id = itemAt(at, &label, &reference);
    dragStart_ = at;
    lastDelta_ = {};
    if (id.isEmpty()) {
        if (!(e->modifiers() & Qt::ControlModifier)) setSelection({});
        drag_ = Band;
        return;
    }
    if (e->modifiers() & Qt::ControlModifier) {
        QSet<QString> next = selection_;
        if (!next.remove(id)) next.insert(id);
        setSelection(next);
        return;
    }
    if (!selection_.contains(id)) setSelection({id});
    const Component* c = session_->doc().find(id);
    dragLabel_ = label && c && c->libraryId != u"netlabel" && c->libraryId != u"note" ? id : QString();
    dragReference_ = reference;
    if (!dragLabel_.isEmpty())
        for (QGraphicsItem* item : scene_.items())
            if (item->data(SceneItems::IdKey) == id && item->data(SceneItems::RoleKey).toInt() == (reference ? SceneItems::ReferenceRole : SceneItems::ValueRole))
                labelOrigin_ = (item->boundingRect().adjusted(5, 2, -5, -2).topLeft() - QPointF(c->pos)).toPoint();
    drag_ = Pending;
}

void SchematicView::mouseMoveEvent(QMouseEvent* e)
{
    const QPointF at = mapToScene(e->pos());
    cursor_ = at;
    cursorInside_ = true;
    if (cursorMoved) cursorMoved(at);

    if (drag_ == Pan) {
        const QPoint d = e->pos() - panStart_;
        panStart_ = e->pos();
        horizontalScrollBar()->setValue(horizontalScrollBar()->value() - d.x());
        verticalScrollBar()->setValue(verticalScrollBar()->value() - d.y());
        return;
    }
    if (drag_ == Pending && (mapFromScene(dragStart_) - e->pos()).manhattanLength() >= QApplication::startDragDistance() / 2) {
        drag_ = dragLabel_.isEmpty() ? Moving : MovingLabel;
        preview_ = session_->doc();
    }
    if (drag_ == Moving) {
        const QPoint delta = WireOps::snap(at - dragStart_);
        if (delta == lastDelta_) return;
        lastDelta_ = delta;
        preview_ = session_->doc();
        if (!delta.isNull()) WireOps::moveSelection(preview_, selection_, delta);
        populate(preview_, true);
        return;
    }
    if (drag_ == MovingLabel) {
        preview_ = session_->doc();
        Component* c = preview_.find(dragLabel_);
        QPoint offset = labelOrigin_ + (at - dragStart_).toPoint();
        if (snapEnabled) offset = QPoint(qRound(offset.x() * 2.0 / kGrid), qRound(offset.y() * 2.0 / kGrid)) * kGrid / 2;
        (dragReference_ ? c->refOffset : c->valueOffset) = offset;
        (dragReference_ ? c->refMoved : c->valueMoved) = true;
        populate(preview_, true);
        return;
    }
    if (tool_ == Select && wire_.isEmpty() && drag_ == None) {
        const auto pin = pinNear(at, 8);
        const bool same = pin.has_value() == hoverPin_.has_value() && (!pin || (pin->componentId == hoverPin_->componentId && pin->pin == hoverPin_->pin));
        if (!same) {
            hoverPin_ = pin;
            updateCursor();
            if (pin && message) {
                const Component* c = session_->doc().find(pin->componentId);
                const PartDef* def = Library::part(c->libraryId);
                message(QStringLiteral("%1, %2 ucu. Kablo çekmek için sürükleyin veya tıklayın.").arg(c->refdes.isEmpty() ? def->name : c->refdes, def->pins[pin->pin].name));
            }
        }
    }
    if (tool_ != Place) {
        const int net = drag_ == None ? session_->netlist().nets.at(session_->doc(), snapped(at)) : -1;
        const bool near = tool_ != Select || !itemAt(at).isEmpty();
        const int hover = near ? net : -1;
        if (hover != hoverNet_) {
            hoverNet_ = hover;
            SceneItems::highlight(scene_, session_->netlist().nets, hover);
            if (message && tool_ == Select && !hoverPin_ && wire_.isEmpty())
                message(hover >= 0 ? QStringLiteral("Net: ") + session_->netlist().nets.nets[hover].name : QString());
        }
    }
    viewport()->update();
}

void SchematicView::mouseReleaseEvent(QMouseEvent* e)
{
    const Drag was = drag_;
    drag_ = None;
    if (was == Pan) {
        updateCursor();
    } else if (was == Wiring) {
        const QPoint target = wireTarget(mapToScene(e->pos()));
        if ((panStart_ - e->pos()).manhattanLength() >= QApplication::startDragDistance() && !wire_.isEmpty() && target != wire_.last()) wireClick(target);
    } else if (was == Moving) {
        if (lastDelta_.isNull()) rebuild();
        else session_->commit(QStringLiteral("Taşı"), preview_);
    } else if (was == MovingLabel) {
        session_->commit(QStringLiteral("Etiketi taşı"), preview_);
    } else if (was == Band) {
        const QRectF band = QRectF(dragStart_, mapToScene(e->pos())).normalized();
        if (band.width() > 4 || band.height() > 4) {
            QSet<QString> ids = e->modifiers() & Qt::ControlModifier ? selection_ : QSet<QString>();
            for (const Component& c : session_->doc().components)
                if (band.contains(SymbolPainter::sceneBounds(c).center())) ids.insert(c.id);
            for (const Wire& w : session_->doc().wires) {
                bool inside = true;
                for (const QPoint& p : w.points) inside = inside && band.contains(p);
                if (inside) ids.insert(w.id);
            }
            setSelection(ids);
        }
        viewport()->update();
    }
}

void SchematicView::mouseDoubleClickEvent(QMouseEvent* e)
{
    if (e->button() != Qt::LeftButton) return;
    const QPointF at = mapToScene(e->pos());
    if (wiring()) {
        if (!wire_.isEmpty()) finishWire(wirePath(wireTarget(at)));
        viewport()->update();
        return;
    }
    if (tool_ != Select) return mousePressEvent(e);
    const QString id = itemAt(at);
    if (id.isEmpty()) return;
    if (session_->doc().find(id)) {
        setSelection({id});
        if (editRequested) editRequested();
    } else if (netAction) {
        netAction(QStringLiteral("iz"), session_->netlist().nets.byWire.value(id, -1));
    }
}

void SchematicView::wheelEvent(QWheelEvent* e)
{
    if (e->angleDelta().y() == 0) return QGraphicsView::wheelEvent(e);
    const QPointF under = mapToScene(e->position().toPoint());
    const double z = qBound(kMinZoom, zoom() * std::pow(1.0015, e->angleDelta().y()), kMaxZoom);
    setTransform(QTransform::fromScale(z, z));
    const QPointF moved = mapFromScene(under) - e->position();
    horizontalScrollBar()->setValue(horizontalScrollBar()->value() + int(std::lround(moved.x())));
    verticalScrollBar()->setValue(verticalScrollBar()->value() + int(std::lround(moved.y())));
    if (zoomChanged) zoomChanged();
    e->accept();
}

void SchematicView::keyPressEvent(QKeyEvent* e)
{
    if (e->key() == Qt::Key_Escape) return cancelAction();
    if (e->key() == Qt::Key_Space && !e->isAutoRepeat()) {
        spaceDown_ = true;
        viewport()->setCursor(Qt::OpenHandCursor);
        return;
    }
    if (e->key() == Qt::Key_Backspace && !wire_.isEmpty()) {
        wire_.removeLast();
        updateCursor();
        viewport()->update();
        return;
    }
    if ((e->key() == Qt::Key_Return || e->key() == Qt::Key_Enter) && !wire_.isEmpty()) return finishWire(wirePath(wireTarget(cursor_)));

    QPoint step;
    switch (e->key()) {
    case Qt::Key_Left: step = {-kGrid, 0}; break;
    case Qt::Key_Right: step = {kGrid, 0}; break;
    case Qt::Key_Up: step = {0, -kGrid}; break;
    case Qt::Key_Down: step = {0, kGrid}; break;
    default: break;
    }
    if (!step.isNull() && !selection_.isEmpty()) {
        Document next = session_->doc();
        WireOps::moveSelection(next, selection_, step);
        session_->commit(QStringLiteral("Taşı"), next);
        return;
    }
    QGraphicsView::keyPressEvent(e);
}

void SchematicView::keyReleaseEvent(QKeyEvent* e)
{
    if (e->key() == Qt::Key_Space && !e->isAutoRepeat()) {
        spaceDown_ = false;
        if (drag_ != Pan) updateCursor();
        return;
    }
    QGraphicsView::keyReleaseEvent(e);
}

void SchematicView::contextMenuEvent(QContextMenuEvent* e)
{
    if (menuBlocked_ || tool_ != Select) {
        menuBlocked_ = false;
        return;
    }
    const QPointF at = mapToScene(e->pos());
    const QPoint grid = snapped(at);
    const QString id = itemAt(at);
    if (!id.isEmpty() && !selection_.contains(id)) setSelection({id});
    QMenu menu(this);
    if (session_->doc().find(id)) menu.addAction(QStringLiteral("Özellikler"), this, [this] { if (editRequested) editRequested(); });
    if (!selection_.isEmpty()) {
        menu.addAction(QStringLiteral("Döndür"), this, [this] { rotateSelected(); });
        menu.addAction(QStringLiteral("Aynala"), this, [this] { mirrorSelected(); });
        menu.addAction(QStringLiteral("Çoğalt"), this, [this] { duplicateSelected(); });
        menu.addAction(QStringLiteral("Sil"), this, [this] { deleteSelected(); });
    }
    const auto currents = session_->netlist().currents.value(id);
    if (!currents.isEmpty() && traceToggled) {
        menu.addSeparator();
        for (int i = 0; i < currents.size(); ++i)
            menu.addAction(QStringLiteral("%1 akımını grafiğe ekle veya kaldır").arg(currents[i].label), this,
                           [this, id, i] { traceToggled({TraceSpec::Current, id, i}); });
    }
    if (WireOps::isPlainCrossing(session_->doc(), grid))
        menu.addAction(QStringLiteral("Kesişen telleri burada bağla"), this, [this, grid] {
            Document next = session_->doc();
            WireOps::normalize(next, {grid});
            session_->commit(QStringLiteral("Telleri bağla"), next);
        });
    int net = session_->netlist().nets.at(session_->doc(), grid);
    if (net < 0 && session_->doc().findWire(id)) net = session_->netlist().nets.byWire.value(id, -1);
    if (net >= 0 && !session_->netlist().nets.nets[net].pins.isEmpty() && netAction) {
        menu.addSeparator();
        const QString name = session_->netlist().nets.nets[net].name;
        menu.addAction(QStringLiteral("%1 gerilimini grafiğe ekle veya kaldır").arg(name), this, [this, net] { netAction(QStringLiteral("iz"), net); });
        menu.addAction(QStringLiteral("Multimetre + ucunu %1 netine bağla").arg(name), this, [this, net] { netAction(QStringLiteral("arti"), net); });
        menu.addAction(QStringLiteral("Multimetre − ucunu %1 netine bağla").arg(name), this, [this, net] { netAction(QStringLiteral("eksi"), net); });
    }
    if (!menu.isEmpty()) menu.exec(e->globalPos());
}

void SchematicView::dragEnterEvent(QDragEnterEvent* e)
{
    if (e->mimeData()->hasFormat(kPartMime)) e->acceptProposedAction();
    else e->ignore();
}

void SchematicView::dragMoveEvent(QDragMoveEvent* e) { e->acceptProposedAction(); }

void SchematicView::dropEvent(QDropEvent* e)
{
    setTool(Place, QString::fromUtf8(e->mimeData()->data(kPartMime)));
    placeAt(snapped(mapToScene(e->position().toPoint())));
    setTool(Select);
    e->acceptProposedAction();
    setFocus();
}

void SchematicView::resizeEvent(QResizeEvent* e)
{
    QGraphicsView::resizeEvent(e);
    updateHint();
}

void SchematicView::drawBackground(QPainter* p, const QRectF& rect)
{
    const Theme& t = Theme::current();
    p->fillRect(rect, t.canvas);
    p->setRenderHint(QPainter::Antialiasing, false);
    if (gridVisible) {
        const int major = 5 * kGrid;
        auto lines = [&](int step, const QColor& color) {
            QVector<QLineF> l;
            for (int x = int(std::floor(rect.left() / step)) * step; x <= rect.right(); x += step) l << QLineF(x, rect.top(), x, rect.bottom());
            for (int y = int(std::floor(rect.top() / step)) * step; y <= rect.bottom(); y += step) l << QLineF(rect.left(), y, rect.right(), y);
            QPen pen(color);
            pen.setCosmetic(true);
            p->setPen(pen);
            p->drawLines(l);
        };
        if (zoom() >= 0.6) lines(kGrid, t.gridFine);
        lines(major, zoom() >= 0.6 ? t.gridMajor : t.gridFine);
    }
    const QRect sheet = sheetFor(contentBounds());
    QPen frame(t.frame, 1.5);
    frame.setCosmetic(true);
    p->setPen(frame);
    p->drawRect(sheet);
    p->setRenderHint(QPainter::Antialiasing, true);

    p->setPen(t.inkMuted);
    p->setFont(Theme::uiFont(11));
    const QString analysis = Metin::analiz(session_->doc().analysis.type);
    const QRectF head(sheet.left() + 12, sheet.top() + 8, sheet.width() - 24, 18);
    p->drawText(head, Qt::AlignLeft | Qt::AlignVCenter, QStringLiteral("Şema 1 · ") + session_->displayName());
    p->drawText(head, Qt::AlignRight | Qt::AlignVCenter, analysis);
}

void SchematicView::drawForeground(QPainter* p, const QRectF&)
{
    const Theme& t = Theme::current();
    if (session_->doc().components.isEmpty() && tool_ != Place) {
        // Boş tuvalde ilk adımlar: kullanıcı nereden başlayacağını aramasın.
        p->save();
        p->resetTransform();
        const QStringList satirlar{QStringLiteral("1.  Soldaki Bileşenler listesinden bir elemanı tuvale sürükleyin."),
                                   QStringLiteral("2.  Pinin boş ucundan sürükleyerek tel çekin (W)."),
                                   QStringLiteral("3.  Bir toprak ekleyin, sonra F5 ile çözün."),
                                   QStringLiteral("Hazır bir devreyle başlamak için soldaki Hazır devreler sekmesine geçin.")};
        const QFont baslik = Theme::uiFont(15, QFont::DemiBold), govde = Theme::uiFont(13);
        const QFontMetrics fm(govde);
        int w = 0;
        for (const QString& s : satirlar) w = qMax(w, fm.horizontalAdvance(s));
        const QRectF box(QPointF(0, 0), QSizeF(w + 48, 52 + satirlar.size() * 24 + 8));
        const QRectF r = box.translated(QPointF(viewport()->width(), viewport()->height()) / 2 - box.center());
        p->setPen(QPen(t.frame, 1));
        p->setBrush(t.field);
        p->drawRect(r.adjusted(0.5, 0.5, -0.5, -0.5));
        p->fillRect(QRectF(r.left() + 1, r.top() + 1, 4, r.height() - 2), t.part);
        p->setPen(t.ink);
        p->setFont(baslik);
        p->drawText(QRectF(r.left() + 24, r.top() + 14, w, 24), Qt::AlignLeft | Qt::AlignVCenter, QStringLiteral("Boş şema"));
        p->setFont(govde);
        for (int i = 0; i < satirlar.size(); ++i) {
            p->setPen(i == satirlar.size() - 1 ? t.inkMuted : t.ink);
            p->drawText(QRectF(r.left() + 24, r.top() + 48 + i * 24 + (i == satirlar.size() - 1 ? 6 : 0), w, 22), Qt::AlignLeft | Qt::AlignVCenter, satirlar[i]);
        }
        p->restore();
    }
    const QPoint at = snapped(cursor_);
    if (tool_ == Place && cursorInside_) {
        Component ghost;
        ghost.libraryId = placing_;
        ghost.rotation = placeRotation_;
        ghost.mirrored = placeMirrored_;
        ghost.pos = at;
        p->save();
        p->translate(at);
        p->setOpacity(0.6);
        SymbolPainter::paint(*p, ghost, t.selection, t.selection);
        p->restore();
    }
    if (hoverPin_ && tool_ == Select && wire_.isEmpty() && cursorInside_)
        if (const Component* c = session_->doc().find(hoverPin_->componentId)) {
            p->setPen(QPen(t.selection, 1.6));
            QColor fill = t.selection;
            fill.setAlpha(50);
            p->setBrush(fill);
            p->drawEllipse(QPointF(c->toScene(Library::part(c->libraryId)->pins[hoverPin_->pin].pos)), 6, 6);
        }
    if (wiring()) {
        const QPoint at = wireTarget(cursor_);
        if (!wire_.isEmpty()) {
            const QVector<QPoint> path = wirePath(at);
            p->setPen(QPen(t.selection, 2, Qt::SolidLine, Qt::SquareCap, Qt::MiterJoin));
            for (int i = 1; i < path.size(); ++i) p->drawLine(path[i - 1], path[i]);
        }
        p->setPen(QPen(t.selection, 1.2));
        p->setBrush(connectsAt(at) ? QBrush(t.selection) : Qt::NoBrush);
        p->drawEllipse(QPointF(at), 4.5, 4.5);
    }
    if (drag_ == Band) {
        QPen pen(t.selection, 1);
        pen.setCosmetic(true);
        QColor fill = t.selection;
        fill.setAlpha(28);
        p->setPen(pen);
        p->setBrush(fill);
        p->drawRect(QRectF(dragStart_, cursor_).normalized());
    }

    QString text;
    QColor color = t.inkMuted;
    switch (session_->state()) {
    case Session::Running: text = QStringLiteral("Hesaplanıyor"); break;
    case Session::Stale: text = QStringLiteral("Sonuçlar güncel değil"); color = t.warning; break;
    case Session::Blocked:
    case Session::Failed: text = QStringLiteral("Çözüm yok, Mesajlar bölümüne bakın"); color = t.error; break;
    default: break;
    }
    if (text.isEmpty()) return;
    p->save();
    p->resetTransform();
    p->setFont(Theme::uiFont(12, QFont::DemiBold));
    const int w = p->fontMetrics().horizontalAdvance(text) + 32;
    const QRectF box(viewport()->width() - w - 12.5, 12.5, w, 26);
    p->setPen(color);
    p->setBrush(t.field);
    p->drawRect(box);
    p->setBrush(color);
    p->setPen(Qt::NoPen);
    p->drawRect(QRectF(box.left() + 9, box.center().y() - 3.5, 7, 7));
    p->setPen(color);
    p->drawText(box.adjusted(23, 0, 0, 0), Qt::AlignVCenter | Qt::AlignLeft, text);
    p->restore();
}
