#include "app/MainWindow.h"
#include "app/Ornekler.h"
#include "app/Pencereler.h"
#include "app/Rapor.h"
#include "domain/Units.h"
#include "library/Library.h"
#include "persist/ProjectFile.h"
#include "ui/BottomPanel.h"
#include "ui/Icons.h"
#include "ui/InstrumentPanel.h"
#include "ui/LibraryPanel.h"
#include "ui/Metin.h"
#include "ui/PropertyPanel.h"
#include "ui/Theme.h"

#include <QApplication>
#include <QCloseEvent>
#include <QCoreApplication>
#include <QDesktopServices>
#include <QDockWidget>
#include <QClipboard>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QMenuBar>
#include <QMessageBox>
#include <QPageLayout>
#include <QPdfWriter>
#include <QSaveFile>
#include <QScrollArea>
#include <QStatusBar>
#include <QSvgGenerator>
#include <QToolBar>
#include <QUrl>
#include <QVBoxLayout>
#include <windows.h>

namespace {

// QScrollArea kendi boyutunu 24 satırla sınırlar. Yer varken içerik kaydırmasız görünsün.
struct AletKaydirma : QScrollArea {
    QSize sizeHint() const override { return widget() ? widget()->sizeHint() : QScrollArea::sizeHint(); }
    bool eventFilter(QObject* o, QEvent* e) override
    {
        if (e->type() == QEvent::LayoutRequest) updateGeometry();
        return QScrollArea::eventFilter(o, e);
    }
};

constexpr int kMinCanvas = 620;

QLabel* panelHeader(const QString& text)
{
    auto* l = new QLabel(text);
    l->setObjectName(QStringLiteral("panelBasligi"));
    l->setFixedHeight(32);
    return l;
}

void setCaptionColor(WId id, int attribute, const QColor& c)
{
    using Set = HRESULT(WINAPI*)(HWND, DWORD, LPCVOID, DWORD);
    static const Set set = [] {
        const HMODULE dwm = LoadLibraryExW(L"dwmapi.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
        return dwm ? reinterpret_cast<Set>(reinterpret_cast<void*>(GetProcAddress(dwm, "DwmSetWindowAttribute"))) : nullptr;
    }();
    const COLORREF ref = RGB(c.red(), c.green(), c.blue());
    if (set) set(reinterpret_cast<HWND>(id), DWORD(attribute), &ref, sizeof ref);
}

// Uçları boşta kalan multimetre, varsa OUT netine ve toprağa bağlanır.
void defaultProbes(Session* s)
{
    const NetMap& nets = s->netlist().nets;
    auto attach = [&](PinRef& pin, auto matches) {
        if (nets.netOf(pin.componentId, pin.pin) >= 0) return;
        for (const Net& n : nets.nets)
            if (matches(n) && !n.pins.isEmpty()) pin = n.pins.first();
    };
    attach(s->meter.positive, [](const Net& n) { return n.name == u"OUT"; });
    attach(s->meter.negative, [](const Net& n) { return n.ground; });
}

}

MainWindow::MainWindow() : preferences_(Tercihler::oku())
{
    setMinimumSize(1024, 640);
    setDockOptions(AnimatedDocks | AllowNestedDocks);
    setCorner(Qt::BottomLeftCorner, Qt::LeftDockWidgetArea);
    setCorner(Qt::BottomRightCorner, Qt::RightDockWidgetArea);
    setAcceptDrops(false);

    tabs_ = new QTabWidget;
    tabs_->setDocumentMode(true);
    tabs_->setTabsClosable(true);
    tabs_->setMovable(false);
    tabs_->setTabBarAutoHide(true);
    setCentralWidget(tabs_);
    connect(tabs_, &QTabWidget::currentChanged, this, [this](int) { if (!closing_) currentChanged(); });
    connect(tabs_, &QTabWidget::tabCloseRequested, this, [this](int i) { closePage(i); });

    buildActions();
    buildToolBar();
    buildDocks();
    buildMenus();
    // Menü ve araçlar tek satırdadır, tuvale yer kalır.
    auto* strip = new QWidget;
    strip->setObjectName(QStringLiteral("ustSerit"));
    strip->setAttribute(Qt::WA_StyledBackground);
    strip->setFixedHeight(36);
    auto* row = new QHBoxLayout(strip);
    row->setContentsMargins(0, 0, 0, 0);
    row->setSpacing(0);
    menus_->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Preferred);
    row->addWidget(menus_, 0, Qt::AlignVCenter);
    row->addWidget(tools_, 1);
    setMenuWidget(strip);
    buildStatusBar();
    connect(&recoveryTimer_, &QTimer::timeout, this, [this] { writeRecovery(); });
    applyPreferences(preferences_);

    resize(1366, 728);
    resizeDocks({left_, right_}, {262, 250}, Qt::Horizontal);
    resizeDocks({lower_}, {210}, Qt::Vertical);
    const QSettings& s = Tercihler::depo();
    restoreGeometry(s.value(QStringLiteral("pencere")).toByteArray());
    restoreState(s.value(QStringLiteral("yerlesim2")).toByteArray());
    instruments_->setOpenSections(s.value(QStringLiteral("acikAletler"), 3).toInt());
    newDocument();
}

MainWindow::~MainWindow() { closing_ = true; }

