#include "app/Pencereler.h"
#include "app/Ornekler.h"
#include "domain/Units.h"
#include "editor/SchematicView.h"
#include "library/Library.h"
#include "ui/Icons.h"
#include "ui/Metin.h"
#include "ui/Theme.h"

#include <QCheckBox>
#include <QComboBox>
#include <QCoreApplication>
#include <QDate>
#include <QDialogButtonBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPainter>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRegularExpression>
#include <QTableWidget>
#include <QTextBrowser>
#include <QVBoxLayout>

namespace {

QVBoxLayout* govde(QDialog* d, const QString& baslik)
{
    d->setWindowTitle(baslik);
    auto* box = new QVBoxLayout(d);
    box->setContentsMargins(16, 16, 16, 16);
    box->setSpacing(12);
    return box;
}

QLabel* yazi(const QString& metin, const char* ad = "")
{
    auto* l = new QLabel(metin);
    l->setObjectName(QLatin1String(ad));
    l->setWordWrap(true);
    return l;
}

QPushButton* kapatDugmesi(QDialog* d)
{
    auto* b = new QPushButton(QStringLiteral("Kapat"));
    b->setDefault(true);
    QObject::connect(b, &QPushButton::clicked, d, &QDialog::accept);
    return b;
}

QPixmap onizleme(const Document& belge, QSize boyut, qreal oran)
{
    QPixmap pix(boyut * oran);
    pix.setDevicePixelRatio(oran);
    pix.fill(Theme::light().canvas);
    Session s;
    s.reset(belge, {});
    SchematicView v(&s);
    QPainter p(&pix);
    p.setRenderHint(QPainter::Antialiasing);
    v.renderTo(p, QRectF(QPointF(6, 6), QSizeF(boyut) - QSizeF(12, 12)));
    return pix;
}

class IsaretAlani : public QWidget {
public:
    IsaretAlani() { setFixedSize(56, 56); }

protected:
    void paintEvent(QPaintEvent*) override
    {
        QPainter p(this);
        Icons::paintAppMark(p, rect());
    }
};

}

BaslangicPenceresi::BaslangicPenceresi(const QString& sonProje, QWidget* parent) : QDialog(parent)
{
    QVBoxLayout* box = govde(this, Metin::kUygulama);
    box->addWidget(yazi(QStringLiteral("Neyle başlayalım?"), "kimlik"));
    auto* liste = new QListWidget;
    liste->setAccessibleName(QStringLiteral("Başlangıç seçenekleri"));
    auto ekle = [&](Secim s, const QString& metin) {
        auto* item = new QListWidgetItem(metin, liste);
        item->setData(Qt::UserRole, s);
        item->setSizeHint({0, 36});
    };
    ekle(BosDevre, QStringLiteral("Boş devre"));
    ekle(OrnekAc, QStringLiteral("Örnek aç"));
    ekle(SonProje, sonProje.isEmpty() ? QStringLiteral("Son projeyi sürdür (henüz proje yok)")
                                      : QStringLiteral("Son projeyi sürdür: ") + QFileInfo(sonProje).completeBaseName());
    if (sonProje.isEmpty()) liste->item(2)->setFlags(Qt::NoItemFlags);
    else liste->item(2)->setToolTip(sonProje);
    liste->setCurrentRow(sonProje.isEmpty() ? 0 : 2);
    liste->setFixedHeight(3 * 36 + 4);
    box->addWidget(liste);
    sor_ = new QCheckBox(QStringLiteral("Her açılışta sor"));
    sor_->setChecked(true);
    auto* ac = new QPushButton(QStringLiteral("Aç"));
    ac->setDefault(true);
    auto* alt = new QHBoxLayout;
    alt->addWidget(sor_);
    alt->addStretch(1);
    alt->addWidget(ac);
    box->addLayout(alt);
    auto sec = [this, liste] {
        if (!liste->currentItem()) return;
        secim_ = Secim(liste->currentItem()->data(Qt::UserRole).toInt());
        accept();
    };
    connect(ac, &QPushButton::clicked, this, sec);
    connect(liste, &QListWidget::itemDoubleClicked, this, sec);
    setFixedWidth(420);
    liste->setFocus();
}

