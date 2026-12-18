#include "ui/BottomPanel.h"
#include "domain/Units.h"
#include "library/Library.h"
#include "sim/Measurement.h"
#include "ui/Metin.h"
#include "ui/Theme.h"

#include <QApplication>
#include <QClipboard>
#include <QHeaderView>
#include <QPainter>
#include <QScrollBar>
#include <QTabBar>
#include <QVBoxLayout>
#include <algorithm>
#include <cmath>

namespace {

QTableWidget* table(const QStringList& columns)
{
    auto* t = new QTableWidget(0, int(columns.size()));
    t->setHorizontalHeaderLabels(columns);
    t->horizontalHeader()->setHighlightSections(false);
    t->horizontalHeader()->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    t->horizontalHeader()->setStretchLastSection(true);
    t->verticalHeader()->hide();
    t->verticalHeader()->setDefaultSectionSize(26);
    t->setEditTriggers(QAbstractItemView::NoEditTriggers);
    t->setSelectionBehavior(QAbstractItemView::SelectRows);
    t->setSelectionMode(QAbstractItemView::SingleSelection);
    t->setShowGrid(false);
    t->setTabKeyNavigation(false);
    return t;
}

QPlainTextEdit* textView()
{
    auto* e = new QPlainTextEdit;
    e->setReadOnly(true);
    e->setLineWrapMode(QPlainTextEdit::NoWrap);
    e->setStyleSheet(QStringLiteral("QPlainTextEdit { font-family: Consolas; border: 0; }"));
    return e;
}

QWidget* page(QVBoxLayout*& box)
{
    auto* w = new QWidget;
    box = new QVBoxLayout(w);
    box->setContentsMargins(0, 0, 0, 0);
    box->setSpacing(0);
    return w;
}

QIcon severityIcon(Finding::Severity s)
{
    const Theme& t = Theme::current();
    QPixmap px(32, 32);
    px.setDevicePixelRatio(2);
    px.fill(Qt::transparent);
    QPainter p(&px);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(Qt::NoPen);
    p.setBrush(s == Finding::Error ? t.error : s == Finding::Warning ? t.warning : t.inkMuted);
    if (s == Finding::Error) p.drawRect(QRectF(2, 2, 12, 12));
    else if (s == Finding::Warning) p.drawPolygon(QPolygonF{{8, 1}, {15, 14}, {1, 14}});
    else p.drawEllipse(QRectF(2, 2, 12, 12));
    p.setPen(t.field);
    p.setFont(Theme::uiFont(10, QFont::Bold));
    p.drawText(QRectF(0, s == Finding::Warning ? 2 : 0, 16, 16), Qt::AlignCenter, s == Finding::Info ? QStringLiteral("i") : QStringLiteral("!"));
    return px;
}

QString severityName(Finding::Severity s)
{
    return s == Finding::Error ? QStringLiteral("Hata") : s == Finding::Warning ? QStringLiteral("Uyarı") : QStringLiteral("Bilgi");
}

}