void MainWindow::buildActions()
{
    auto add = [this](const char* key, std::function<void()> run, bool checkable = false) {
        const Metin::Komut& k = Metin::komut(key);
        auto* a = new QAction(QString::fromUtf16(k.ad), this);
        if (*k.kisayol) a->setShortcut(QKeySequence(QString::fromLatin1(k.kisayol)));
        const QString tip = QString::fromUtf16(k.aciklama);
        a->setStatusTip(tip);
        a->setToolTip(QStringLiteral("%1%2\n%3").arg(a->text().remove(u'…'), *k.kisayol ? QStringLiteral(" (%1)").arg(QLatin1String(k.kisayol)) : QString(), tip));
        a->setCheckable(checkable);
        connect(a, &QAction::triggered, this, [run = std::move(run)] { run(); });
        addAction(a);
        actions_[QLatin1String(key)] = a;
        return a;
    };
    auto redraw = [this] {
        for (const auto& p : pages_) p->view->rebuild();
    };

    add("yeni", [this] { newDocument(); });
    add("ac", [this] {
        const QString path = QFileDialog::getOpenFileName(this, QStringLiteral("Proje aç"), {}, Metin::kDosyaSuzgeci);
        if (!path.isEmpty()) openFile(path);
    });
    add("ornekler", [this] { chooseExample(); });
    add("kaydet", [this] { save(session(), false); });
    add("farkli", [this] { save(session(), true); });
    add("png", [this] { exportSchematic(QStringLiteral("PNG olarak kaydet"), QStringLiteral("PNG görseli (*.png)"), QStringLiteral("png"), writePng); });
    add("svg", [this] { exportSchematic(QStringLiteral("SVG olarak kaydet"), QStringLiteral("SVG çizimi (*.svg)"), QStringLiteral("svg"), writeSvg); });
    add("pdf", [this] { exportSchematic(QStringLiteral("PDF olarak kaydet"), QStringLiteral("PDF belgesi (*.pdf)"), QStringLiteral("pdf"), writePdf); });
    auto writeText = [this](const QString& title, const QString& filter, const QString& suffix, const QByteArray& data) {
        const QString path = QFileDialog::getSaveFileName(this, title, suggestedPath(suffix), filter);
        if (path.isEmpty()) return;
        QSaveFile f(path);
        if (f.open(QIODevice::WriteOnly) && f.write(data) == data.size() && f.commit()) message_->setText(QStringLiteral("Kaydedildi: ") + QFileInfo(path).fileName());
        else QMessageBox::warning(this, QStringLiteral("Kaydedilemedi"), f.errorString());
    };
    add("spice", [=] { writeText(QStringLiteral("Netlisti kaydet"), QStringLiteral("SPICE netlisti (*.cir)"), QStringLiteral("cir"), session()->netlist().text.toUtf8()); });
    add("rapor", [this] { writeReport(); });
    add("semapano", [this] {
        QApplication::clipboard()->setImage(schematicImage(view()));
        message_->setText(QStringLiteral("Şema panoya kopyalandı"));
    });
    add("grafikpano", [this] {
        const QImage image = PlotWidget::image(session(), {900, 380}, 2);
        if (image.isNull()) return;
        QApplication::clipboard()->setImage(image);
        message_->setText(QStringLiteral("Grafik panoya kopyalandı"));
    });
    add("sekmekapat", [this] { closePage(tabs_->currentIndex()); });
    add("cikis", [this] { close(); });

    add("gerial", [this] {
        QUndoStack& u = session()->undoStack();
        const QString what = u.undoText();
        u.undo();
        if (!what.isEmpty()) message_->setText(QStringLiteral("Geri alındı: ") + what);
    });
    add("yinele", [this] {
        QUndoStack& u = session()->undoStack();
        const QString what = u.redoText();
        u.redo();
        if (!what.isEmpty()) message_->setText(QStringLiteral("Yinelendi: ") + what);
    });
    add("sil", [this] { view()->deleteSelected(); });
    add("dondur", [this] { view()->rotateSelected(); });
    add("aynala", [this] { view()->mirrorSelected(); });
    add("kes", [this] {
        view()->copySelected();
        view()->deleteSelected();
    });
    add("kopyala", [this] { view()->copySelected(); });
    add("yapistir", [this] { view()->paste(); });
    add("cogalt", [this] { view()->duplicateSelected(); });
    add("tumu", [this] { view()->selectAll(); });
    add("ozellik", [this] {
        right_->show();
        properties_->focusFirstField();
    });

    add("yakin", [this] { view()->zoomBy(1.2); });
    add("uzak", [this] { view()->zoomBy(1 / 1.2); });
    add("sigdir", [this] { view()->zoomToFit(); });
    add("yuzde", [this] { view()->resetZoom(); });
    add("izgara", [=] { SchematicView::gridVisible = action("izgara")->isChecked(); redraw(); }, true)->setChecked(SchematicView::gridVisible);
    add("oturt", [=] { SchematicView::snapEnabled = action("oturt")->isChecked(); }, true)->setChecked(SchematicView::snapEnabled);
    add("gerilimler", [=] { SchematicView::showVoltages = action("gerilimler")->isChecked(); redraw(); }, true)->setChecked(SchematicView::showVoltages);
    add("akimlar", [=] { SchematicView::showCurrents = action("akimlar")->isChecked(); redraw(); }, true)->setChecked(SchematicView::showCurrents);

    add("sec", [this] { view()->setTool(SchematicView::Select); refreshToolState(); }, true);
    add("tel", [this] { view()->setTool(SchematicView::DrawWire); view()->setFocus(); refreshToolState(); }, true);
    add("bilesen", [this] { left_->show(); library_->focusSearch(); });
    add("prob", [this] { startProbe(); }, true);

    add("calistir", [this] { session()->run(); });
    add("durdur", [this] { session()->stop(); });
    add("otomatik", [this] {
        preferences_.otomatikCoz = action("otomatik")->isChecked();
        preferences_.yaz();
        for (const auto& p : pages_) p->session->autoRerun = preferences_.otomatikCoz;
    }, true);

    add("tara", [this] { sweepValues(); });
    add("fark", [this] { startDifference(); });
    add("sakla", [this] {
        const int n = property("saklama").toInt() + 1;
        setProperty("saklama", n);
        session()->keepTraces(QStringLiteral("saklanan %1").arg(n));
    });
    add("saklanansil", [this] {
        setProperty("saklama", 0);
        session()->clearKept();
    });
    add("imlec", [this] { bottom_->plot()->setCursorsVisible(action("imlec")->isChecked()); }, true);
    add("grafiksigdir", [this] { bottom_->plot()->zoomAll(); });
    add("izleritemizle", [this] {
        Document next = session()->doc();
        next.traces.clear();
        session()->commit(QStringLiteral("İzleri kaldır"), next);
    });
    add("csv", [=] {
        if (!bottom_->plot()->hasData()) return;
        if (session()->state() != Session::Current) bottom_->note(Finding::Warning, QStringLiteral("CSV dosyasına yazılan grafik güncel devreye ait değil."));
        writeText(QStringLiteral("Grafiği CSV olarak kaydet"), QStringLiteral("CSV tablosu (*.csv)"), QStringLiteral("csv"), PlotWidget::csv(*session()));
    });
    add("modeller", [this] { ModelPenceresi(session(), {}, this).exec(); });
    add("iceal", [this] {
        ModelPenceresi w(session(), {}, this);
        w.show();
        w.iceAl();
        w.exec();
    });
    add("ayarlar", [this] {
        AyarPenceresi w(preferences_, this);
        if (w.exec() != QDialog::Accepted) return;
        w.tercihler().yaz();
        applyPreferences(w.tercihler());
    });
    add("kisayollar", [this] { KisayolPenceresi(this).exec(); });
    add("kilavuz", [this] {
        const QString path = QCoreApplication::applicationDirPath() + QStringLiteral("/KULLANIM-KILAVUZU.md");
        if (!QFileInfo::exists(path) || !QDesktopServices::openUrl(QUrl::fromLocalFile(path)))
            QMessageBox::information(this, QStringLiteral("Kullanım kılavuzu"), QStringLiteral("Kılavuz açılamadı: ") + path);
    });
    add("hakkinda", [this] { HakkindaPenceresi(this).exec(); });
}

