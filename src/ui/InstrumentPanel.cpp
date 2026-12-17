#include "ui/InstrumentPanel.h"
#include "domain/Units.h"
#include "library/Library.h"
#include "ui/Metin.h"
#include "ui/Theme.h"
#include "ui/ValueEdit.h"

#include <QCheckBox>
#include <QGridLayout>
#include <QPainter>
#include <QToolButton>
#include <QVBoxLayout>
#include <cmath>

namespace {

class MeterFace : public QWidget {
public:
    using QWidget::QWidget;
    QString mode, reading = Metin::kBosOkuma, detail;
    bool stale = false;

    QSize sizeHint() const override { return {220, 82}; }

protected:
    void paintEvent(QPaintEvent*) override
    {
        const Theme& t = Theme::current();
        QPainter p(this);
        p.fillRect(rect(), t.instrumentFace);
        p.setPen(t.instrumentMuted);
        p.setFont(Theme::uiFont(11, QFont::DemiBold));
        const QRect inner = rect().adjusted(10, 7, -10, -7);
        p.drawText(inner, Qt::AlignLeft | Qt::AlignTop, mode);
        if (stale) p.drawText(inner, Qt::AlignRight | Qt::AlignTop, QStringLiteral("Güncel değil"));
        p.setFont(Theme::digitFont(25));
        QColor digits = t.instrumentReadout;
        if (stale) digits.setAlphaF(0.55f);
        p.setPen(digits);
        p.drawText(inner.adjusted(0, 4, 0, 0), Qt::AlignRight | Qt::AlignVCenter, reading);
        p.setPen(t.instrumentMuted);
        p.setFont(Theme::uiFont(11));
        p.drawText(inner, Qt::AlignLeft | Qt::AlignBottom, p.fontMetrics().elidedText(detail, Qt::ElideRight, inner.width()));
    }
};

QGridLayout* grid(QWidget* w)
{
    auto* g = new QGridLayout(w);
    g->setContentsMargins(0, 0, 0, 0);
    g->setHorizontalSpacing(8);
    g->setVerticalSpacing(6);
    g->setColumnStretch(1, 1);
    return g;
}

QHBoxLayout* pair(QWidget* a, const QString& between, QWidget* b)
{
    auto* row = new QHBoxLayout;
    row->setSpacing(4);
    row->addWidget(a, 1);
    row->addWidget(new QLabel(between));
    row->addWidget(b, 1);
    return row;
}

}

QVBoxLayout* InstrumentPanel::section(QVBoxLayout* box, const QString& title)
{
    auto* head = new QToolButton;
    head->setObjectName(QStringLiteral("bolumBasligi"));
    head->setText(title);
    head->setToolTip(QStringLiteral("Bölümü açar veya kapatır."));
    head->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    head->setArrowType(Qt::DownArrow);
    head->setCheckable(true);
    head->setChecked(true);
    head->setFixedHeight(32);
    head->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    auto* body = new QWidget;
    auto* inner = new QVBoxLayout(body);
    inner->setContentsMargins(12, 12, 12, 12);
    inner->setSpacing(8);
    connect(head, &QToolButton::toggled, this, [head, body](bool open) {
        head->setArrowType(open ? Qt::DownArrow : Qt::RightArrow);
        body->setVisible(open);
    });
    box->addWidget(head);
    box->addWidget(body);
    sections_ << head;
    return inner;
}

int InstrumentPanel::openSections() const { return sections_[0]->isChecked() + 2 * sections_[1]->isChecked(); }

void InstrumentPanel::setOpenSections(int bits)
{
    for (int i = 0; i < sections_.size(); ++i) sections_[i]->setChecked(bits >> i & 1);
}

InstrumentPanel::InstrumentPanel(QWidget* parent) : QWidget(parent)
{
    setObjectName(QStringLiteral("panel"));
    setAttribute(Qt::WA_StyledBackground);
    auto* box = new QVBoxLayout(this);
    box->setContentsMargins(0, 0, 0, 0);
    box->setSpacing(0);
    buildMeter(box);
    buildSolver(box);
}