BottomPanel::BottomPanel(QWidget* parent) : QTabWidget(parent)
{
    setDocumentMode(true);
    plot_ = new PlotWidget;
    addTab(plot_, QStringLiteral("Grafik"));

    QVBoxLayout* box = nullptr;
    QWidget* w = page(box);
    valuesNote_ = new QLabel;
    valuesNote_->setObjectName(QStringLiteral("ikincil"));
    valuesNote_->setContentsMargins(12, 6, 12, 6);
    values_ = table({});
    values_->setAlternatingRowColors(true);
    auto* copy = new QToolButton;
    copy->setText(QStringLiteral("Tabloyu kopyala"));
    copy->setToolTip(QStringLiteral("Tabloyu Excel'e yapıştırılabilecek biçimde panoya kopyalar."));
    connect(copy, &QToolButton::clicked, this, [this] { copyValues(); });
    auto* head = new QHBoxLayout;
    head->setContentsMargins(0, 0, 8, 0);
    head->addWidget(valuesNote_, 1);
    head->addWidget(copy);
    box->addLayout(head);
    box->addWidget(values_, 1);
    addTab(w, QStringLiteral("Ölçüm tablosu"));
    calc_ = new QTextBrowser;
    calc_->setOpenExternalLinks(true);
    calc_->setStyleSheet(QStringLiteral("QTextBrowser { border: 0; padding: 6px 12px; }"));
    addTab(calc_, QStringLiteral("Hesap"));
    connect(this, &QTabWidget::currentChanged, this, [this](int) {
        refreshValues();
        refreshCalc();
    });

    w = page(box);
    messages_ = table({QStringLiteral("Tür"), QStringLiteral("Öge"), QStringLiteral("Açıklama")});
    messages_->setColumnWidth(0, 84);
    messages_->setColumnWidth(1, 70);
    box->addWidget(messages_, 1);
    auto* row = new QHBoxLayout;
    row->setContentsMargins(12, 6, 12, 6);
    goTo_ = new QPushButton(QStringLiteral("Ögeye git"));
    goTo_->setToolTip(QStringLiteral("Seçili bulgunun şemadaki yerini gösterir."));
    row->addStretch(1);
    row->addWidget(goTo_);
    box->addLayout(row);
    addTab(w, QStringLiteral("Mesajlar"));

    log_ = textView();
    log_->setPlaceholderText(QStringLiteral("Henüz çözüm çalıştırılmadı."));
    netlist_ = textView();
    lesson_ = new QTextBrowser;
    lesson_->setStyleSheet(QStringLiteral("QTextBrowser { border: 0; padding: 8px 12px; }"));
    addTab(lesson_, QStringLiteral("Ders notu"));
    addTab(netlist_, QStringLiteral("Netlist"));
    addTab(log_, QStringLiteral("SPICE günlüğü"));

    collapse_ = new QToolButton;
    collapse_->setText(QStringLiteral("Küçült"));
    collapse_->setToolTip(QStringLiteral("Alt bölmeyi sekme satırına indirir."));
    setCornerWidget(collapse_);
    connect(collapse_, &QToolButton::clicked, this, [this] { setCollapsed(!collapsed_); });
    connect(this, &QTabWidget::tabBarClicked, this, [this](int) { if (collapsed_) setCollapsed(false); });

    auto go = [this] {
        const int r = messages_->currentRow();
        if (r >= 0 && r < shown_.size() && shown_[r].hasPosition && findingActivated) findingActivated(shown_[r]);
    };
    connect(goTo_, &QPushButton::clicked, this, go);
    connect(messages_, &QTableWidget::cellDoubleClicked, this, go);
    connect(messages_, &QTableWidget::itemSelectionChanged, this, [this] {
        const int r = messages_->currentRow();
        goTo_->setEnabled(r >= 0 && r < shown_.size() && shown_[r].hasPosition);
    });
    setCollapsed(false);
}

void BottomPanel::setCollapsed(bool on)
{
    collapsed_ = on;
    collapse_->setText(on ? QStringLiteral("Aç") : QStringLiteral("Küçült"));
    const int strip = tabBar()->sizeHint().height();
    setMinimumHeight(on ? strip : 150);
    setMaximumHeight(on ? strip : QWIDGETSIZE_MAX);
}

void BottomPanel::show(Session* session)
{
    session_ = session;
    plot_->show(session);
    refresh();
}

void BottomPanel::note(Finding::Severity severity, const QString& text)
{
    Finding f;
    f.severity = severity;
    f.message = text;
    notes_[session_].prepend(f);
    refreshMessages();
}

void BottomPanel::refresh()
{
    plot_->refresh();
    refreshMessages();
    refreshValues();
    refreshCalc();
    if (!session_) return;

    const QString log = session_->log().join(u'\n');
    if (log_->toPlainText() != log) {
        log_->setPlainText(log);
        log_->moveCursor(QTextCursor::End);
    }
    if (netlist_->toPlainText() != session_->netlist().text) netlist_->setPlainText(session_->netlist().text);

    const Lesson& l = session_->doc().lesson;
    setTabVisible(LessonNote, !l.isEmpty());
    QString html = QStringLiteral("<p style='font-size:14px; font-weight:600; margin:0 0 6px 0'>%1</p><p style='margin:0 0 8px 0'>%2</p><ol style='margin:0'>")
                       .arg(l.topic.toHtmlEscaped(), l.purpose.toHtmlEscaped());
    for (const QString& s : l.steps) html += QStringLiteral("<li style='margin-bottom:4px'>") + s.toHtmlEscaped() + QStringLiteral("</li>");
    html += QStringLiteral("</ol>");
    if (lesson_->property("kaynak").toString() != html) {
        lesson_->setProperty("kaynak", html);
        lesson_->setHtml(html);
    }
}

