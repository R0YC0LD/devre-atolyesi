#include "ui/LibraryPanel.h"
#include "app/Ornekler.h"
#include "editor/SymbolPainter.h"
#include "library/Library.h"
#include "ui/Theme.h"

#include <QHeaderView>
#include <QKeyEvent>
#include <QMimeData>
#include <QVBoxLayout>

namespace {

constexpr int kPartRole = Qt::UserRole, kSearchRole = Qt::UserRole + 1, kFileRole = Qt::UserRole + 2, kNoteRole = Qt::UserRole + 3;
enum Mode { Parts, Circuits };

// "kondansator" yazınca "Kondansatör" bulunmalı.
QString folded(const QString& s)
{
    QString out = QLocale(QLocale::Turkish).toLower(s);
    const QString from = QStringLiteral("çğıöşüµ"), to = QStringLiteral("cgiosuu");
    for (QChar& c : out)
        if (const int i = int(from.indexOf(c)); i >= 0) c = to[i];
    return out;
}

class PartTree : public QTreeWidget {
public:
    using QTreeWidget::QTreeWidget;

protected:
    QMimeData* mimeData(const QList<QTreeWidgetItem*>& items) const override
    {
        const QString id = items.value(0) ? items.first()->data(0, kPartRole).toString() : QString();
        if (id.isEmpty()) return nullptr;
        auto* mime = new QMimeData;
        mime->setData(QStringLiteral("application/x-devre-parca"), id.toUtf8());
        return mime;
    }
    void keyPressEvent(QKeyEvent* e) override
    {
        if ((e->key() == Qt::Key_Return || e->key() == Qt::Key_Enter) && currentItem()) {
            emit itemClicked(currentItem(), 0);
            return;
        }
        QTreeWidget::keyPressEvent(e);
    }
};

}

LibraryPanel::LibraryPanel(QWidget* parent) : QWidget(parent)
{
    setObjectName(QStringLiteral("panel"));
    setAttribute(Qt::WA_StyledBackground);
    auto* box = new QVBoxLayout(this);
    box->setContentsMargins(0, 0, 0, 0);
    box->setSpacing(0);

    mode_ = new QTabBar(this);
    mode_->addTab(QStringLiteral("Bileşenler"));
    mode_->addTab(QStringLiteral("Hazır devreler"));
    mode_->setDrawBase(false);
    mode_->setExpanding(true);
    mode_->setObjectName(QStringLiteral("kitaplikSekmesi"));
    mode_->setAccessibleName(QStringLiteral("Kütüphane türü"));
    box->addWidget(mode_);
    connect(mode_, &QTabBar::currentChanged, this, [this] {
        search_->setPlaceholderText(mode_->currentIndex() == Parts ? QStringLiteral("Ad, parça numarası veya tür") : QStringLiteral("Devre ara"));
        describe(nullptr);
        filter(search_->text());
    });

    search_ = new QLineEdit(this);
    search_->setPlaceholderText(QStringLiteral("Ad, parça numarası veya tür"));
    search_->setClearButtonEnabled(true);
    search_->setAccessibleName(QStringLiteral("Bileşen ara"));
    auto* searchRow = new QVBoxLayout;
    searchRow->setContentsMargins(8, 8, 8, 8);
    searchRow->addWidget(search_);
    box->addLayout(searchRow);

    tree_ = new PartTree(this);
    tree_->setObjectName(QStringLiteral("kitaplik"));
    tree_->setHeaderHidden(true);
    tree_->setColumnCount(2);
    tree_->setIndentation(8);
    tree_->setIconSize({30, 20});
    tree_->setDragEnabled(true);
    tree_->setDragDropMode(QAbstractItemView::DragOnly);
    tree_->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    tree_->setUniformRowHeights(true);
    tree_->setMouseTracking(true);
    tree_->setTextElideMode(Qt::ElideRight);
    tree_->setAccessibleName(QStringLiteral("Bileşen kütüphanesi"));
    tree_->header()->setStretchLastSection(false);
    tree_->header()->setMinimumSectionSize(20);
    tree_->header()->setSectionResizeMode(0, QHeaderView::Stretch);
    tree_->header()->setSectionResizeMode(1, QHeaderView::Fixed);
    tree_->header()->setDefaultSectionSize(58);
    tree_->header()->resizeSection(1, 58);
    box->addWidget(tree_, 1);

    detail_ = new QLabel(this);
    detail_->setObjectName(QStringLiteral("kitaplikAciklama"));
    detail_->setWordWrap(true);
    detail_->setTextFormat(Qt::RichText);
    detail_->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    detail_->setContentsMargins(12, 8, 12, 4);
    detail_->setFixedHeight(92);
    box->addWidget(detail_);

    count_ = new QLabel(this);
    count_->setObjectName(QStringLiteral("ikincil"));
    count_->setContentsMargins(12, 6, 12, 6);
    box->addWidget(count_);

    connect(search_, &QLineEdit::textChanged, this, [this](const QString& t) { filter(t); });
    connect(search_, &QLineEdit::returnPressed, this, [this] {
        for (int g = 0; g < tree_->topLevelItemCount(); ++g)
            for (int i = 0; !tree_->topLevelItem(g)->isHidden() && i < tree_->topLevelItem(g)->childCount(); ++i)
                if (QTreeWidgetItem* item = tree_->topLevelItem(g)->child(i); !item->isHidden()) {
                    tree_->setCurrentItem(item);
                    emit tree_->itemClicked(item, 0);
                    return;
                }
    });
    connect(tree_, &QTreeWidget::itemClicked, this, [this](QTreeWidgetItem* item, int) {
        if (const QString id = item->data(0, kPartRole).toString(); !id.isEmpty()) {
            if (partChosen) partChosen(id);
        } else if (item->childCount() > 0) {
            item->setExpanded(!item->isExpanded());
        }
    });
    connect(tree_, &QTreeWidget::itemDoubleClicked, this, [this](QTreeWidgetItem* item, int) {
        if (const QString file = item->data(0, kFileRole).toString(); !file.isEmpty() && exampleChosen) exampleChosen(file);
    });
    connect(tree_, &QTreeWidget::itemEntered, this, [this](QTreeWidgetItem* item, int) { describe(item); });
    connect(tree_, &QTreeWidget::currentItemChanged, this, [this](QTreeWidgetItem* item) { describe(item); });
    fill();
    describe(nullptr);
}

