#pragma once
#include <QElapsedTimer>
#include <QTimer>
#include <QWidget>
#include <functional>

class Splash : public QWidget {
public:
    explicit Splash(bool reducedMotion);
    void start(std::function<void()> done);

protected:
    void paintEvent(QPaintEvent*) override;
    void keyPressEvent(QKeyEvent* e) override;
    void mousePressEvent(QMouseEvent* e) override;

private:
    void finish();

    bool static_;
    QElapsedTimer clock_;
    QTimer timer_;
    std::function<void()> done_;
};