bool BaslangicPenceresi::tekrarSor() const { return sor_->isChecked(); }

OrnekPenceresi::OrnekPenceresi(QWidget* parent) : QDialog(parent)
{
    QVBoxLayout* box = govde(this, QStringLiteral("Örnek aç"));
    auto* orta = new QHBoxLayout;
    orta->setSpacing(16);
    liste_ = new QListWidget;
    liste_->setFixedWidth(280);
    auto* sag = new QVBoxLayout;
    sag->setSpacing(8);
    auto* resim = new QLabel;
    resim->setFixedSize(460, 250);
    auto* baslik = yazi({}, "kimlik");
    auto* amac = yazi({});
    auto* analiz = yazi({}, "ikincil");
    amac->setAlignment(Qt::AlignTop);
    amac->setMinimumHeight(72);
    sag->addWidget(resim);
    sag->addWidget(baslik);
    sag->addWidget(amac, 1);
    sag->addWidget(analiz);
    orta->addWidget(liste_);
    orta->addLayout(sag, 1);
    box->addLayout(orta, 1);
    auto* dugmeler = new QHBoxLayout;
    auto* vazgec = new QPushButton(QStringLiteral("Vazgeç"));
    auto* ac = new QPushButton(QStringLiteral("Aç"));
    ac->setDefault(true);
    dugmeler->addStretch(1);
    dugmeler->addWidget(vazgec);
    dugmeler->addWidget(ac);
    box->addLayout(dugmeler);
    connect(vazgec, &QPushButton::clicked, this, &QDialog::reject);
    connect(ac, &QPushButton::clicked, this, &QDialog::accept);
    connect(liste_, &QListWidget::itemDoubleClicked, this, &QDialog::accept);

    const auto& ornekler = Ornekler::liste();
    for (int i = 0; i < ornekler.size(); ++i) {
        const Ornekler::Ornek& o = ornekler[i];
        if (i == 0 || ornekler[i - 1].grup != o.grup) {
            auto* ust = new QListWidgetItem(o.grup, liste_);
            ust->setFlags(Qt::NoItemFlags);
            ust->setFont(Theme::uiFont(13, QFont::DemiBold));
            ust->setForeground(Theme::current().ink);
            ust->setSizeHint({0, 34});
        }
        auto* item = new QListWidgetItem(QStringLiteral("    ") + o.baslik, liste_);
        item->setData(Qt::UserRole, o.dosya);
        item->setData(Qt::UserRole + 1, i);
        item->setSizeHint({0, 30});
    }
    ac->setEnabled(!ornekler.isEmpty());
    if (ornekler.isEmpty()) amac->setText(QStringLiteral("Program klasöründe \"examples\" bulunamadı. Örnekler bu klasörden okunur."));
    connect(liste_, &QListWidget::currentItemChanged, this, [=, &ornekler](QListWidgetItem* secili) {
        if (!secili) return;
        const Document& d = ornekler[secili->data(Qt::UserRole + 1).toInt()].belge;
        resim->setPixmap(onizleme(d, resim->size(), devicePixelRatioF()));
        baslik->setText(d.lesson.topic);
        amac->setText(d.lesson.purpose);
        analiz->setText(Metin::analiz(d.analysis.type) + QStringLiteral(" · %1 adımlı deney yönergesi").arg(d.lesson.steps.size()));
    });
    liste_->setCurrentRow(1);
}

QString OrnekPenceresi::dosya() const { return liste_->currentItem() ? liste_->currentItem()->data(Qt::UserRole).toString() : QString(); }