void MainWindow::buildMenus()
{
    menus_ = new QMenuBar;
    auto menu = [this](const QString& name, std::initializer_list<const char*> keys) {
        QMenu* m = menus_->addMenu(name);
        m->setToolTipsVisible(false);
        for (const char* k : keys) *k ? m->addAction(action(k)) : (void)m->addSeparator();
        return m;
    };
    QMenu* file = menu(QStringLiteral("&Dosya"), {"yeni", "ac", "ornekler"});
    recent_ = file->addMenu(QStringLiteral("Son projeler"));
    connect(recent_, &QMenu::aboutToShow, this, [this] {
        recent_->clear();
        for (const QString& path : Tercihler::sonDosyalar())
            recent_->addAction(QFileInfo(path).completeBaseName(), this, [this, path] { openFile(path); })->setStatusTip(path);
        if (recent_->isEmpty()) recent_->addAction(QStringLiteral("Henüz kayıtlı proje yok"))->setEnabled(false);
    });
    file->addSeparator();
    file->addActions({action("kaydet"), action("farkli")});
    QMenu* out = file->addMenu(QStringLiteral("Dışa aktar"));
    out->addActions({action("png"), action("svg"), action("pdf"), action("spice"), action("csv")});
    file->addActions({action("rapor")});
    file->addSeparator();
    file->addActions({action("sekmekapat"), action("cikis")});

    menu(QStringLiteral("D&üzen"), {"gerial", "yinele", "", "kes", "kopyala", "yapistir", "cogalt", "sil", "tumu", "", "semapano", "", "dondur", "aynala", "", "ozellik"});
    QMenu* look = menu(QStringLiteral("&Görünüm"), {"yakin", "uzak", "sigdir", "yuzde", "", "izgara", "oturt", "gerilimler", "akimlar", ""});
    look->addActions({left_->toggleViewAction(), right_->toggleViewAction(), lower_->toggleViewAction()});
    menu(QStringLiteral("&Araçlar"), {"sec", "tel", "bilesen", "prob", "fark", "", "ayarlar"});
    menu(QStringLiteral("&Simülasyon"), {"calistir", "durdur", "tara", "", "otomatik"});
    menu(QStringLiteral("G&rafik"), {"imlec", "grafiksigdir", "", "sakla", "saklanansil", "fark", "izleritemizle", "", "grafikpano", "csv"});
    menu(QStringLiteral("&Kütüphane"), {"modeller", "iceal", "", "ornekler"});
    menu(QStringLiteral("&Yardım"), {"kilavuz", "kisayollar", "", "hakkinda"});
}

void MainWindow::buildToolBar()
{
    QToolBar* bar = tools_ = new QToolBar(QStringLiteral("Araç çubuğu"));
    bar->setObjectName(QStringLiteral("aracCubugu"));
    bar->setIconSize({18, 18});
    bar->setContextMenuPolicy(Qt::PreventContextMenu);
    auto put = [&](const char* key, bool text = false) {
        bar->addAction(action(key));
        auto* b = static_cast<QToolButton*>(bar->widgetForAction(action(key)));
        b->setToolButtonStyle(text ? Qt::ToolButtonTextBesideIcon : Qt::ToolButtonIconOnly);
        return b;
    };
    bar->addSeparator();
    put("calistir", true)->setObjectName(QStringLiteral("calistir"));
    put("durdur");
    analysis_ = new QComboBox;
    for (auto t : {AnalysisSettings::OperatingPoint, AnalysisSettings::Transient, AnalysisSettings::Ac, AnalysisSettings::DcSweep})
        analysis_->addItem(Metin::analiz(t));
    analysis_->setToolTip(QStringLiteral("Analiz türü. Ayarları sağdaki Çözücü bölümündedir."));
    analysis_->setAccessibleName(QStringLiteral("Analiz türü"));
    analysis_->setFixedHeight(26);
    bar->addWidget(analysis_);
    connect(analysis_, &QComboBox::activated, this, [this](int i) {
        if (session()->doc().analysis.type == i) return;
        Document next = session()->doc();
        next.analysis.type = AnalysisSettings::Type(i);
        session()->commit(QStringLiteral("Analiz türünü değiştir"), next);
        bottom_->setCurrentIndex(i == AnalysisSettings::OperatingPoint ? BottomPanel::Values : BottomPanel::Plot);
    });
    bar->addSeparator();
    for (const char* key : {"sec", "tel", "prob", "dondur", "aynala", "sil"}) put(key);
    bar->addSeparator();
    for (const char* key : {"gerial", "yinele", "kaydet"}) put(key);
    bar->addSeparator();
    for (const char* key : {"sigdir", "gerilimler"}) put(key);
}