void InstrumentPanel::buildMeter(QVBoxLayout* outer)
{
    QVBoxLayout* box = section(outer, QStringLiteral("Dijital multimetre"));
    face_ = new MeterFace;
    face_->setFixedHeight(82);
    box->addWidget(face_);

    auto* row = new QHBoxLayout;
    row->setSpacing(4);
    const QPair<QString, QString> names[] = {
        {QStringLiteral("DC V"), QStringLiteral("DC gerilim. Geçici rejimde pencere ortalaması.")},
        {QStringLiteral("AC V"), QStringLiteral("AC gerilim: geçici rejimde pencerenin RMS değeri, frekans analizinde genlik.")},
        {QStringLiteral("DC A"), QStringLiteral("DC akım. Geçici rejimde pencere ortalaması.")},
        {QStringLiteral("AC A"), QStringLiteral("AC akım: geçici rejimde pencerenin RMS değeri, frekans analizinde genlik.")},
        {QStringLiteral("Ω"), QStringLiteral("İki net arasındaki direnç. Kaynaklar kapatılır, 1 mA test akımı verilir.")}};
    for (int i = 0; i < 5; ++i) {
        auto* b = new QPushButton(names[i].first);
        b->setToolTip(names[i].second);
        b->setCheckable(true);
        b->setAutoExclusive(true);
        b->setStyleSheet(QStringLiteral("QPushButton { padding: 4px 0; font-size: 12px; }"));
        b->setMinimumWidth(30);
        connect(b, &QPushButton::clicked, this, [this, i] {
            if (!session_) return;
            session_->meter.mode = MeterSettings::Mode(i);
            refresh();
        });
        row->addWidget(b, 1);
        modes_ << b;
    }
    box->addLayout(row);

    netRows_ = new QWidget;
    QGridLayout* g = grid(netRows_);
    auto pick = [&](int r, const QString& name, bool positive) {
        auto* b = new QPushButton;
        b->setToolTip(QStringLiteral("Tıklayın, sonra şemada ölçülecek teli veya pini seçin."));
        b->setStyleSheet(QStringLiteral("QPushButton { text-align: left; padding: 4px 8px; }"));
        connect(b, &QPushButton::clicked, this, [this, positive] { if (pickRequested) pickRequested(positive); });
        g->addWidget(new QLabel(name), r, 0);
        g->addWidget(b, r, 1);
        return b;
    };
    positive_ = pick(0, QStringLiteral("+ uç"), true);
    negative_ = pick(1, QStringLiteral("− uç"), false);
    box->addWidget(netRows_);

    currentRow_ = new QWidget;
    g = grid(currentRow_);
    current_ = new QComboBox;
    current_->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    current_->setMinimumContentsLength(8);
    current_->setToolTip(QStringLiteral("Pozitif akım elemanın 1. pininden girer. Eksi değer ters yönü gösterir."));
    g->addWidget(new QLabel(QStringLiteral("Dal")), 0, 0);
    g->addWidget(current_, 0, 1);
    connect(current_, &QComboBox::activated, this, [this](int i) {
        const QStringList key = current_->itemData(i).toString().split(u'/');
        session_->meter.currentComponent = key.value(0);
        session_->meter.currentTerminal = key.value(1).toInt();
        refresh();
    });
    box->addWidget(currentRow_);

    windowRow_ = new QWidget;
    g = grid(windowRow_);
    from_ = new ValueEdit(QStringLiteral("s"));
    to_ = new ValueEdit(QStringLiteral("s"));
    g->addWidget(new QLabel(QStringLiteral("Aralık")), 0, 0);
    g->addLayout(pair(from_, QStringLiteral("–"), to_), 0, 1);
    from_->validate = [this](double v) { return v < 0 || v >= to_->value() ? QStringLiteral("Başlangıç, bitişten küçük olmalı.") : QString(); };
    to_->validate = [this](double v) { return v <= from_->value() ? QStringLiteral("Bitiş, başlangıçtan büyük olmalı.") : QString(); };
    from_->changed = to_->changed = [this](double) {
        session_->meter.from = from_->value();
        session_->meter.to = to_->value();
        refresh();
    };
    box->addWidget(windowRow_);

    note_ = new QLabel(QStringLiteral("Bu modda devrenin bütün kaynakları kapatılır."));
    note_->setObjectName(QStringLiteral("ikincil"));
    note_->setWordWrap(true);
    box->addWidget(note_);
}