HakkindaPenceresi::HakkindaPenceresi(QWidget* parent) : QDialog(parent)
{
    QVBoxLayout* box = govde(this, QStringLiteral("Hakkında"));
    auto* ust = new QHBoxLayout;
    ust->setSpacing(16);
    ust->addWidget(new IsaretAlani, 0, Qt::AlignTop);
    auto* kunye = new QVBoxLayout;
    kunye->setSpacing(2);
    kunye->addWidget(yazi(Metin::kUygulama + QStringLiteral(" " APP_VERSION), "kimlik"));
    for (const QString& s : {Metin::kProje, Metin::kOgrenci, Metin::kUniversite, Metin::kBolum})
        if (!s.isEmpty()) kunye->addWidget(yazi(s));
    ust->addLayout(kunye, 1);
    box->addLayout(ust);
    box->addWidget(yazi(Metin::kEgitimNotu));
    box->addWidget(yazi(QStringLiteral("Çözücü: ngspice %1 · Arayüz: Qt %2").arg(QStringLiteral(NGSPICE_SURUM), QString::fromLatin1(qVersion())), "ikincil"));
    box->addWidget(yazi(QStringLiteral("Üçüncü taraf yazılımlar ve lisansları"), "bolum"));
    auto* lisans = new QTextBrowser;
    lisans->setStyleSheet(QStringLiteral("QTextBrowser { font-family: Consolas; font-size: 12px; }"));
    QFile dosya(QCoreApplication::applicationDirPath() + QStringLiteral("/THIRD_PARTY_NOTICES.md"));
    lisans->setPlainText(dosya.open(QIODevice::ReadOnly) ? QString::fromUtf8(dosya.readAll())
                                                         : QStringLiteral("THIRD_PARTY_NOTICES.md program klasöründe bulunamadı."));
    lisans->setMinimumHeight(190);
    box->addWidget(lisans, 1);
    box->addWidget(kapatDugmesi(this), 0, Qt::AlignRight);
    resize(560, 520);
}

KisayolPenceresi::KisayolPenceresi(QWidget* parent) : QDialog(parent)
{
    QVBoxLayout* box = govde(this, QStringLiteral("Kısayollar"));
    auto* t = new QTableWidget(0, 2);
    t->setHorizontalHeaderLabels({QStringLiteral("Kısayol"), QStringLiteral("Eylem")});
    t->horizontalHeader()->setStretchLastSection(true);
    t->horizontalHeader()->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    t->verticalHeader()->hide();
    t->verticalHeader()->setDefaultSectionSize(26);
    t->setEditTriggers(QAbstractItemView::NoEditTriggers);
    t->setSelectionMode(QAbstractItemView::NoSelection);
    t->setFocusPolicy(Qt::NoFocus);
    t->setShowGrid(false);
    t->setColumnWidth(0, 190);
    auto ekle = [t](const QString& tus, const QString& is) {
        const int r = t->rowCount();
        t->insertRow(r);
        t->setItem(r, 0, new QTableWidgetItem(tus));
        t->setItem(r, 1, new QTableWidgetItem(is));
    };
    for (const Metin::Komut& k : Metin::komutlar())
        if (*k.kisayol) ekle(QString::fromLatin1(k.kisayol), QString::fromUtf16(k.ad).remove(u'…'));
    ekle(QStringLiteral("Uçtan sürükleme"), QStringLiteral("Boş uçtan başka bir uca tel çek, iki uca sırayla tıklamak da olur"));
    ekle(QStringLiteral("Esc"), QStringLiteral("Geçerli eylemi iptal et"));
    ekle(QStringLiteral("Ok tuşları"), QStringLiteral("Seçileni bir ızgara adımı taşı"));
    ekle(QStringLiteral("Backspace"), QStringLiteral("Çizilen telin son köşesini geri al"));
    ekle(QStringLiteral("Tekerlek"), QStringLiteral("İmlecin bulunduğu noktaya yakınlaş"));
    ekle(QStringLiteral("Orta tuş, Space+sürükle"), QStringLiteral("Tuvali kaydır"));
    ekle(QStringLiteral("Ctrl+tıklama"), QStringLiteral("Seçime ekle veya çıkar"));
    ekle(QStringLiteral("Tele çift tıklama"), QStringLiteral("Net gerilimini grafiğe ekle veya kaldır"));
    ekle(QStringLiteral("Elemana sağ tıklama"), QStringLiteral("Menüden akımını grafiğe ekle veya kaldır"));
    ekle(QStringLiteral("Grafikte sürükleme"), QStringLiteral("Seçilen süreye yakınlaş, çift tıklama geri döner"));
    ekle(QStringLiteral("Grafikte sol/sağ ok"), QStringLiteral("A imlecini kaydır, Ctrl ile B imleci"));
    box->addWidget(t, 1);
    box->addWidget(kapatDugmesi(this), 0, Qt::AlignRight);
    resize(520, 560);
}