void MainWindow::buildDocks()
{
    auto dock = [this](const QString& title, const char* name, QWidget* body, Qt::DockWidgetArea area, bool header) {
        auto* d = new QDockWidget(title, this);
        d->setObjectName(QLatin1String(name));
        d->setFeatures(QDockWidget::DockWidgetClosable | QDockWidget::DockWidgetMovable);
        d->setTitleBarWidget(header ? static_cast<QWidget*>(panelHeader(title)) : new QWidget);
        d->setWidget(body);
        addDockWidget(area, d);
        return d;
    };
    library_ = new LibraryPanel;
    library_->setMinimumWidth(170);
    left_ = dock(QStringLiteral("Bileşen kütüphanesi"), "kutuphaneBolmesi", library_, Qt::LeftDockWidgetArea, true);
    library_->partChosen = [this](const QString& id) {
        view()->setTool(SchematicView::Place, id);
        view()->setFocus();
        refreshToolState();
    };
    library_->exampleChosen = [this](const QString& path) { openExample(path); };

    auto* side = new QWidget;
    side->setMinimumWidth(232);
    auto* box = new QVBoxLayout(side);
    box->setContentsMargins(0, 0, 0, 0);
    box->setSpacing(0);
    properties_ = new PropertyPanel;
    instruments_ = new InstrumentPanel;
    box->addWidget(properties_, 1);
    // Uzun çözücü ayarları dar pencerede kayar, özellikler görünür kalır.
    auto* scroll = new AletKaydirma;
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setWidgetResizable(true);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Maximum);
    scroll->setWidget(instruments_);
    box->addWidget(scroll);
    right_ = dock(QStringLiteral("Özellikler"), "ozellikBolmesi", side, Qt::RightDockWidgetArea, true);
    properties_->modelInfoRequested = [this](const QString& m) { ModelPenceresi(session(), m, this).exec(); };
    properties_->calcRequested = [this] {
        bottom_->setCollapsed(false);
        bottom_->setCurrentIndex(BottomPanel::Calc);
        if (lower_->height() < height() * 2 / 5) resizeDocks({lower_}, {height() * 2 / 5}, Qt::Vertical);
    };
    instruments_->pickRequested = [this](bool positive) { pickMeter(positive); };

    bottom_ = new BottomPanel;
    lower_ = dock(QStringLiteral("Grafik ve mesajlar"), "altBolme", bottom_, Qt::BottomDockWidgetArea, false);
    bottom_->findingActivated = [this](const Finding& f) { view()->showFinding(f); };
}

void MainWindow::buildStatusBar()
{
    statusBar()->setSizeGripEnabled(false);
    statusBar()->setFixedHeight(28);
    message_ = new QLabel;
    message_->setTextFormat(Qt::PlainText);
    statusBar()->addWidget(message_, 1);
    narrow_ = new QToolButton;
    narrow_->setText(QStringLiteral("Çizim alanı dar. Yan panelleri daralt"));
    narrow_->hide();
    connect(narrow_, &QToolButton::clicked, this, [this] { resizeDocks({left_, right_}, {170, 232}, Qt::Horizontal); });
    simState_ = new QLabel;
    analysisState_ = new QLabel;
    position_ = new QLabel;
    position_->setMinimumWidth(112);
    zoom_ = new QLabel;
    zoom_->setMinimumWidth(52);
    for (QWidget* w : {static_cast<QWidget*>(narrow_), static_cast<QWidget*>(simState_), static_cast<QWidget*>(analysisState_),
                       static_cast<QWidget*>(position_), static_cast<QWidget*>(zoom_)})
        statusBar()->addPermanentWidget(w);
}

void MainWindow::refreshIcons()
{
    const Theme& t = Theme::current();
    const QPair<const char*, Icons::Id> map[] = {
        {"yeni", Icons::New}, {"ac", Icons::Open}, {"kaydet", Icons::Save}, {"gerial", Icons::Undo}, {"yinele", Icons::Redo},
        {"sec", Icons::Select}, {"tel", Icons::WireTool}, {"bilesen", Icons::Part}, {"prob", Icons::Probe}, {"durdur", Icons::Stop},
        {"yakin", Icons::ZoomIn}, {"uzak", Icons::ZoomOut}, {"sigdir", Icons::ZoomFit}, {"dondur", Icons::Rotate}, {"aynala", Icons::Mirror},
        {"sil", Icons::Delete}, {"imlec", Icons::Cursor}, {"csv", Icons::Csv}, {"gerilimler", Icons::Volts}};
    for (const auto& [key, id] : map) action(key)->setIcon(Icons::get(id, t.ink));
    action("calistir")->setIcon(Icons::get(Icons::Run, t.accentText));
}

void MainWindow::styleWindow()
{
    const Theme& t = Theme::current();
    setCaptionColor(winId(), 35, t.titlebar);
    setCaptionColor(winId(), 36, t.titlebarText);
}