void BottomPanel::setSelected(const QString& componentId)
{
    selected_ = componentId;
    refreshCalc();
}

void BottomPanel::refreshCalc()
{
    if (currentIndex() != Calc) return;
    const Theme& t = Theme::current();
    const QString muted = t.inkMuted.name(), border = t.border.name(), head = t.header.name();
    const Component* c = session_ && !selected_.isEmpty() ? session_->doc().find(selected_) : nullptr;
    QString html;
    if (!c) {
        html = QStringLiteral("<p style='color:%1'>Şemada bir eleman seçin. Seçilen elemanın gerilim, akım ve güç hesabı formülleriyle burada gösterilir; "
                              "her satırda formül, değerlerin yerine konduğu hali ve sonuç bulunur.</p>").arg(muted);
    } else {
        const Hesap h = session_->hesap(*c);
        html = QStringLiteral("<table width='100%' cellspacing='0' cellpadding='0'><tr><td><span style='font-size:14px; font-weight:600'>%1</span>").arg(h.baslik.toHtmlEscaped());
        if (!h.durum.isEmpty()) html += QStringLiteral("&nbsp;&nbsp;<span style='font-weight:600; color:%1'>%2</span>").arg(t.accent.name(), h.durum.toHtmlEscaped());
        html += QStringLiteral("</td><td align='right' style='color:%1'>%2</td></tr></table>").arg(muted, h.okuma.toHtmlEscaped());
        for (const QString& u : h.uyarilar)
            html += QStringLiteral("<p style='margin:6px 0 0 0; color:%1; font-weight:600'>Uyarı: %2</p>").arg(t.error.name(), u);
        for (const QString& b : h.bilgiler)
            html += QStringLiteral("<p style='margin:6px 0 0 0; color:%1'>%2</p>").arg(t.warning.name(), b);
        if (!h.bos.isEmpty()) html += QStringLiteral("<p style='color:%1'>%2</p>").arg(muted, h.bos.toHtmlEscaped());
        for (const HesapBolumu& b : h.bolumler) {
            html += QStringLiteral("<p style='margin:12px 0 4px 0; font-weight:600'>%1</p>").arg(b.baslik.toHtmlEscaped());
            html += QStringLiteral("<table width='100%' cellspacing='0' cellpadding='4' style='border-collapse:collapse'>");
            for (const HesapSatiri& s : b.satirlar) {
                html += QStringLiteral("<tr><td width='22%' style='border-top:1px solid %1; color:%2'>%3</td>"
                                       "<td width='30%' style='border-top:1px solid %1'>%4</td>"
                                       "<td width='30%' style='border-top:1px solid %1; color:%2'>%5</td>"
                                       "<td align='right' style='border-top:1px solid %1; font-weight:600; white-space:nowrap'>%6</td></tr>")
                            .arg(border, muted, s.ad.toHtmlEscaped(), s.formul, s.yerine, s.sonuc);
                if (!s.aciklama.isEmpty())
                    html += QStringLiteral("<tr><td></td><td colspan='3' style='color:%1; padding-top:0'>%2</td></tr>").arg(muted, s.aciklama);
            }
            html += QStringLiteral("</table>");
        }
        if (h.veri) {
            const VeriSayfasi& v = *h.veri;
            html += QStringLiteral("<p style='margin:14px 0 4px 0; font-weight:600'>Veri sayfası: %1</p><table cellspacing='0' cellpadding='3' style='background:%2'>")
                        .arg(v.parca.toHtmlEscaped(), head);
            for (const QString& s : v.satirlar) html += QStringLiteral("<tr><td>%1</td></tr>").arg(s.toHtmlEscaped());
            html += QStringLiteral("</table><p style='margin:4px 0 0 0; color:%1'>%2 · <a href='%3'>üreticinin PDF belgesi</a></p>")
                        .arg(muted, v.belge.toHtmlEscaped(), v.adres.toHtmlEscaped());
        }
        html += QStringLiteral("<p style='margin:12px 0 0 0; color:%1'>V<sub>T</sub> = kT/q = 25,87 mV (27 °C). Eğitim amaçlı hesaptır; sonuçlar simülasyon modeline dayanır, gerçek ölçüm yerine geçmez.</p>").arg(muted);
    }
    if (calc_->property("kaynak").toString() != html) {
        const int y = calc_->verticalScrollBar()->value();
        calc_->setProperty("kaynak", html);
        calc_->setHtml(html);
        calc_->verticalScrollBar()->setValue(y);
    }
}

