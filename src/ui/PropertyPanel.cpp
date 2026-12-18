#include "ui/PropertyPanel.h"
#include "library/Library.h"
#include "ui/Theme.h"
#include "ui/ValueEdit.h"

#include <QCheckBox>
#include <QComboBox>
#include <QFormLayout>
#include <QPushButton>
#include <QRegularExpression>
#include <QStyle>
#include <QVBoxLayout>

namespace {

QLabel* label(const QString& text, const char* name)
{
    auto* l = new QLabel(text);
    l->setObjectName(QLatin1String(name));
    l->setWordWrap(true);
    return l;
}

}

PropertyPanel::PropertyPanel(QWidget* parent) : QScrollArea(parent)
{
    setObjectName(QStringLiteral("panel"));
    setWidgetResizable(true);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setMinimumHeight(80);
}

QString PropertyPanel::signature() const
{
    if (!session_) return {};
    QString s = QString::number(quintptr(session_)) + (session_->doc().lesson.isEmpty() ? u'-' : u'+');
    if (selection_.size() != 1) return s + u'#' + QString::number(selection_.size());
    const Component* c = session_->doc().find(*selection_.begin());
    s += *selection_.begin();
    if (!c) return s + u'w' + QString::number(session_->netlist().nets.byWire.value(*selection_.begin(), -1));
    s += QStringList(c->props.keys()).join(u',');
    for (const UserModel& m : session_->doc().userModels) s += u'|' + m.name;
    return s;
}

void PropertyPanel::show(Session* session, const QSet<QString>& selection)
{
    session_ = session;
    selection_ = selection;
    refresh();
}

void PropertyPanel::refresh()
{
    if (signature() != shown_ || !widget()) build();
    for (const auto& r : refreshers_) r();
    // Alttaki çözücü ayarları uzadığında değer alanları ekranda kalsın.
    setMinimumHeight(qBound(80, widget()->sizeHint().height(), 200));
}

void PropertyPanel::focusFirstField()
{
    if (!firstField_) return;
    firstField_->setFocus(Qt::ShortcutFocusReason);
    if (auto* edit = dynamic_cast<QLineEdit*>(firstField_)) edit->selectAll();
}

void PropertyPanel::edit(const QString& what, const QString& key, const std::function<void(Document&)>& change)
{
    Document next = session_->doc();
    change(next);
    session_->commit(what, next, key);
}