void InstrumentPanel::buildSolver(QVBoxLayout* outer)
{
    QVBoxLayout* box = section(outer, QStringLiteral("Çözücü"));
    transientRows_ = new QWidget;
    QGridLayout* g = grid(transientRows_);
    stop_ = new ValueEdit(QStringLiteral("s"));
    step_ = new ValueEdit(QStringLiteral("s"));
    stop_->setToolTip(QStringLiteral("Geçici rejim bu ana kadar hesaplanır."));
    step_->setToolTip(QStringLiteral("Çözücünün atabileceği en büyük zaman adımı."));
    g->addWidget(new QLabel(QStringLiteral("Süre")), 0, 0);
    g->addWidget(stop_, 0, 1);
    g->addWidget(new QLabel(QStringLiteral("En büyük adım")), 1, 0);
    g->addWidget(step_, 1, 1);
    initial_ = new QCheckBox(QStringLiteral("İlk koşulları kullan"));
    initial_->setToolTip(QStringLiteral("Çözüm, kondansatör ve bobinlerde yazan ilk değerlerden başlar."));
    g->addWidget(initial_, 2, 0, 1, 2);
    connect(initial_, &QCheckBox::clicked, this, [this](bool on) {
        change(QStringLiteral("İlk koşulları değiştir"), {}, [on](AnalysisSettings& a) { a.useInitialConditions = on; });
    });
    auto check = [](double stop, double step) {
        if (stop <= 0 || step <= 0) return QStringLiteral("Sıfırdan büyük olmalı.");
        if (step > stop / 10) return QStringLiteral("Adım, sürenin onda birinden büyük olamaz.");
        if (stop / step > 2e6) return QStringLiteral("2 milyondan fazla adım gerekir. Adımı büyütün.");
        return QString();
    };
    stop_->validate = [this, check](double v) { return check(v, step_->value()); };
    step_->validate = [this, check](double v) { return check(stop_->value(), v); };
    stop_->changed = [this](double v) {
        change(QStringLiteral("Süreyi değiştir"), QStringLiteral("sure"), [v](AnalysisSettings& a) { a.stopTime = v; });
    };
    step_->changed = [this](double v) {
        change(QStringLiteral("Adımı değiştir"), QStringLiteral("adim"), [v](AnalysisSettings& a) { a.maxStep = v; });
    };
    problem_ = new QLabel;
    problem_->setObjectName(QStringLiteral("hata"));
    problem_->setWordWrap(true);
    problem_->hide();
    acRows_ = buildFrequencyRows();
    sweepRows_ = buildSweepRows();
    const auto report = [this](const QString& t) {
        problem_->setText(t);
        problem_->setVisible(!t.isEmpty());
    };
    for (ValueEdit* e : {stop_, step_, from_, to_, acStart_, acStop_, acPoints_, sweep_.start, sweep_.stop, sweep_.step,
                         family_.start, family_.stop, family_.step, loadVoltage_, loadResistance_})
        e->problem = report;
    box->addWidget(transientRows_);
    box->addWidget(acRows_);
    box->addWidget(sweepRows_);
    box->addWidget(problem_);
    state_ = new QLabel;
    stamp_ = new QLabel;
    stamp_->setObjectName(QStringLiteral("ikincil"));
    stamp_->setWordWrap(true);
    box->addWidget(state_);
    box->addWidget(stamp_);
}

void InstrumentPanel::change(const QString& text, const QString& mergeKey, const std::function<void(AnalysisSettings&)>& edit)
{
    Document next = session_->doc();
    edit(next.analysis);
    session_->commit(text, next, mergeKey);
}

QComboBox* InstrumentPanel::sourceBox(QString AnalysisSettings::*field, const QString& tip)
{
    auto* b = new QComboBox;
    b->setToolTip(tip);
    b->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    b->setMinimumContentsLength(8);
    connect(b, &QComboBox::activated, this, [this, b, field](int i) {
        const QString id = b->itemData(i).toString();
        change(QStringLiteral("Giriş kaynağını değiştir"), {}, [&](AnalysisSettings& a) { a.*field = id; });
    });
    return b;
}

