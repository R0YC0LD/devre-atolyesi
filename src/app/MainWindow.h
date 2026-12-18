#pragma once
#include "app/Kurtarma.h"
#include "app/Tercihler.h"
#include "editor/SchematicView.h"

#include <QComboBox>
#include <QLabel>
#include <QMainWindow>
#include <QTabWidget>
#include <QTimer>
#include <QToolButton>
#include <memory>
#include <vector>

class BottomPanel;
class InstrumentPanel;
class LibraryPanel;
class PropertyPanel;

class MainWindow : public QMainWindow {
public:
    MainWindow();
    ~MainWindow() override;

    // Splash kapandıktan sonra çağrılır: kurtarma, başlangıç seçenekleri.
    void begin(const QStringList& files);
    void writeRecovery();
    bool openFile(const QString& path);
    bool openExample(const QString& path);
    void newDocument();
    void applyPreferences(const Tercihler& t);

    Session* session() const;
    SchematicView* view() const;
    BottomPanel* bottom() const { return bottom_; }
    QAction* action(const char* key) const { return actions_.value(QLatin1String(key)); }

    static QImage schematicImage(SchematicView* view);
    static bool writePng(SchematicView* view, const QString& path);
    static bool writeSvg(SchematicView* view, const QString& path);
    static bool writePdf(SchematicView* view, const QString& path);

protected:
    void closeEvent(QCloseEvent* e) override;
    void resizeEvent(QResizeEvent* e) override;
    void changeEvent(QEvent* e) override;

private:
    struct Page {
        std::unique_ptr<Session> session;
        SchematicView* view = nullptr;
    };

    void buildActions();
    void buildMenus();
    void buildToolBar();
    void buildDocks();
    void buildStatusBar();
    void styleWindow();
    void refreshIcons();

    Page* page() const;
    Page& addPage(const Document& doc, const QString& path);
    void currentChanged();
    void refresh();
    void refreshUndo();
    void refreshTitles();
    void refreshToolState();
    void refreshWidth();
    bool save(Session* s, bool askPath);
    bool confirmClose(Page& p);
    bool closePage(int index);
    void exportSchematic(const QString& title, const QString& filter, const QString& suffix, bool (*write)(SchematicView*, const QString&));
    void chooseExample();
    void pickMeter(bool positive);
    void toggleTrace(const TraceSpec& spec);
    void netAction(const QString& action, int net);
    void startProbe();
    void startDifference();
    void sweepValues();
    void writeReport();
    QString suggestedPath(const QString& suffix) const;

    QMenuBar* menus_ = nullptr;
    QToolBar* tools_ = nullptr;
    QHash<QString, QAction*> actions_;
    std::vector<std::unique_ptr<Page>> pages_;
    QTabWidget* tabs_;
    LibraryPanel* library_;
    PropertyPanel* properties_;
    InstrumentPanel* instruments_;
    BottomPanel* bottom_;
    QDockWidget* left_;
    QDockWidget* right_;
    QDockWidget* lower_;
    QComboBox* analysis_;
    QMenu* recent_;
    QLabel* message_;
    QToolButton* narrow_;
    QLabel* simState_;
    QLabel* analysisState_;
    QLabel* position_;
    QLabel* zoom_;
    Tercihler preferences_;
    Kurtarma recovery_;
    QTimer recoveryTimer_;
    bool closing_ = false;
};