void BottomPanel::refreshMessages()
{
    shown_.clear();
    if (session_) {
        if (!session_->failure().isEmpty()) {
            Finding f;
            f.severity = Finding::Error;
            f.message = session_->failure();
            shown_ << f;
        }
        shown_ += session_->findings() + notes_.value(session_);
    }
    const int keep = messages_->currentRow();
    messages_->setRowCount(int(shown_.size()));
    int count = 0;
    for (int r = 0; r < shown_.size(); ++r) {
        const Finding& f = shown_[r];
        count += f.severity != Finding::Info;
        const Component* c = session_->doc().find(f.componentId);
        messages_->setItem(r, 0, new QTableWidgetItem(severityIcon(f.severity), severityName(f.severity)));
        messages_->setItem(r, 1, new QTableWidgetItem(c ? c->refdes : QString()));
        auto* text = new QTableWidgetItem(f.message);
        text->setToolTip(f.message);
        messages_->setItem(r, 2, text);
    }
    messages_->resizeRowsToContents();
    if (keep >= 0 && keep < shown_.size()) messages_->selectRow(keep);
    const int r = messages_->currentRow();
    goTo_->setEnabled(r >= 0 && r < shown_.size() && shown_[r].hasPosition);
    setTabText(Messages, count ? QStringLiteral("Mesajlar (%1)").arg(count) : QStringLiteral("Mesajlar"));
}

QVector<QStringList> BottomPanel::measurements()
{
    fillValues();
    QVector<QStringList> rows;
    for (int r = -1; values_->columnCount() && r < values_->rowCount(); ++r) {
        QStringList cells;
        for (int c = 0; c < values_->columnCount(); ++c) {
            const QTableWidgetItem* i = r < 0 ? values_->horizontalHeaderItem(c) : values_->item(r, c);
            cells << (i ? i->text() : QString());
        }
        rows << cells;
    }
    return rows;
}

void BottomPanel::copyValues()
{
    QStringList lines;
    for (const QStringList& row : measurements()) lines << row.join(u'\t');
    QApplication::clipboard()->setText(lines.join(u'\n'));
}

void BottomPanel::refreshValues()
{
    if (currentIndex() == Values) fillValues();
}

