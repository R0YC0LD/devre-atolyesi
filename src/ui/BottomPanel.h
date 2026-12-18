// Alt bölme: grafik, ölçüm listesi, seçili elemanın hesabı, mesajlar, SPICE günlüğü, netlist ve ders notu.
#pragma once
#include "ui/PlotWidget.h"

#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTabWidget>
#include <QTableWidget>
#include <QTextBrowser>
#include <QToolButton>

class BottomPanel : public QTabWidget {
public:
    enum Tab { Plot, Values, Calc, Messages, LessonNote, SpiceText, Log };

    explicit BottomPanel(QWidget* parent = nullptr);

    void show(Session* session);
    void refresh();
    // Hesap sekmesinde gösterilecek eleman; boşsa seçim yoktur.
    void setSelected(const QString& componentId);
    void note(Finding::Severity severity, const QString& text);
    void forget(Session* session) { notes_.remove(session); }
    PlotWidget* plot() const { return plot_; }
    void setCollapsed(bool on);
    // Ölçüm tablosunun metni, ilk satır başlıktır. Çözüm yoksa boş döner.
    QVector<QStringList> measurements();

    std::function<void(const Finding&)> findingActivated;

private:
    void refreshMessages();
    void refreshValues();
    void refreshCalc();
    void fillValues();
    void copyValues();

    Session* session_ = nullptr;
    PlotWidget* plot_;
    QTableWidget* values_;
    QLabel* valuesNote_;
    QString valuesKey_;
    QTableWidget* messages_;
    QPushButton* goTo_;
    QPlainTextEdit* log_;
    QPlainTextEdit* netlist_;
    QTextBrowser* lesson_;
    QTextBrowser* calc_;
    QString selected_;
    QToolButton* collapse_;
    bool collapsed_ = false;
    QVector<Finding> shown_;
    QHash<Session*, QVector<Finding>> notes_;
};