AyarPenceresi::AyarPenceresi(const Tercihler& t, QWidget* parent) : QDialog(parent), t_(t)
{
    QVBoxLayout* box = govde(this, QStringLiteral("Ayarlar"));
    auto* form = new QFormLayout;
    form->setHorizontalSpacing(16);
    form->setVerticalSpacing(10);
    tema_ = new QComboBox;
    tema_->addItems({QStringLiteral("Windows ayarına uy"), QStringLiteral("Açık"), QStringLiteral("Koyu")});
    tema_->setCurrentIndex(t.tema);
    form->addRow(QStringLiteral("Tema"), tema_);
    kurtarma_ = new QComboBox;
    const QPair<QString, int> sureler[] = {{QStringLiteral("30 saniyede bir"), 30}, {QStringLiteral("Dakikada bir"), 60},
                                           {QStringLiteral("5 dakikada bir"), 300}, {QStringLiteral("Kapalı"), 0}};
    for (const auto& [ad, saniye] : sureler) kurtarma_->addItem(ad, saniye);
    kurtarma_->setCurrentIndex(qMax(0, kurtarma_->findData(t.kurtarmaSaniye)));
    form->addRow(QStringLiteral("Kurtarma kaydı"), kurtarma_);
    box->addLayout(form);
    coz_ = new QCheckBox(QStringLiteral("Devre değişince analizi yeniden çalıştır"));
    coz_->setChecked(t.otomatikCoz);
    hareket_ = new QCheckBox(QStringLiteral("Açılış animasyonunu gösterme"));
    hareket_->setToolTip(QStringLiteral("Windows'ta animasyon efektleri kapalıysa açılış zaten sabit gösterilir."));
    hareket_->setChecked(t.hareketAzalt);
    sor_ = new QCheckBox(QStringLiteral("Açılışta başlangıç seçeneklerini göster"));
    sor_->setChecked(t.baslangicSor);
    for (QCheckBox* c : {coz_, hareket_, sor_}) box->addWidget(c);
    auto* dugmeler = new QHBoxLayout;
    auto* vazgec = new QPushButton(QStringLiteral("Vazgeç"));
    auto* uygula = new QPushButton(QStringLiteral("Uygula"));
    uygula->setDefault(true);
    dugmeler->addStretch(1);
    dugmeler->addWidget(vazgec);
    dugmeler->addWidget(uygula);
    box->addStretch(1);
    box->addLayout(dugmeler);
    connect(vazgec, &QPushButton::clicked, this, &QDialog::reject);
    connect(uygula, &QPushButton::clicked, this, &QDialog::accept);
    setFixedWidth(400);
}

Tercihler AyarPenceresi::tercihler() const
{
    Tercihler t = t_;
    t.tema = Tercihler::Tema(tema_->currentIndex());
    t.kurtarmaSaniye = kurtarma_->currentData().toInt();
    t.otomatikCoz = coz_->isChecked();
    t.hareketAzalt = hareket_->isChecked();
    t.baslangicSor = sor_->isChecked();
    return t;
}

ModelPenceresi::ModelPenceresi(Session* session, const QString& secili, QWidget* parent) : QDialog(parent), session_(session)
{
    QVBoxLayout* box = govde(this, QStringLiteral("Model yöneticisi"));
    auto* orta = new QHBoxLayout;
    orta->setSpacing(12);
    liste_ = new QListWidget;
    liste_->setFixedWidth(220);
    ayrinti_ = new QTextBrowser;
    ayrinti_->setOpenExternalLinks(true);
    orta->addWidget(liste_);
    orta->addWidget(ayrinti_, 1);
    box->addLayout(orta, 1);
    auto* alt = new QHBoxLayout;
    auto* al = new QPushButton(QStringLiteral("SPICE modeli içe al…"));
    sil_ = new QPushButton(QStringLiteral("Projeden kaldır"));
    alt->addWidget(al);
    alt->addWidget(sil_);
    alt->addStretch(1);
    alt->addWidget(kapatDugmesi(this));
    box->addLayout(alt);
    connect(al, &QPushButton::clicked, this, [this] { iceAl(); });
    connect(sil_, &QPushButton::clicked, this, [this] {
        const QString ad = liste_->currentItem()->data(Qt::UserRole).toString();
        Document next = session_->doc();
        next.userModels.erase(std::remove_if(next.userModels.begin(), next.userModels.end(), [&](const UserModel& m) { return m.name == ad; }),
                              next.userModels.end());
        session_->commit(QStringLiteral("Modeli kaldır"), next);
        doldur({});
    });
    connect(liste_, &QListWidget::currentRowChanged, this, [this](int) { goster(); });
    doldur(secili);
    resize(720, 440);
}