QWidget* InstrumentPanel::buildFrequencyRows()
{
    auto* w = new QWidget;
    QGridLayout* g = grid(w);
    acSource_ = sourceBox(&AnalysisSettings::acSource, QStringLiteral("Bu kaynağa 1 V (veya 1 A) genlik uygulanır. Bu yüzden çıkış gerilimi doğrudan kazançtır."));
    acStart_ = new ValueEdit(QStringLiteral("Hz"));
    acStop_ = new ValueEdit(QStringLiteral("Hz"));
    acPoints_ = new ValueEdit(QString());
    g->addWidget(new QLabel(QStringLiteral("Giriş")), 0, 0);
    g->addWidget(acSource_, 0, 1);
    g->addWidget(new QLabel(QStringLiteral("Bant")), 1, 0);
    g->addLayout(pair(acStart_, QStringLiteral("–"), acStop_), 1, 1);
    auto* points = new QLabel(QStringLiteral("Nokta"));
    points->setToolTip(QStringLiteral("Her dekat (frekansın on katı) için hesaplanan nokta sayısı."));
    g->addWidget(points, 2, 0);
    g->addWidget(acPoints_, 2, 1);
    auto check = [](double start, double stop) {
        if (start <= 0) return QStringLiteral("Frekans sıfırdan büyük olmalı.");
        if (stop <= start) return QStringLiteral("Bitiş, başlangıçtan büyük olmalı.");
        if (stop / start > 1e15) return QStringLiteral("Bant en çok 15 dekat olabilir.");
        return QString();
    };
    acStart_->validate = [this, check](double v) { return check(v, acStop_->value()); };
    acStop_->validate = [this, check](double v) { return check(acStart_->value(), v); };
    acPoints_->validate = [](double v) {
        return v < 1 || v > 1000 || v != std::floor(v) ? QStringLiteral("1 ile 1000 arasında tam sayı yazın.") : QString();
    };
    acStart_->changed = [this](double v) { change(QStringLiteral("Bandı değiştir"), QStringLiteral("acbas"), [v](AnalysisSettings& a) { a.acStart = v; }); };
    acStop_->changed = [this](double v) { change(QStringLiteral("Bandı değiştir"), QStringLiteral("acson"), [v](AnalysisSettings& a) { a.acStop = v; }); };
    acPoints_->changed = [this](double v) { change(QStringLiteral("Nokta sayısını değiştir"), QStringLiteral("acnokta"), [v](AnalysisSettings& a) { a.acPoints = v; }); };
    return w;
}