void LibraryPanel::describe(QTreeWidgetItem* item)
{
    const bool parts = mode_->currentIndex() == Parts;
    if (!item || item->childCount() > 0) {
        detail_->setText(parts ? QStringLiteral("Bir satıra tıklayın, sonra tuvalde yerini seçin. Sürükleyip bırakmak da olur.")
                               : QStringLiteral("Hazır devreyi yeni sekmede açmak için çift tıklayın."));
        return;
    }
    const QString value = item->text(1);
    detail_->setText(QStringLiteral("<b>%1</b>%2<br>%3")
                         .arg(item->text(0).toHtmlEscaped(), value.isEmpty() ? QString() : QStringLiteral(" · ") + value.toHtmlEscaped(),
                              item->data(0, kNoteRole).toString().toHtmlEscaped()));
}

void LibraryPanel::fill()
{
    tree_->clear();
    const Theme& t = Theme::current();
    auto group = [&](const QString& name, bool open) {
        auto* item = new QTreeWidgetItem(tree_, {name});
        item->setFirstColumnSpanned(true);
        item->setFont(0, Theme::uiFont(12, QFont::DemiBold));
        item->setFlags(Qt::ItemIsEnabled);
        item->setExpanded(open);
        return item;
    };
    QTreeWidgetItem* parent = nullptr;
    for (const LibraryItem& e : Library::items()) {
        if (!parent || parent->text(0) != e.category) parent = group(e.category, parent == nullptr);
        auto* item = new QTreeWidgetItem(parent, {e.name, e.value});
        item->setFirstColumnSpanned(e.value.isEmpty());
        item->setIcon(0, SymbolPainter::thumbnail(e.spec, tree_->iconSize(), devicePixelRatioF()));
        item->setData(0, kPartRole, e.spec);
        item->setData(0, kSearchRole, folded(e.name + u' ' + e.category + u' ' + e.keywords));
        item->setForeground(1, t.inkMuted);
        item->setFont(1, Theme::uiFont(12));
        item->setData(0, kNoteRole, e.note);
    }
    parent = nullptr;
    for (const Ornekler::Ornek& e : Ornekler::liste()) {
        if (!parent || parent->text(0) != e.grup) parent = group(e.grup, true);
        auto* item = new QTreeWidgetItem(parent, {e.baslik});
        item->setFirstColumnSpanned(true);
        item->setData(0, kFileRole, e.dosya);
        item->setData(0, kNoteRole, e.belge.lesson.purpose);
        item->setData(0, kSearchRole, folded(e.baslik + u' ' + e.konu + u' ' + e.grup));
    }
    filter(search_->text());
}

void LibraryPanel::filter(const QString& text)
{
    const QString key = folded(text.trimmed());
    const bool parts = mode_->currentIndex() == Parts;
    int shown = 0, total = 0;
    for (int g = 0; g < tree_->topLevelItemCount(); ++g) {
        QTreeWidgetItem* parent = tree_->topLevelItem(g);
        const bool mine = parent->child(0)->data(0, kFileRole).toString().isEmpty() == parts;
        int visible = 0;
        for (int i = 0; i < parent->childCount(); ++i) {
            QTreeWidgetItem* item = parent->child(i);
            const bool match = key.isEmpty() || item->data(0, kSearchRole).toString().contains(key);
            item->setHidden(!match);
            visible += match;
        }
        parent->setHidden(!mine || visible == 0);
        if (mine) {
            shown += visible;
            total += parent->childCount();
        }
        if (!key.isEmpty()) parent->setExpanded(true);
    }
    const QString what = parts ? QStringLiteral("bileşen") : QStringLiteral("hazır devre");
    count_->setText(key.isEmpty() ? QStringLiteral("%1 %2").arg(total).arg(what)
                    : shown       ? QStringLiteral("%1 / %2 %3").arg(shown).arg(total).arg(what)
                                  : QStringLiteral("Aramaya uyan %1 yok").arg(what));
}

void LibraryPanel::refreshIcons() { fill(); }

void LibraryPanel::focusSearch()
{
    mode_->setCurrentIndex(Parts);
    search_->setFocus(Qt::ShortcutFocusReason);
    search_->selectAll();
}