void ModelPenceresi::doldur(const QString& secili)
{
    liste_->clear();
    auto ekle = [&](const QString& ad, const QString& etiket) {
        auto* item = new QListWidgetItem(etiket, liste_);
        item->setData(Qt::UserRole, ad);
        if (ad == secili) liste_->setCurrentItem(item);
    };
    for (const UserModel& m : session_->doc().userModels) ekle(m.name, m.name + QStringLiteral("  (kullanıcı)"));
    for (const ModelInfo& m : Library::builtInModels()) ekle(m.name, m.name);
    if (!secili.isEmpty() && !liste_->currentItem()) {
        auto* item = new QListWidgetItem(secili + QStringLiteral("  (eksik)"), liste_);
        item->setData(Qt::UserRole, secili);
        liste_->setCurrentItem(item);
    }
    if (!liste_->currentItem()) liste_->setCurrentRow(0);
}

void ModelPenceresi::goster()
{
    const QListWidgetItem* item = liste_->currentItem();
    if (!item) return;
    const QString ad = item->data(Qt::UserRole).toString();
    const auto m = Library::findModel(session_->doc(), ad);
    sil_->setEnabled(m && !m->builtIn);
    if (!m) {
        ayrinti_->setPlainText(QStringLiteral("%1 modeli bu projede yok. Modeli içe alın veya elemanda başka bir model seçin. "
                                              "Program eksik modelin yerine başka model koymaz.").arg(ad));
        return;
    }
    QStringList kullanan;
    for (const Component& c : session_->doc().components)
        if (c.text(QStringLiteral("model")) == ad) kullanan << c.refdes;
    auto satir = [](const QString& baslik, const QString& deger) {
        return QStringLiteral("<tr><td style='padding:3px 14px 3px 0'><b>%1</b></td><td style='padding:3px 0'>%2</td></tr>")
            .arg(baslik, deger.isEmpty() ? QStringLiteral("Belirtilmemiş") : deger.toHtmlEscaped());
    };
    QString veriSatiri;
    if (const VeriSayfasi* v = Library::veriSayfasi(m->name)) {
        veriSatiri = satir(QStringLiteral("Sınırlar"), v->satirlar.join(QStringLiteral("; ")));
        veriSatiri += QStringLiteral("<tr><td style='padding:3px 14px 3px 0'><b>Veri sayfası</b></td><td style='padding:3px 0'><a href='%1'>%2</a></td></tr>")
                          .arg(v->adres.toHtmlEscaped(), v->belge.toHtmlEscaped());
    }
    ayrinti_->setHtml(QStringLiteral("<table>") + satir(QStringLiteral("Ad"), m->name) + satir(QStringLiteral("Tür"), m->type)
                      + satir(QStringLiteral("Kaynak"), m->source) + satir(QStringLiteral("Lisans"), m->license)
                      + satir(QStringLiteral("Doğrulama"), m->verifiedOn) + satir(QStringLiteral("Not"), m->notes)
                      + veriSatiri
                      + satir(QStringLiteral("Kullanan"), kullanan.isEmpty() ? QStringLiteral("Bu projede kullanılmıyor") : kullanan.join(QStringLiteral(", ")))
                      + QStringLiteral("</table><pre style='font-family:Consolas; white-space:pre-wrap'>") + m->text.toHtmlEscaped() + QStringLiteral("</pre>"));
}