void MainWindow::applyPreferences(const Tercihler& t)
{
    preferences_ = t;
    Theme::setDark(t.koyuMu());
    qApp->setPalette(Theme::palette());
    qApp->setStyleSheet(Theme::styleSheet());
    styleWindow();
    refreshIcons();
    library_->refreshIcons();
    action("otomatik")->setChecked(t.otomatikCoz);
    for (const auto& p : pages_) {
        p->session->autoRerun = t.otomatikCoz;
        p->view->rebuild();
    }
    if (t.kurtarmaSaniye > 0) recoveryTimer_.start(t.kurtarmaSaniye * 1000);
    else recoveryTimer_.stop();
    if (page()) refresh();
}

MainWindow::Page* MainWindow::page() const
{
    const int i = tabs_->currentIndex();
    return i >= 0 && i < int(pages_.size()) ? pages_[size_t(i)].get() : nullptr;
}

Session* MainWindow::session() const { return page() ? page()->session.get() : nullptr; }
SchematicView* MainWindow::view() const { return page() ? page()->view : nullptr; }

MainWindow::Page& MainWindow::addPage(const Document& doc, const QString& path)
{
    auto owned = std::make_unique<Page>();
    Page* p = owned.get();
    p->session = std::make_unique<Session>();
    Session* s = p->session.get();
    s->reset(doc, path);
    s->autoRerun = preferences_.otomatikCoz;
    s->recoveryFile = recovery_.yeniDosya();
    defaultProbes(s);

    p->view = new SchematicView(s);
    SchematicView* v = p->view;
    s->documentChanged = [this, s, v] {
        defaultProbes(s);
        v->rebuild();
        if (s == session()) refresh();
        refreshTitles();
    };
    s->simulationChanged = [this, s, v] {
        v->rebuild();
        if (s == session()) refresh();
    };
    // documentChanged geri alma yığını güncellenmeden gelir, düğme durumları bu yüzden ayrıca yenilenir.
    auto undoChanged = [this, s] {
        if (closing_ || s != session()) return;
        refreshUndo();
        refreshTitles();
    };
    connect(&s->undoStack(), &QUndoStack::indexChanged, v, undoChanged);
    connect(&s->undoStack(), &QUndoStack::cleanChanged, v, undoChanged);
    v->selectionChanged = [this, s, v] {
        if (s != session()) return;
        properties_->show(s, v->selection());
        bottom_->setSelected(v->selection().size() == 1 ? *v->selection().begin() : QString());
    };
    v->toolChanged = [this] { if (page()) refreshToolState(); };
    v->cursorMoved = [this](QPointF at) {
        position_->setText(QStringLiteral("X %1  Y %2").arg(int(std::lround(at.x() / kGrid))).arg(int(std::lround(at.y() / kGrid))));
    };
    v->zoomChanged = [this, v] { zoom_->setText(QStringLiteral("%%1").arg(int(std::lround(v->zoom() * 100)))); };
    v->message = [this](const QString& m) {
        message_->setText(m);
        if (m.isEmpty()) refreshTitles();
    };
    v->editRequested = [this] { action("ozellik")->trigger(); };
    v->netAction = [this](const QString& a, int net) { netAction(a, net); };
    v->traceToggled = [this](const TraceSpec& t) { toggleTrace(t); };
    pages_.push_back(std::move(owned));
    const int index = tabs_->addTab(v, QString());
    tabs_->setCurrentIndex(index);
    currentChanged();
    QTimer::singleShot(0, v, [v] { v->zoomToFit(); });
    v->setFocus();
    return *p;
}

void MainWindow::newDocument()
{
    Document d;
    d.title = QStringLiteral("Adsız devre");
    addPage(d, {});
}

bool MainWindow::openFile(const QString& path)
{
    const QString full = QFileInfo(path).absoluteFilePath();
    for (size_t i = 0; i < pages_.size(); ++i)
        if (!pages_[i]->session->path.isEmpty() && QFileInfo(pages_[i]->session->path) == QFileInfo(full)) {
            tabs_->setCurrentIndex(int(i));
            return true;
        }
    QString error;
    QStringList warnings;
    const auto doc = ProjectFile::load(full, &error, &warnings);
    if (!doc) {
        QMessageBox::warning(this, QStringLiteral("Proje açılamadı"), QFileInfo(full).fileName() + QStringLiteral("\n\n") + error);
        return false;
    }
    Page* first = page();
    const bool replace = first && pages_.size() == 1 && first->session->path.isEmpty() && !first->session->modified() && first->session->doc().components.isEmpty();
    addPage(*doc, full);
    if (replace) closePage(0);
    for (const QString& w : warnings) bottom_->note(Finding::Warning, w);
    if (!warnings.isEmpty()) bottom_->setCurrentIndex(BottomPanel::Messages);
    Tercihler::sonDosyaEkle(full);
    return true;
}

bool MainWindow::openExample(const QString& path)
{
    QString error;
    QStringList warnings;
    const auto doc = ProjectFile::load(path, &error, &warnings);
    if (!doc) {
        QMessageBox::warning(this, QStringLiteral("Örnek açılamadı"), error);
        return false;
    }
    // Örnek dosyası program klasöründe kalır; kullanıcı kaydederken yeni yer seçer.
    const bool replace = pages_.size() == 1 && session()->path.isEmpty() && !session()->modified() && session()->doc().components.isEmpty();
    addPage(*doc, {});
    if (replace) closePage(0);
    bottom_->setCollapsed(false);
    bottom_->setCurrentIndex(doc->analysis.type == AnalysisSettings::OperatingPoint ? BottomPanel::Values : BottomPanel::Plot);
    return true;
}