void PropertyPanel::build()
{
    shown_ = signature();
    refreshers_.clear();
    firstField_ = nullptr;
    auto* body = new QWidget;
    auto* box = new QVBoxLayout(body);
    box->setContentsMargins(12, 12, 12, 12);
    box->setSpacing(8);
    auto* form = new QFormLayout;
    form->setContentsMargins(0, 0, 0, 0);
    form->setHorizontalSpacing(8);
    form->setVerticalSpacing(8);
    form->setLabelAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    form->setRowWrapPolicy(QFormLayout::DontWrapRows);
    error_ = label({}, "hata");
    error_->hide();

    const Component* c = session_ && selection_.size() == 1 ? session_->doc().find(*selection_.begin()) : nullptr;
    if (c) {
        const PartDef* def = Library::part(c->libraryId);
        const QString id = c->id, partName = def ? def->name : c->libraryId;
        auto* title = label({}, "kimlik");
        box->addWidget(title);
        refreshers_ << [this, title, id, partName] {
            const Component* now = session_->doc().find(id);
            if (now) title->setText(now->refdes.isEmpty() ? partName : now->refdes + QStringLiteral(" · ") + partName);
        };
        box->addLayout(form);
        buildComponent(*c, form);
        box->addWidget(error_);
        auto* region = label({}, "calisma");
        box->addWidget(region);
        refreshers_ << [this, region, id] {
            const Component* now = session_->doc().find(id);
            const QString text = now ? session_->workingPoint(*now) : QString();
            region->setVisible(!text.isEmpty());
            const bool single = session_->result().axis.isEmpty();
            region->setText(text + (single || text.isEmpty() ? QString() : u'\n' + session_->readPointText())
                            + (session_->state() == Session::Current || text.isEmpty() ? QString() : QStringLiteral("\nGüncel değil")));
        };
        auto* calc = new QPushButton(QStringLiteral("Formüllü hesap"));
        calc->setToolTip(QStringLiteral("Alt bölmedeki Hesap sekmesini açar: uç gerilimleri, akımlar ve güç, formülleriyle."));
        connect(calc, &QPushButton::clicked, this, [this] { if (calcRequested) calcRequested(); });
        box->addWidget(calc);
        calc->setVisible(def && def->spice != PartDef::Ground && def->spice != PartDef::NetLabel && def->spice != PartDef::Probe && def->spice != PartDef::None);
        if (def && !def->note.isEmpty()) box->addWidget(label(def->note, "ikincil"));
    } else if (session_ && selection_.size() > 1) {
        box->addWidget(label(QStringLiteral("%1 öge seçili").arg(selection_.size()), "kimlik"));
        box->addWidget(label(QStringLiteral("Birlikte taşıyabilir, döndürebilir veya silebilirsiniz. Değer düzenlemek için tek eleman seçin."), "ikincil"));
    } else if (session_ && selection_.size() == 1) {
        auto* title = label({}, "kimlik");
        auto* pins = label({}, "ikincil");
        box->addWidget(title);
        box->addWidget(pins);
        const QString id = *selection_.begin();
        refreshers_ << [this, title, pins, id] {
            const int n = session_->netlist().nets.byWire.value(id, -1);
            if (n < 0) return;
            const Net& net = session_->netlist().nets.nets[n];
            title->setText(QStringLiteral("Net ") + net.name);
            QStringList names;
            for (const PinRef& p : net.pins) {
                const Component* owner = session_->doc().find(p.componentId);
                const PartDef* d = owner ? Library::part(owner->libraryId) : nullptr;
                if (d && !owner->refdes.isEmpty()) names << owner->refdes + u'.' + d->pins.value(p.pin).name;
            }
            const QString v = session_->netReading(n);
            pins->setText((names.isEmpty() ? QStringLiteral("Bağlı pin yok") : QStringLiteral("Bağlı pinler: ") + names.join(QStringLiteral(", ")))
                          + (v.isEmpty() ? QString() : QStringLiteral("\nGerilim: ") + v
                             + (session_->state() == Session::Current ? QString() : QStringLiteral(" (güncel değil)"))));
        };
    } else if (session_) {
        box->addWidget(label(QStringLiteral("Belge"), "kimlik"));
        box->addLayout(form);
        buildDocument(form);
    }
    box->addStretch(1);
    setWidget(body);
}

void PropertyPanel::buildDocument(QFormLayout* form)
{
    auto* title = new QLineEdit;
    firstField_ = title;
    form->addRow(QStringLiteral("Başlık"), title);
    connect(title, &QLineEdit::textEdited, this, [this](const QString& t) {
        edit(QStringLiteral("Başlığı değiştir"), QStringLiteral("baslik"), [t](Document& d) { d.title = t; });
    });
    auto* counts = label({}, "ikincil");
    form->addRow(counts);
    refreshers_ << [this, title, counts] {
        const Document& d = session_->doc();
        if (title->text() != d.title) title->setText(d.title);
        int nets = 0;
        for (const Net& n : session_->netlist().nets.nets) nets += !n.pins.isEmpty();
        counts->setText(QStringLiteral("%1 eleman, %2 net").arg(d.components.size()).arg(nets));
    };
}

