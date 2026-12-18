#include "app/MainWindow.h"
#include "app/Splash.h"
#include "ui/Icons.h"
#include "ui/Metin.h"
#include "ui/Theme.h"

#include <QApplication>
#include <QLocale>
#include <QStyleFactory>
#include <memory>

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

    const Tercihler tercih = Tercihler::oku();
    std::unique_ptr<MainWindow> window;
    Splash splash(tercih.hareketsizMi());
    splash.standartAdimlar(tercih, [&window] { window = std::make_unique<MainWindow>(); });
    const QStringList files = QApplication::arguments().mid(1);
    splash.start([&window, files] {
        if (!window) window = std::make_unique<MainWindow>();
        // İlk açılışta ekranı doldurur; sonra kullanıcının bıraktığı boyut ve konum geri gelir.
        if (Tercihler::depo().contains(QStringLiteral("pencere"))) window->show();
        else window->showMaximized();
        window->raise();
        window->activateWindow();
        window->begin(files);
    });
    return QApplication::exec();
}