void MainWindow::currentChanged()
{
    if (!page()) return;
    bottom_->show(session());
    instruments_->show(session());
    properties_->show(session(), view()->selection());
    bottom_->setSelected(view()->selection().size() == 1 ? *view()->selection().begin() : QString());
    message_->clear();
    if (view()->zoomChanged) view()->zoomChanged();
    refresh();
    refreshToolState();
}

// Menüde neyin geri alınacağı yazar: "Geri al: R1 değerini değiştir".
void MainWindow::refreshUndo()
{
    const QUndoStack& u = session()->undoStack();
    const QPair<const char*, QString> items[] = {{"gerial", u.undoText()}, {"yinele", u.redoText()}};
    for (const auto& [key, what] : items) {
        QAction* a = action(key);
        const QString base = QString::fromUtf16(Metin::komut(key).ad);
        a->setEnabled(key == items[0].first ? u.canUndo() : u.canRedo());
        a->setText(what.isEmpty() ? base : QStringLiteral("%1: %2").arg(base, what));
        a->setToolTip(QStringLiteral("%1 (%2)").arg(a->text(), QLatin1String(Metin::komut(key).kisayol)));
    }
}

void MainWindow::refresh()
{
    Session* s = session();
    const Session::SimState state = s->state();
    refreshUndo();
    action("durdur")->setEnabled(state == Session::Running);
    action("calistir")->setEnabled(state != Session::Running);
    analysis_->setCurrentIndex(s->doc().analysis.type);
    analysisState_->setText(Metin::analiz(s->doc().analysis.type));

    const Theme& t = Theme::current();
    const QColor color = state == Session::Current ? t.success : state == Session::Stale ? t.warning
                         : state == Session::Failed || state == Session::Blocked ? t.error : t.inkMuted;
    QString text = Metin::durum(state);
    if (s->sweeping()) text = s->sweepText();
    else if (state == Session::Running && s->progress() > 0) text += QStringLiteral(" %%1").arg(int(s->progress()));
    simState_->setText(QStringLiteral("<span style='color:%1'>■</span> %2").arg(color.name(), text));
    properties_->refresh();
    instruments_->refresh();
    bottom_->refresh();
    const bool data = bottom_->plot()->hasData();
    action("csv")->setEnabled(data);
    action("imlec")->setEnabled(data);
    action("grafikpano")->setEnabled(data);
    action("sakla")->setEnabled(data && state == Session::Current && s->result().steps.isEmpty());
    action("saklanansil")->setEnabled(s->hasKept());
    action("tara")->setEnabled(!s->sweeping());
    action("izleritemizle")->setEnabled(!s->doc().traces.isEmpty());
    refreshTitles();
    if (state == Session::Blocked || state == Session::Failed)
        if (property("sonHata").toInt() != s->revision()) {
            setProperty("sonHata", s->revision());
            bottom_->setCurrentIndex(BottomPanel::Messages);
        }
}

void MainWindow::refreshTitles()
{
    if (!page()) return;
    for (size_t i = 0; i < pages_.size(); ++i) {
        const Session* s = pages_[i]->session.get();
        tabs_->setTabText(int(i), s->displayName() + (s->modified() ? QStringLiteral(" *") : QString()));
        tabs_->setTabToolTip(int(i), s->path);
    }
    const Session* s = session();
    setWindowTitle(QStringLiteral("%1%2 - %3 · %4").arg(s->displayName(), s->modified() ? QStringLiteral(" *") : QString(), Metin::kUygulama, Metin::kProje));
    if (view()->tool() == SchematicView::Select && !message_->text().startsWith(u"Net:") && !message_->text().startsWith(u"Kaydedildi"))
        message_->setText(s->modified() ? QStringLiteral("Değişiklikler kaydedilmedi") : QStringLiteral("Hazır"));
}

void MainWindow::refreshToolState()
{
    const SchematicView::Tool t = view()->tool();
    action("sec")->setChecked(t == SchematicView::Select);
    action("tel")->setChecked(t == SchematicView::DrawWire);
    action("prob")->setChecked(t == SchematicView::PickNet);
    if (t == SchematicView::Select) refreshTitles();
}

void MainWindow::refreshWidth()
{
    const bool tight = tabs_->width() < kMinCanvas && left_->isVisible() && right_->isVisible() && left_->width() + right_->width() > 170 + 232 + 4;
    narrow_->setVisible(tight);
}

void MainWindow::resizeEvent(QResizeEvent* e)
{
    QMainWindow::resizeEvent(e);
    QTimer::singleShot(0, this, [this] { refreshWidth(); });
}

void MainWindow::changeEvent(QEvent* e)
{
    QMainWindow::changeEvent(e);
    if (e->type() == QEvent::WinIdChange) styleWindow();
}

void MainWindow::startProbe()
{
    view()->pickNet(QStringLiteral("Grafiğe eklenecek teli veya pini tıklayın."), [this](int net) { netAction(QStringLiteral("iz"), net); });
    refreshToolState();
}

void MainWindow::startDifference()
{
    view()->pickNet(QStringLiteral("Artı uç için bir tel veya pin tıklayın."), [this](int plus) {
        Session* s = session();
        if (plus < 0 || s->netlist().nets.nets[plus].pins.isEmpty()) return;
        const PinRef a = s->netlist().nets.nets[plus].pins.first();
        QTimer::singleShot(0, this, [this, a] {
            view()->pickNet(QStringLiteral("Eksi uç için bir tel veya pin tıklayın."), [this, a](int minus) {
                Session* s = session();
                if (minus < 0 || s->netlist().nets.nets[minus].pins.isEmpty()) return;
                const PinRef b = s->netlist().nets.nets[minus].pins.first();
                toggleTrace({TraceSpec::Difference, a.componentId, a.pin, b.componentId, b.pin});
            });
            refreshToolState();
        });
    });
    refreshToolState();
}

