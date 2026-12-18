#pragma once
#include "editor/Session.h"

#include <QLabel>
#include <QScrollArea>
#include <QSet>

class PropertyPanel : public QScrollArea {
public:
    explicit PropertyPanel(QWidget* parent = nullptr);

    void show(Session* session, const QSet<QString>& selection);
    void refresh();
    void focusFirstField();

    std::function<void(const QString& model)> modelInfoRequested;
    std::function<void()> calcRequested;

private:
    void build();
    void buildComponent(const Component& c, class QFormLayout* form);
    void buildDocument(class QFormLayout* form);
    void edit(const QString& what, const QString& key, const std::function<void(Document&)>& change);
    QString signature() const;

    Session* session_ = nullptr;
    QSet<QString> selection_;
    QString shown_;
    QLabel* error_ = nullptr;
    QWidget* firstField_ = nullptr;
    QVector<std::function<void()>> refreshers_;
};