QWidget* InstrumentPanel::buildSweepRows()
{
    auto* w = new QWidget;
    auto* box = new QVBoxLayout(w);
    box->setContentsMargins(0, 0, 0, 0);
    box->setSpacing(6);

    auto fields = [&](const QString& name, QString AnalysisSettings::*source, double AnalysisSettings::*start, double AnalysisSettings::*stop,
                      double AnalysisSettings::*step, const QString& key, const QString& tip, int most) {
        SweepFields f;
        f.rows = new QWidget;
        QGridLayout* g = grid(f.rows);
        f.source = sourceBox(source, tip);
        f.start = new ValueEdit(QStringLiteral("V"));
        f.stop = new ValueEdit(QStringLiteral("V"));
        f.step = new ValueEdit(QStringLiteral("V"));
        g->addWidget(new QLabel(name), 0, 0);
        g->addWidget(f.source, 0, 1);
        g->addWidget(new QLabel(QStringLiteral("Aralık")), 1, 0);
        g->addLayout(pair(f.start, QStringLiteral("–"), f.stop), 1, 1);
        g->addWidget(new QLabel(QStringLiteral("Adım")), 2, 0);
        g->addWidget(f.step, 2, 1);
        auto check = [most](double from, double to, double by) {
            if (to <= from) return QStringLiteral("Bitiş, başlangıçtan büyük olmalı.");
            if (by <= 0) return QStringLiteral("Adım sıfırdan büyük olmalı.");
            if (by > to - from) return QStringLiteral("Adım, aralıktan büyük olamaz.");
            if ((to - from) / by > most) return QStringLiteral("En çok %1 adım olabilir. Adımı büyütün.").arg(most);
            return QString();
        };
        f.start->validate = [f, check](double v) { return check(v, f.stop->value(), f.step->value()); };
        f.stop->validate = [f, check](double v) { return check(f.start->value(), v, f.step->value()); };
        f.step->validate = [f, check](double v) { return check(f.start->value(), f.stop->value(), v); };
        const std::pair<ValueEdit*, double AnalysisSettings::*> edits[] = {{f.start, start}, {f.stop, stop}, {f.step, step}};
        int i = 0;
        for (const auto& [edit, field] : edits)
            edit->changed = [this, field = field, merge = key + QString::number(i++)](double v) {
                change(QStringLiteral("Tarama aralığını değiştir"), merge, [&](AnalysisSettings& a) { a.*field = v; });
            };
        box->addWidget(f.rows);
        return f;
    };
    sweep_ = fields(QStringLiteral("Taranan"), &AnalysisSettings::sweepSource, &AnalysisSettings::sweepStart, &AnalysisSettings::sweepStop,
                    &AnalysisSettings::sweepStep, QStringLiteral("tarama"), QStringLiteral("Grafiğin yatay ekseni bu kaynağın değeridir."), AnalysisSettings::kMostPoints);
    familyOn_ = new QCheckBox(QStringLiteral("Eğri ailesi"));
    familyOn_->setToolTip(QStringLiteral("İkinci bir kaynağın her değeri için ayrı eğri çizer."));
    box->addWidget(familyOn_);
    family_ = fields(QStringLiteral("2. kaynak"), &AnalysisSettings::familySource, &AnalysisSettings::familyStart, &AnalysisSettings::familyStop,
                     &AnalysisSettings::familyStep, QStringLiteral("aile"), QStringLiteral("Her değeri için ayrı eğri çizilecek kaynak."), AnalysisSettings::kMostCurves - 1);
    connect(familyOn_, &QCheckBox::clicked, this, [this](bool on) {
        change(QStringLiteral("Eğri ailesini değiştir"), {}, [on](AnalysisSettings& a) { a.family = on; });
    });

    loadOn_ = new QCheckBox(QStringLiteral("Yük doğrusu"));
    loadOn_->setToolTip(QStringLiteral("Akım grafiğine I = (E − V) / R doğrusunu ekler. Taranan kaynak gerilim olmalıdır."));
    box->addWidget(loadOn_);
    loadRows_ = new QWidget;
    QGridLayout* g = grid(loadRows_);
    loadVoltage_ = new ValueEdit(QStringLiteral("V"));
    loadResistance_ = new ValueEdit(QStringLiteral("Ω"));
    g->addWidget(new QLabel(QStringLiteral("E, R")), 0, 0);
    g->addLayout(pair(loadVoltage_, QString(), loadResistance_), 0, 1);
    box->addWidget(loadRows_);
    connect(loadOn_, &QCheckBox::clicked, this, [this](bool on) {
        change(QStringLiteral("Yük doğrusunu değiştir"), {}, [on](AnalysisSettings& a) { a.loadLine = on; });
    });
    loadVoltage_->validate = loadResistance_->validate = [](double v) { return v <= 0 ? QStringLiteral("Sıfırdan büyük olmalı.") : QString(); };
    loadVoltage_->changed = [this](double v) { change(QStringLiteral("Yük doğrusunu değiştir"), QStringLiteral("yuke"), [v](AnalysisSettings& a) { a.loadVoltage = v; }); };
    loadResistance_->changed = [this](double v) { change(QStringLiteral("Yük doğrusunu değiştir"), QStringLiteral("yukr"), [v](AnalysisSettings& a) { a.loadResistance = v; }); };
    return w;
}

void InstrumentPanel::refreshAnalysis()
{
    const Document& doc = session_->doc();
    const AnalysisSettings& a = doc.analysis;
    transientRows_->setVisible(a.type == AnalysisSettings::Transient);
    stop_->setValue(a.stopTime);
    step_->setValue(a.maxStep);
    initial_->setChecked(a.useInitialConditions);

    const QVector<Component> sources = Library::sources(doc);
    auto fill = [&](QComboBox* b, const QString& chosen, const QString& except = {}) {
        b->clear();
        for (const Component& c : sources) {
            if (c.id == except) continue;
            b->addItem(c.refdes, c.id);
            if (c.id == chosen) b->setCurrentIndex(b->count() - 1);
        }
        b->setEnabled(b->count() > 0);
        if (b->count() == 0) b->addItem(QStringLiteral("Kaynak yok"));
    };
    const QString first = Library::sweepSource(doc), second = Library::familySource(doc);
    acRows_->setVisible(a.type == AnalysisSettings::Ac);
    if (a.type == AnalysisSettings::Ac) fill(acSource_, first);
    acStart_->setValue(a.acStart);
    acStop_->setValue(a.acStop);
    acPoints_->setValue(a.acPoints);

    sweepRows_->setVisible(a.type == AnalysisSettings::DcSweep);
    if (a.type != AnalysisSettings::DcSweep) return;
    fill(sweep_.source, first);
    fill(family_.source, second, first);
    const QString unit = Library::sourceUnit(doc, first), unit2 = Library::sourceUnit(doc, second);
    for (ValueEdit* e : {sweep_.start, sweep_.stop, sweep_.step}) e->setUnit(unit);
    for (ValueEdit* e : {family_.start, family_.stop, family_.step}) e->setUnit(unit2);
    sweep_.start->setValue(a.sweepStart);
    sweep_.stop->setValue(a.sweepStop);
    sweep_.step->setValue(a.sweepStep);
    family_.start->setValue(a.familyStart);
    family_.stop->setValue(a.familyStop);
    family_.step->setValue(a.familyStep);
    familyOn_->setChecked(a.family);
    family_.rows->setVisible(a.family);
    loadOn_->setEnabled(unit == u"V");
    loadOn_->setChecked(a.loadLine);
    loadRows_->setVisible(a.loadLine && unit == u"V");
    loadVoltage_->setValue(a.loadVoltage);
    loadResistance_->setValue(a.loadResistance);
}

