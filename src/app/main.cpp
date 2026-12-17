#include "app/MainWindow.h"
#include "app/Splash.h"
#include "ui/Icons.h"
#include "ui/Metin.h"
#include "ui/Theme.h"

#include <QApplication>
#include <QLocale>
#include <QStyleFactory>

int main(int argc, char** argv)
{
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("DevreAtolyesi"));
    QApplication::setApplicationDisplayName(QString());
    QApplication::setApplicationVersion(QStringLiteral(APP_VERSION));
    QApplication::setStyle(QStyleFactory::create(QStringLiteral("Fusion")));
    QApplication::setFont(Theme::uiFont());
    QApplication::setWindowIcon(Icons::app());
    QLocale::setDefault(QLocale(QLocale::Turkish, QLocale::Turkey));

    MainWindow window;
    Splash splash(Tercihler::oku().hareketsizMi());
    const QStringList files = QApplication::arguments().mid(1);
    splash.start([&window, files] {
        window.show();
        window.raise();
        window.activateWindow();
        window.begin(files);
    });
    return QApplication::exec();
}