void PropertyPanel::buildComponent(const Component& c, QFormLayout* form)
{
    const PartDef* def = Library::part(c.libraryId);
    const QString id = c.id;
    auto problem = [this](const QString& text) {
        error_->setText(text);
        error_->setVisible(!text.isEmpty());
    };
    if (!c.refdes.isEmpty()) {
        auto* ref = new QLineEdit;
        form->addRow(QStringLiteral("Referans"), ref);
        auto mark = [ref, problem](const QString& text) {
            problem(text);
            ref->setProperty("hatali", !text.isEmpty());
            ref->style()->unpolish(ref);
            ref->style()->polish(ref);
        };
        connect(ref, &QLineEdit::textEdited, this, [this, id, mark](const QString& typed) {
            static const QRegularExpression valid(QStringLiteral("^[A-Za-z][A-Za-z0-9_]*$"));
            const QString t = typed.trimmed();
            if (!valid.match(t).hasMatch()) return mark(QStringLiteral("Harfle başlamalı; harf, rakam ve alt çizgi içerebilir."));
            for (const Component& other : session_->doc().components)
                if (other.id != id && other.refdes.compare(t, Qt::CaseInsensitive) == 0)
                    return mark(QStringLiteral("%1 adı başka bir elemanda kullanılıyor.").arg(t));
            mark({});
            edit(QStringLiteral("Referansı değiştir"), QStringLiteral("ref:") + id, [&](Document& d) { d.find(id)->refdes = t; });
        });
        connect(ref, &QLineEdit::editingFinished, this, [this, ref, id, mark] {
            mark({});
            if (const Component* now = session_->doc().find(id)) ref->setText(now->refdes);
        });
        refreshers_ << [this, ref, id] {
            const Component* now = session_->doc().find(id);
            if (now && ref->text() != now->refdes) ref->setText(now->refdes);
        };
    }
    if (!def) {
        form->addRow(label(QStringLiteral("Bu bileşen türü bu sürümde tanınmıyor. Verisi korunuyor, çözüme katılmıyor."), "hata"));
        return;
    }

    for (const PropertyDef& p : def->props) {
        const QString key = p.key, mergeKey = QStringLiteral("oz:") + id + u':' + key;
        auto set = [this, id, key, mergeKey, name = p.label](const PropertyValue& v) {
            edit(name + QStringLiteral(" değiştir"), mergeKey, [&](Document& d) { d.find(id)->props[key] = v; });
        };
        auto current = [this, id, key]() -> PropertyValue {
            const Component* now = session_->doc().find(id);
            return now ? now->props.value(key) : PropertyValue{};
        };
        QWidget* field = nullptr;
        if (p.kind == PropertyDef::Number) {
            auto* e = new ValueEdit(p.unit);
            e->validate = [p](double v) { return Library::validate(p, v); };
            e->problem = problem;
            e->changed = [set](double v) { set(PropertyValue::num(v)); };
            refreshers_ << [e, current] { e->setValue(current().number); };
            field = e;
        } else if (p.kind == PropertyDef::Text) {
            auto* e = new QLineEdit;
            connect(e, &QLineEdit::textEdited, this, [set](const QString& t) { set(PropertyValue::str(t)); });
            refreshers_ << [e, current] {
                if (const QString t = current().text; e->text() != t) e->setText(t);
            };
            field = e;
        } else {
            auto* combo = new QComboBox;
            combo->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
            combo->setMinimumContentsLength(6);
            if (p.kind == PropertyDef::Choice) {
                for (const auto& [value, text] : p.choices) combo->addItem(text, value);
            } else {
                for (const ModelInfo& m : Library::modelsFor(session_->doc(), Library::modelTypeOf(*def))) combo->addItem(m.name, m.name);
            }
            refreshers_ << [combo, current, model = p.kind == PropertyDef::Model] {
                const QString now = current().text;
                int i = combo->findData(now);
                if (i < 0) {
                    combo->addItem(model ? now + QStringLiteral(" (eksik)") : now, now);
                    i = combo->count() - 1;
                }
                combo->setCurrentIndex(i);
            };
            connect(combo, &QComboBox::activated, this, [combo, set, current](int i) {
                if (const QString v = combo->itemData(i).toString(); v != current().text) set(PropertyValue::str(v));
            });
            field = combo;
        }
        if (!firstField_) firstField_ = field;
        if (!p.help.isEmpty() && field->toolTip().isEmpty()) field->setToolTip(p.help);
        field->setAccessibleName(p.label);
        auto* name = label(p.label, "alanAdi");
        name->setToolTip(p.help);
        name->setMaximumWidth(92);
        form->addRow(name, field);
        if (p.kind == PropertyDef::Model) {
            auto* info = new QPushButton(QStringLiteral("Kaynak ve lisans"));
            connect(info, &QPushButton::clicked, this, [this, current] { if (modelInfoRequested) modelInfoRequested(current().text); });
            form->addRow(QString(), info);
        }
    }
    for (auto it = c.props.cbegin(); it != c.props.cend(); ++it)
        if (!def->prop(it.key()))
            form->addRow(label(QStringLiteral("\"%1\" parametresi tanınmıyor. Dosyada korunuyor, çözümde kullanılmıyor.").arg(it.key()), "ikincil"));
}