void MainWindow::sweepValues()
{
    const QSet<QString> selected = view()->selection();
    TaramaPenceresi w(session(), selected.size() == 1 ? *selected.begin() : QString(), this);
    if (w.exec() != QDialog::Accepted) return;
    session()->sweepFinished = [this](const QString& error) {
        if (!error.isEmpty()) bottom_->note(Finding::Error, QStringLiteral("Değer tarama durdu. ") + error);
    };
    bottom_->setCollapsed(false);
    bottom_->setCurrentIndex(BottomPanel::Plot);
    if (const QString error = session()->startSweep(w.eleman(), w.ozellik(), w.degerler()); !error.isEmpty())
        QMessageBox::information(this, QStringLiteral("Değer tara"), error);
}

void MainWindow::writeReport()
{
    RaporPenceresi w(session(), this);
    if (w.exec() != QDialog::Accepted) return;
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("Raporu kaydet"), suggestedPath(QStringLiteral("rapor.pdf")), QStringLiteral("PDF belgesi (*.pdf)"));
    if (path.isEmpty()) return;
    if (session()->result().ok && session()->state() != Session::Current)
        bottom_->note(Finding::Warning, QStringLiteral("Rapordaki ölçümler güncel devreye ait değil."));
    const Rapor::Icerik icerik{w.hazirlayan(), w.yorum(), schematicImage(view()), bottom_->measurements()};
    if (Rapor::yaz(session(), icerik, path)) message_->setText(QStringLiteral("Kaydedildi: ") + QFileInfo(path).fileName());
    else QMessageBox::warning(this, QStringLiteral("Kaydedilemedi"), QStringLiteral("Dosya yazılamadı: ") + path);
}

void MainWindow::pickMeter(bool positive)
{
    view()->pickNet(positive ? QStringLiteral("Multimetrenin + ucu için bir tel veya pin tıklayın.")
                             : QStringLiteral("Multimetrenin − ucu için bir tel veya pin tıklayın."),
                    [this, positive](int net) { netAction(positive ? QStringLiteral("arti") : QStringLiteral("eksi"), net); });
    refreshToolState();
}

void MainWindow::toggleTrace(const TraceSpec& spec)
{
    session()->toggleTrace(spec);
    bottom_->setCollapsed(false);
    bottom_->setCurrentIndex(BottomPanel::Plot);
}

void MainWindow::netAction(const QString& what, int net)
{
    Session* s = session();
    if (net < 0 || s->netlist().nets.nets[net].pins.isEmpty()) return;
    const PinRef pin = s->netlist().nets.nets[net].pins.first();
    if (what == u"iz") {
        TraceSpec spec;
        spec.componentId = pin.componentId;
        spec.pin = pin.pin;
        for (const TraceSpec& t : s->doc().traces)
            if (t.kind == TraceSpec::Voltage && s->netlist().nets.netOf(t.componentId, t.pin) == net) spec = t;
        toggleTrace(spec);
    } else {
        (what == u"arti" ? s->meter.positive : s->meter.negative) = pin;
        instruments_->refresh();
    }
}

QString MainWindow::suggestedPath(const QString& suffix) const
{
    const Session* s = session();
    const QString dir = s->path.isEmpty() ? QString() : QFileInfo(s->path).absolutePath() + u'/';
    return dir + s->displayName() + u'.' + suffix;
}

bool MainWindow::save(Session* s, bool askPath)
{
    QString path = s->path;
    if (path.isEmpty() || askPath) {
        path = QFileDialog::getSaveFileName(this, QStringLiteral("Projeyi kaydet"), suggestedPath(QStringLiteral("devreatolyesi")), Metin::kDosyaSuzgeci);
        if (path.isEmpty()) return false;
        if (QFileInfo(path).suffix().isEmpty()) path += QStringLiteral(".devreatolyesi");
    }
    QString error;
    if (!ProjectFile::save(s->doc(), path, &error)) {
        QMessageBox::warning(this, QStringLiteral("Kaydedilemedi"), error);
        return false;
    }
    s->path = path;
    s->recovered = false;
    s->undoStack().setClean();
    QFile::remove(s->recoveryFile);
    Tercihler::sonDosyaEkle(QFileInfo(path).absoluteFilePath());
    message_->setText(QStringLiteral("Kaydedildi: ") + QFileInfo(path).fileName());
    refreshTitles();
    view()->viewport()->update();
    return true;
}

bool MainWindow::confirmClose(Page& p)
{
    if (!p.session->modified()) return true;
    for (size_t i = 0; i < pages_.size(); ++i)
        if (pages_[i].get() == &p) tabs_->setCurrentIndex(int(i));
    QMessageBox box(QMessageBox::NoIcon, Metin::kUygulama, QStringLiteral("\"%1\" projesindeki değişiklikler kaydedilsin mi?").arg(p.session->displayName()),
                    QMessageBox::NoButton, this);
    auto* yes = box.addButton(QStringLiteral("Kaydet"), QMessageBox::AcceptRole);
    auto* no = box.addButton(QStringLiteral("Kaydetme"), QMessageBox::DestructiveRole);
    box.addButton(QStringLiteral("Vazgeç"), QMessageBox::RejectRole);
    box.setDefaultButton(yes);
    box.exec();
    if (box.clickedButton() == yes) return save(p.session.get(), false);
    return box.clickedButton() == no;
}

bool MainWindow::closePage(int index)
{
    if (index < 0 || index >= int(pages_.size()) || !confirmClose(*pages_[size_t(index)])) return false;
    if (pages_.size() == 1) newDocument();
    closing_ = true;
    std::unique_ptr<Page> gone = std::move(pages_[size_t(index)]);
    pages_.erase(pages_.begin() + index);
    tabs_->removeTab(index);
    closing_ = false;
    gone->session->documentChanged = gone->session->simulationChanged = nullptr;
    gone->session->stop();
    QFile::remove(gone->session->recoveryFile);
    currentChanged();
    bottom_->forget(gone->session.get());
    delete gone->view;
    return true;
}