void BottomPanel::fillValues()
{
    const SimulationResult* r = session_ && session_->result().ok ? &session_->result() : nullptr;
    const QString key = r ? QStringLiteral("%1 %2 %3 %4").arg(quintptr(session_)).arg(r->runId).arg(session_->readPoint()).arg(session_->state()) : QString();
    if (r && key == valuesKey_) return;
    valuesKey_ = key;
    values_->setRowCount(0);
    if (!r) {
        values_->setColumnCount(0);
        valuesNote_->setText(QStringLiteral("Çözüm yok. F5 ile seçili analizi çalıştırın."));
        return;
    }
    const bool point = r->axis.isEmpty(), ac = r->analysis.type == AnalysisSettings::Ac, time = r->analysis.type == AnalysisSettings::Transient;
    QStringList columns{QStringLiteral("Büyüklük"), point ? QStringLiteral("Değer") : ac ? QStringLiteral("Genlik, ") + session_->readPointText() : session_->readPointText()};
    if (!point) columns << QStringLiteral("En küçük") << QStringLiteral("En büyük");
    if (time) columns << QStringLiteral("Tepeden tepeye") << QStringLiteral("Ortalama") << QStringLiteral("Etkin (RMS)") << QStringLiteral("Frekans");
    columns << QStringLiteral("Açıklama");
    values_->setColumnCount(int(columns.size()));
    values_->setHorizontalHeaderLabels(columns);
    for (int c = 0; c < columns.size(); ++c) values_->setColumnWidth(c, c == 1 ? 124 : 102);

    QString note = point  ? QStringLiteral("DC çalışma noktası")
                   : ac   ? QStringLiteral("1 birim girişe göre genlikler")
                   : time ? QStringLiteral("Periyodik sinyalde ortalama ve etkin değer, son tam periyotlar üzerindendir")
                          : QStringLiteral("Tarama boyunca uç değerler");
    if (session_->state() != Session::Current) note += QStringLiteral(" · Güncel değil");
    valuesNote_->setText(note);

    const QFont digits = Theme::digitFont(13);
    auto add = [&](const QString& name, const QVector<double>& v, const QString& unit, const QString& meaning) {
        if (v.isEmpty()) return;
        const double x = point ? v.first() : Measurement::valueAt(r->axis, v, session_->readPoint());
        if (!std::isfinite(x)) return;
        QVector<double> readings{x};
        double frequency = std::nan("");
        if (!point) {
            const auto [low, high] = std::minmax_element(v.begin(), v.end());
            readings << *low << *high;
            if (time) {
                const Measurement::Cycles c = Measurement::cycles(r->axis, v);
                frequency = c.frequency;
                readings << *high - *low << Measurement::mean(r->axis, v, c.from, c.to) << Measurement::rms(r->axis, v, c.from, c.to);
            }
        }
        const int row = values_->rowCount();
        values_->insertRow(row);
        values_->setItem(row, 0, new QTableWidgetItem(name));
        int column = 1;
        auto cell = [&](double value, const QString& u) {
            auto* item = new QTableWidgetItem(std::isfinite(value) ? Units::formatReading(value, u) : QStringLiteral("-"));
            item->setFont(digits);
            if (std::isfinite(value)) item->setToolTip(QString::number(value, 'g', 10).replace(u'.', u',') + u' ' + u);
            values_->setItem(row, column++, item);
        };
        for (double value : readings) cell(value, unit);
        if (time) cell(frequency, QStringLiteral("Hz"));
        values_->setItem(row, column, new QTableWidgetItem(meaning));
    };
    values_->setUpdatesEnabled(false);
    const NetMap& nets = r->netlist.nets;
    for (int n = 0; n < nets.nets.size(); ++n)
        if (!nets.nets[n].ground && !nets.nets[n].pins.isEmpty())
            add(QStringLiteral("V(%1)").arg(nets.nets[n].name), r->voltage(n), QStringLiteral("V"), QStringLiteral("Toprağa göre gerilim"));
    for (const Component& c : session_->doc().components) {
        const auto list = r->netlist.currents.value(c.id);
        for (int t = 0; t < list.size(); ++t) add(list[t].label, r->current(c.id, t), QStringLiteral("A"), QStringLiteral("Akım"));
    }
    if (!ac)
        for (const Component& c : session_->doc().components) {
            const PartDef* def = Library::part(c.libraryId);
            if (!def || def->pins.size() != 2 || def->spice == PartDef::Ammeter) continue;
            const QVector<double> i = r->current(c.id);
            QVector<double> p = r->voltageBetween(nets.netOf(c.id, 0), nets.netOf(c.id, 1));
            if (i.isEmpty() || i.size() != p.size()) continue;
            double total = 0;
            for (int k = 0; k < p.size(); ++k) total += p[k] *= i[k];
            add(QStringLiteral("P(%1)").arg(c.refdes), p, QStringLiteral("W"), total < 0 ? QStringLiteral("Devreye verilen güç (eksi işaretli)") : QStringLiteral("Harcanan güç"));
        }
    values_->setUpdatesEnabled(true);
}
