#pragma once
#include <QLabel>
#include <QTabBar>
#include <QLineEdit>
#include <QTreeWidget>
#include <functional>

class LibraryPanel : public QWidget {
public:
    explicit LibraryPanel(QWidget* parent = nullptr);

    void refreshIcons();
    void focusSearch();

    std::function<void(const QString& libraryId)> partChosen;
    std::function<void(const QString& path)> exampleChosen;

private:
    void fill();
    void filter(const QString& text);
    void describe(QTreeWidgetItem* item);

    QLineEdit* search_;
    QTreeWidget* tree_;
    QLabel* detail_;
    QTabBar* mode_;
    QLabel* count_;
};