void MainWindow::closeEvent(QCloseEvent* e)
{
    for (const auto& p : pages_)
        if (!confirmClose(*p)) return e->ignore();
    QSettings& s = Tercihler::depo();
    s.setValue(QStringLiteral("pencere"), saveGeometry());
    s.setValue(QStringLiteral("yerlesim2"), saveState());
    s.setValue(QStringLiteral("acikAletler"), instruments_->openSections());
    s.sync();
    for (const auto& p : pages_) {
        p->session->documentChanged = p->session->simulationChanged = nullptr;
        p->session->stop();
    }
    recoveryTimer_.stop();
    e->accept();
}

void MainWindow::writeRecovery()
{
    for (const auto& p : pages_)
        if (p->session->modified()) recovery_.yaz(p->session->recoveryFile, p->session->doc(), p->session->path);
}

void MainWindow::begin(const QStringList& files)
{
    const auto records = recovery_.oncekiler();
    if (!records.isEmpty()) {
        QStringList names;
        for (const Kurtarma::Kayit& k : records) names << (k.belge.title.isEmpty() ? QStringLiteral("Adsız devre") : k.belge.title);
        QMessageBox box(QMessageBox::NoIcon, Metin::kUygulama,
                        QStringLiteral("Program son kullanımda beklenmedik biçimde kapandı. Kaydedilmemiş çalışma bulundu:\n\n") + names.join(u'\n'), QMessageBox::NoButton, this);
        auto* yes = box.addButton(QStringLiteral("Geri getir"), QMessageBox::AcceptRole);
        box.addButton(QStringLiteral("Sil"), QMessageBox::DestructiveRole);
        box.exec();
        if (box.clickedButton() == yes) {
            for (const Kurtarma::Kayit& k : records) addPage(k.belge, k.asilYol).session->recovered = true;
            if (!session()->doc().components.isEmpty()) closePage(0);
            writeRecovery();
            refreshTitles();
            recovery_.oncekileriSil();
            for (const QString& f : files) openFile(f);
            return;
        }
    }
    recovery_.oncekileriSil();
    bool opened = false;
    for (const QString& f : files) opened = openFile(f) || opened;
    if (opened || !preferences_.baslangicSor) return;
    const QString last = Tercihler::sonDosyalar().value(0);
    BaslangicPenceresi w(last, this);
    if (w.exec() != QDialog::Accepted) return;
    if (!w.tekrarSor()) {
        preferences_.baslangicSor = false;
        preferences_.yaz();
    }
    if (w.secim() == BaslangicPenceresi::OrnekAc) chooseExample();
    else if (w.secim() == BaslangicPenceresi::SonProje) openFile(last);
}

void MainWindow::chooseExample()
{
    OrnekPenceresi w(this);
    if (w.exec() == QDialog::Accepted && !w.dosya().isEmpty()) openExample(w.dosya());
}

void MainWindow::exportSchematic(const QString& title, const QString& filter, const QString& suffix, bool (*write)(SchematicView*, const QString&))
{
    const QString path = QFileDialog::getSaveFileName(this, title, suggestedPath(suffix), filter);
    if (path.isEmpty()) return;
    if (write(view(), path)) message_->setText(QStringLiteral("Kaydedildi: ") + QFileInfo(path).fileName());
    else QMessageBox::warning(this, QStringLiteral("Kaydedilemedi"), QStringLiteral("Dosya yazılamadı: ") + path);
}

QImage MainWindow::schematicImage(SchematicView* view)
{
    const QSizeF size = view->exportSize();
    QImage image((size * 3).toSize(), QImage::Format_RGB32);
    image.fill(Qt::white);
    image.setDotsPerMeterX(11811);
    image.setDotsPerMeterY(11811);
    QPainter p(&image);
    p.setRenderHint(QPainter::Antialiasing);
    view->renderTo(p, QRectF(QPointF(), QSizeF(image.size())));
    p.end();
    view->rebuild();
    return image;
}

bool MainWindow::writePng(SchematicView* view, const QString& path) { return schematicImage(view).save(path); }

bool MainWindow::writeSvg(SchematicView* view, const QString& path)
{
    const QSizeF size = view->exportSize();
    QSvgGenerator svg;
    svg.setFileName(path);
    svg.setSize(size.toSize());
    svg.setViewBox(QRectF(QPointF(), size));
    svg.setTitle(QStringLiteral("Devre şeması"));
    QPainter p;
    if (!p.begin(&svg)) return false;
    view->renderTo(p, QRectF(QPointF(), size));
    const bool ok = p.end();
    view->rebuild();
    return ok;
}

bool MainWindow::writePdf(SchematicView* view, const QString& path)
{
    QPdfWriter pdf(path);
    pdf.setCreator(Metin::kUygulama);
    pdf.setResolution(300);
    pdf.setPageLayout(QPageLayout(QPageSize(QPageSize::A4), QPageLayout::Landscape, QMarginsF(12, 12, 12, 12), QPageLayout::Millimeter));
    QPainter p;
    if (!p.begin(&pdf)) return false;
    QSizeF size = view->exportSize() * 2.6;
    const QSizeF sheet(pdf.width(), pdf.height());
    if (size.width() > sheet.width() || size.height() > sheet.height()) size.scale(sheet, Qt::KeepAspectRatio);
    view->renderTo(p, QRectF(QPointF((sheet.width() - size.width()) / 2, (sheet.height() - size.height()) / 2), size));
    const bool ok = p.end();
    view->rebuild();
    return ok;
}