void ModelPenceresi::iceAl(QString yol)
{
    if (yol.isEmpty())
        yol = QFileDialog::getOpenFileName(this, QStringLiteral("SPICE modeli içe al"), {},
                                           QStringLiteral("SPICE model dosyası (*.lib *.mod *.model *.cir *.txt);;Tüm dosyalar (*)"));
    if (yol.isEmpty()) return;
    QFile dosya(yol);
    if (!dosya.open(QIODevice::ReadOnly) || dosya.size() > 4 * 1024 * 1024) {
        QMessageBox::warning(this, QStringLiteral("Model içe alınamadı"), QStringLiteral("Dosya okunamadı veya 4 MB sınırını aşıyor."));
        return;
    }
    QStringList atlanan;
    QVector<UserModel> modeller = Library::parseModelText(QString::fromUtf8(dosya.readAll()), &atlanan);
    if (modeller.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("Model bulunamadı"),
                             QStringLiteral("Dosyada desteklenen .model satırı yok. D, NPN, PNP, NMOS ve PMOS türleri içe alınır. .subckt desteklenmez."));
        return;
    }

    QDialog bilgi(this);
    QVBoxLayout* box = govde(&bilgi, QStringLiteral("Model kaynağı"));
    QStringList adlar;
    for (const UserModel& m : modeller) adlar << m.name + QStringLiteral(" (") + m.type + u')';
    box->addWidget(yazi(QStringLiteral("Bulunan modeller: ") + adlar.join(QStringLiteral(", "))));
    if (!atlanan.isEmpty()) box->addWidget(yazi(QStringLiteral("Alınmayan satırlar:\n") + atlanan.mid(0, 6).join(u'\n'), "ikincil"));
    auto* form = new QFormLayout;
    auto* adres = new QLineEdit;
    auto* lisans = new QLineEdit;
    adres->setPlaceholderText(QStringLiteral("Üretici sayfası veya kitap"));
    lisans->setPlaceholderText(QStringLiteral("Kullanım izni"));
    form->addRow(QStringLiteral("Kaynak"), adres);
    form->addRow(QStringLiteral("Lisans"), lisans);
    box->addLayout(form);
    box->addWidget(yazi(QStringLiteral("Bu bilgiler model kaydında saklanır. Boş bırakırsanız \"Belirtilmemiş\" görünür."), "ikincil"));
    auto* ekle = new QPushButton(QStringLiteral("Projeye ekle"));
    ekle->setDefault(true);
    connect(ekle, &QPushButton::clicked, &bilgi, &QDialog::accept);
    box->addWidget(ekle, 0, Qt::AlignRight);
    bilgi.setFixedWidth(440);
    if (bilgi.exec() != QDialog::Accepted) return;

    Document next = session_->doc();
    QString son;
    for (UserModel m : modeller) {
        m.sourceFile = QFileInfo(yol).fileName();
        m.sourceUrl = adres->text().trimmed();
        m.license = lisans->text().trimmed();
        m.verifiedOn = QDate::currentDate().toString(Qt::ISODate);
        if (const auto var = Library::findModel(next, m.name)) {
            QString yeni = m.name;
            for (int i = 2; Library::findModel(next, yeni); ++i) yeni = m.name + u'_' + QString::number(i);
            QMessageBox soru(QMessageBox::NoIcon, QStringLiteral("Model adı çakışıyor"),
                             QStringLiteral("%1 adlı model zaten var (%2).").arg(m.name, var->builtIn ? QStringLiteral("programla gelen") : QStringLiteral("projeye eklenmiş")),
                             QMessageBox::NoButton, this);
            auto* farkli = soru.addButton(yeni + QStringLiteral(" adıyla ekle"), QMessageBox::AcceptRole);
            auto* degistir = var->builtIn ? nullptr : soru.addButton(QStringLiteral("Eskisini değiştir"), QMessageBox::DestructiveRole);
            soru.addButton(QStringLiteral("Atla"), QMessageBox::RejectRole);
            soru.exec();
            if (soru.clickedButton() == farkli) {
                m.text.replace(QStringLiteral(".model ") + m.name + u' ', QStringLiteral(".model ") + yeni + u' ');
                m.name = yeni;
            } else if (degistir && soru.clickedButton() == degistir) {
                next.userModels.erase(std::remove_if(next.userModels.begin(), next.userModels.end(),
                                                     [&](const UserModel& e) { return e.name.compare(m.name, Qt::CaseInsensitive) == 0; }),
                                      next.userModels.end());
            } else {
                continue;
            }
        }
        next.userModels << m;
        son = m.name;
    }
    if (son.isEmpty()) return;
    session_->commit(QStringLiteral("Model içe al"), next);
    doldur(son);
}