void InstrumentPanel::show(Session* session)
{
    session_ = session;
    refresh();
}

void InstrumentPanel::refresh()
{
    setEnabled(session_ != nullptr);
    if (!session_) return;
    const MeterSettings& m = session_->meter;
    modes_[m.mode]->setChecked(true);
    const bool isCurrent = m.mode == MeterSettings::DcCurrent || m.mode == MeterSettings::AcCurrent;
    const bool ohm = m.mode == MeterSettings::Resistance;
    netRows_->setVisible(!isCurrent);
    currentRow_->setVisible(isCurrent);
    note_->setVisible(ohm);

    const NetMap& nets = session_->netlist().nets;
    auto name = [&](const PinRef& pin) {
        const int n = nets.netOf(pin.componentId, pin.pin);
        return n < 0 ? QStringLiteral("Şemadan seç") : nets.nets[n].name;
    };
    positive_->setText(name(m.positive));
    negative_->setText(name(m.negative));

    current_->clear();
    current_->addItem(QStringLiteral("Eleman seçin"), QString());
    for (const Component& c : session_->doc().components) {
        const auto vectors = session_->netlist().currents.value(c.id);
        for (int t = 0; t < vectors.size(); ++t) {
            current_->addItem(vectors[t].label, c.id + u'/' + QString::number(t));
            if (c.id == m.currentComponent && t == m.currentTerminal) current_->setCurrentIndex(current_->count() - 1);
        }
    }

    const SimulationResult& r = session_->result();
    const bool transient = r.ok && r.analysis.type == AnalysisSettings::Transient;
    windowRow_->setVisible(transient && !ohm);
    if (transient) {
        const bool whole = m.to <= m.from;
        from_->setValue(whole ? 0.0 : m.from);
        to_->setValue(whole ? r.axis.last() : m.to);
    }

    if (ohm) session_->measureResistance();
    const Session::MeterReading reading = session_->meterReading();
    auto* face = static_cast<MeterFace*>(face_);
    static const char16_t* const modeNames[] = {u"DC GERİLİM", u"AC GERİLİM", u"DC AKIM", u"AC AKIM", u"DİRENÇ"};
    const bool ac = m.mode == MeterSettings::AcVoltage || m.mode == MeterSettings::AcCurrent;
    face->mode = QString::fromUtf16(modeNames[m.mode]) + (ac && transient ? QStringLiteral(" (RMS)") : QString());
    face->reading = reading.text;
    face->detail = reading.detail;
    face->stale = !ohm && reading.valid && session_->state() != Session::Current;
    face->setToolTip(reading.valid ? reading.detail + QStringLiteral("\nHam değer: ") + QString::number(reading.raw, 'g', 10).replace(u'.', u',') : reading.detail);
    face->setAccessibleName(face->mode + u' ' + reading.text);
    face->update();

    refreshAnalysis();

    const Theme& t = Theme::current();
    const Session::SimState s = session_->state();
    const QColor color = s == Session::Current ? t.success : s == Session::Stale ? t.warning
                         : s == Session::Failed || s == Session::Blocked ? t.error : t.inkMuted;
    state_->setStyleSheet(QStringLiteral("color: %1; font-weight: 600;").arg(color.name()));
    state_->setText(Metin::durum(s));
    QString stamp = QStringLiteral("ngspice · ") + Metin::analiz(session_->doc().analysis.type);
    if (r.ok) {
        stamp += QStringLiteral("\nSon çözüm ") + r.finishedAt.toString(QStringLiteral("HH:mm:ss"));
        if (!r.axis.isEmpty()) stamp += QStringLiteral(", %1 nokta").arg(r.axis.size() * qMax<qsizetype>(1, r.steps.size()));
    }
    stamp_->setText(stamp);
}
