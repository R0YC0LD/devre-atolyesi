// Sağ bölmenin alt yarısı: dijital multimetre ve çözücü ayarları.
#pragma once
#include "editor/Session.h"

#include <QComboBox>
#include <QLabel>
#include <QPushButton>

class ValueEdit;

class InstrumentPanel : public QWidget {
public:
    explicit InstrumentPanel(QWidget* parent = nullptr);

    void show(Session* session);
    void refresh();

    // Açık bölümler: 1 multimetre, 2 çözücü.
    int openSections() const;
    void setOpenSections(int bits);

    // "positive" doğruysa + ucu, değilse − ucu için net seçilecek.
    std::function<void(bool positive)> pickRequested;

private:
    class QVBoxLayout* section(class QVBoxLayout* box, const QString& title);
    void buildMeter(class QVBoxLayout* box);
    void buildSolver(class QVBoxLayout* box);
    QWidget* buildFrequencyRows();
    QWidget* buildSweepRows();
    void refreshAnalysis();
    void change(const QString& text, const QString& mergeKey, const std::function<void(AnalysisSettings&)>& edit);
    QComboBox* sourceBox(QString AnalysisSettings::*field, const QString& tip);

    Session* session_ = nullptr;
    QVector<class QToolButton*> sections_;
    QWidget* face_;
    QVector<QPushButton*> modes_;
    QWidget* netRows_;
    QPushButton* positive_;
    QPushButton* negative_;
    QWidget* currentRow_;
    QComboBox* current_;
    QWidget* windowRow_;
    ValueEdit* from_;
    ValueEdit* to_;
    QLabel* note_;
    QWidget* transientRows_;
    ValueEdit* stop_;
    ValueEdit* step_;
    class QCheckBox* initial_;
    QWidget* acRows_;
    QComboBox* acSource_;
    ValueEdit* acStart_;
    ValueEdit* acStop_;
    ValueEdit* acPoints_;
    QWidget* sweepRows_;
    // Tarama ve eğri ailesi aynı alanlara sahiptir.
    struct SweepFields {
        QComboBox* source;
        ValueEdit* start;
        ValueEdit* stop;
        ValueEdit* step;
        QWidget* rows;
    };
    SweepFields sweep_, family_;
    class QCheckBox* familyOn_;
    class QCheckBox* loadOn_;
    QWidget* loadRows_;
    ValueEdit* loadVoltage_;
    ValueEdit* loadResistance_;
    QLabel* problem_;
    QLabel* state_;
    QLabel* stamp_;
};