TaramaPenceresi::TaramaPenceresi(Session* session, const QString& secili, QWidget* parent) : QDialog(parent), session_(session)
{
    QVBoxLayout* box = govde(this, QStringLiteral("Değer tara"));
    box->addWidget(yazi(QStringLiteral("Seçilen eleman her değerle ayrı çözülür, eğriler aynı grafikte karşılaştırılır. Şemadaki değer değişmez.")));
    auto* form = new QFormLayout;
    form->setHorizontalSpacing(16);
    form->setVerticalSpacing(10);
    eleman_ = new QComboBox;
    ozellik_ = new QComboBox;
    liste_ = new QLineEdit;
    for (const Component& c : session->doc().components) {
        const PartDef* def = Library::part(c.libraryId);
        if (!def || c.refdes.isEmpty() || def->spice == PartDef::Rail) continue;
        bool sayisal = false;
        for (const PropertyDef& p : def->props) sayisal = sayisal || p.kind == PropertyDef::Number;
        if (sayisal) eleman_->addItem(c.refdes + QStringLiteral(" · ") + def->name, c.id);
    }
    int baslangic = eleman_->findData(secili);
    for (int i = 0; baslangic < 0 && i < eleman_->count(); ++i)
        if (session->doc().find(eleman_->itemData(i).toString())->libraryId == u"res") baslangic = i;
    eleman_->setCurrentIndex(qMax(0, baslangic));
    form->addRow(QStringLiteral("Eleman"), eleman_);
    form->addRow(QStringLiteral("Özellik"), ozellik_);
    form->addRow(QStringLiteral("Değerler"), liste_);
    box->addLayout(form);
    onizleme_ = yazi({}, "ikincil");
    onizleme_->setMinimumHeight(36);
    box->addWidget(onizleme_);
    auto* dugmeler = new QHBoxLayout;
    auto* vazgec = new QPushButton(QStringLiteral("Vazgeç"));
    coz_ = new QPushButton(QStringLiteral("Tara"));
    coz_->setDefault(true);
    dugmeler->addStretch(1);
    dugmeler->addWidget(vazgec);
    dugmeler->addWidget(coz_);
    box->addStretch(1);
    box->addLayout(dugmeler);
    connect(vazgec, &QPushButton::clicked, this, &QDialog::reject);
    connect(coz_, &QPushButton::clicked, this, &QDialog::accept);
    connect(eleman_, &QComboBox::currentIndexChanged, this, [this] { elemanDegisti(); });
    connect(ozellik_, &QComboBox::currentIndexChanged, this, [this] { denetle(); });
    connect(liste_, &QLineEdit::textChanged, this, [this] { denetle(); });
    elemanDegisti();
    setFixedWidth(440);
    liste_->setFocus();
    liste_->selectAll();
}

QString TaramaPenceresi::eleman() const { return eleman_->currentData().toString(); }
QString TaramaPenceresi::ozellik() const { return ozellik_->currentData().toString(); }

void TaramaPenceresi::elemanDegisti()
{
    const Component* c = session_->doc().find(eleman());
    const PartDef* def = c ? Library::part(c->libraryId) : nullptr;
    ozellik_->clear();
    if (def)
        for (const PropertyDef& p : def->props)
            if (p.kind == PropertyDef::Number) ozellik_->addItem(p.label, p.key);
    if (const double v = c ? c->number(ozellik()) : 0; v > 0) {
        QStringList oneri;
        for (double k : {0.5, 1.0, 2.0}) oneri << Units::format(v * k, {}, 4).remove(u' ');
        liste_->setText(oneri.join(QStringLiteral("; ")));
    }
    denetle();
}

void TaramaPenceresi::denetle()
{
    degerler_.clear();
    const Component* c = session_->doc().find(eleman());
    const PartDef* def = c ? Library::part(c->libraryId) : nullptr;
    const PropertyDef* p = def ? def->prop(ozellik()) : nullptr;
    QString sorun = p ? QString() : QStringLiteral("Devrede değeri taranabilecek eleman yok.");
    QStringList okunan;
    static const QRegularExpression ayirici(QStringLiteral("[;\\s]+"));
    const QStringList parcalar = liste_->text().split(ayirici, Qt::SkipEmptyParts);
    for (const QString& parca : parcalar) {
        if (!sorun.isEmpty()) break;
        const auto v = Units::parse(parca, p->unit);
        if (!v) sorun = QStringLiteral("\"%1\" okunamadı. Değerleri noktalı virgülle ayırın: 1k; 2k2; 4k7").arg(parca);
        else if (const QString hata = Library::validate(*p, *v); !hata.isEmpty()) sorun = hata;
        else {
            degerler_ << *v;
            okunan << Units::format(*v, p->unit, 4);
        }
    }
    if (sorun.isEmpty() && degerler_.isEmpty()) sorun = QStringLiteral("En az bir değer yazın.");
    if (sorun.isEmpty() && degerler_.size() > Session::kMostSweepValues) sorun = QStringLiteral("En çok %1 değer taranır.").arg(Session::kMostSweepValues);
    onizleme_->setText(sorun.isEmpty() ? QStringLiteral("Çözülecek: ") + okunan.join(QStringLiteral(",  ")) : sorun);
    coz_->setEnabled(sorun.isEmpty());
}

RaporPenceresi::RaporPenceresi(Session* session, QWidget* parent) : QDialog(parent)
{
    QVBoxLayout* box = govde(this, QStringLiteral("Deney raporu"));
    QStringList icerik{QStringLiteral("şema"), QStringLiteral("eleman listesi")};
    if (session->result().ok) icerik << (session->result().axis.isEmpty() ? QStringLiteral("ölçüm tablosu") : QStringLiteral("grafik ve ölçüm tablosu"));
    box->addWidget(yazi(QStringLiteral("Rapora girecekler: ") + icerik.join(QStringLiteral(", ")) + u'.'));
    if (!session->result().ok) box->addWidget(yazi(QStringLiteral("Henüz çözüm yok. Ölçümlerin de yazılması için önce F5 ile çözün."), "hata"));
    hazirlayan_ = new QLineEdit;
    hazirlayan_->setPlaceholderText(QStringLiteral("Ad, numara"));
    yorum_ = new QPlainTextEdit;
    yorum_->setPlaceholderText(QStringLiteral("Hesap, gözlem ve sonuç. Boş bırakılırsa raporda bu bölüm yer almaz."));
    yorum_->setTabChangesFocus(true);
    auto* form = new QFormLayout;
    form->setHorizontalSpacing(16);
    form->setVerticalSpacing(10);
    form->addRow(QStringLiteral("Hazırlayan"), hazirlayan_);
    form->addRow(QStringLiteral("Yorum"), yorum_);
    box->addLayout(form, 1);
    auto* dugmeler = new QHBoxLayout;
    auto* vazgec = new QPushButton(QStringLiteral("Vazgeç"));
    auto* yaz = new QPushButton(QStringLiteral("PDF olarak kaydet…"));
    yaz->setDefault(true);
    dugmeler->addStretch(1);
    dugmeler->addWidget(vazgec);
    dugmeler->addWidget(yaz);
    box->addLayout(dugmeler);
    connect(vazgec, &QPushButton::clicked, this, &QDialog::reject);
    connect(yaz, &QPushButton::clicked, this, &QDialog::accept);
    resize(480, 340);
}

QString RaporPenceresi::hazirlayan() const { return hazirlayan_->text().trimmed(); }
QString RaporPenceresi::yorum() const { return yorum_->toPlainText().trimmed(); }
