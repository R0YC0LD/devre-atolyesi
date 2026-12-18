// Session::hesap: seçili elemanın formüllü hesabı. Her satırda formül, değerlerin yerine konmuş hali ve sonuç
// yazılır; simülatörün kendi bulduğu değer varsa açıklamada karşılaştırılır.
#include "editor/Session.h"
#include "domain/Units.h"
#include "sim/Measurement.h"

#include <QLocale>
#include <QRegularExpression>
#include <cmath>

namespace {

constexpr double kVt = 0.025865;  // kT/q, ngspice'ın varsayılan sıcaklığı olan 27 °C'de
constexpr double kPi = 3.14159265358979;
const double kNan = std::nan("");

bool var(double x) { return std::isfinite(x); }

QString eksi(QString s)
{
    if (s.startsWith(u'-')) s[0] = QChar(0x2212);
    return s;
}
QString V(double x) { return eksi(Units::formatReading(x, QStringLiteral("V"))); }
QString A(double x) { return eksi(Units::formatReading(x, QStringLiteral("A"))); }
QString W(double x) { return eksi(Units::formatReading(x, QStringLiteral("W"))); }
QString Sm(double x) { return eksi(Units::formatReading(x, QStringLiteral("S"))); }
QString O(double x) { return eksi(Units::format(x, QStringLiteral("Ω"), 4)); }
QString F(double x) { return eksi(Units::format(x, QStringLiteral("F"), 4)); }
QString H(double x) { return eksi(Units::format(x, QStringLiteral("H"), 4)); }
QString Sn(double x) { return eksi(Units::format(x, QStringLiteral("s"), 4)); }
QString Hz(double x) { return eksi(Units::format(x, QStringLiteral("Hz"), 4)); }
QString J(double x) { return eksi(Units::format(x, QStringLiteral("J"), 4)); }
QString C(double x) { return eksi(Units::format(x, QStringLiteral("C"), 4)); }
QString sayi(double x, int basamak = 4) { return var(x) ? eksi(QLocale(QLocale::Turkish).toString(x, 'g', basamak)) : QStringLiteral("-"); }
QString yuzde(double x) { return QStringLiteral("%") + QLocale(QLocale::Turkish).toString(x * 100, 'f', 1); }
// Eksi işaretli değeri çıkarma ve çarpmada parantez içine alır.
QString p(const QString& s) { return s.startsWith(QChar(0x2212)) ? u'(' + s + u')' : s; }

HesapSatiri satir(const QString& ad, const QString& formul, const QString& yerine, const QString& sonuc, const QString& aciklama = {})
{
    return {ad, formul, yerine, sonuc, aciklama};
}

// Simülatörün değeriyle karşılaştırma notu.
QString karsilastir(double hesap, double simulator, const QString& birimli, double taban = 0)
{
    if (!var(hesap) || !var(simulator)) return {};
    if (std::fabs(simulator) < taban && std::fabs(hesap) < taban)
        return QStringLiteral("Simülatör: %1. Değerler çok küçük olduğundan karşılaştırma anlamlı değil; grafikte okuma noktasını tepe değerine taşıyın.").arg(birimli);
    const double fark = std::fabs(simulator) > 1e-15 ? std::fabs(hesap - simulator) / std::fabs(simulator) : 0;
    return QStringLiteral("Simülatör: %1 (fark %2).").arg(birimli, yuzde(fark));
}

double spiceSayisi(const QString& metin)
{
    static const QRegularExpression re(QStringLiteral("^([-+]?[0-9.]+(?:[eE][-+]?\\d+)?)([a-zA-Zµ]*)$"));
    const auto m = re.match(metin.trimmed());
    if (!m.hasMatch()) return kNan;
    double x = m.captured(1).toDouble();
    const QString ek = m.captured(2).toLower();
    if (ek.startsWith(QStringLiteral("meg"))) return x * 1e6;
    if (ek.isEmpty()) return x;
    switch (ek[0].unicode()) {
    case 'f': return x * 1e-15;
    case 'p': return x * 1e-12;
    case 'n': return x * 1e-9;
    case 'u': case 0xb5: return x * 1e-6;
    case 'm': return x * 1e-3;
    case 'k': return x * 1e3;
    case 'g': return x * 1e9;
    case 't': return x * 1e12;
    default: return x;
    }
}

struct Komsu {
    const Component* c;
    const PartDef* d;
    int pin;
    int diger;  // iki uçlu elemanda öbür ucun neti, değilse -1
};

struct Baglam {
    const Session& s;
    const Component& c;
    const PartDef& def;
    const SimulationResult& r;
    std::function<double(const QVector<double>&)> simdi;

    const NetMap& nets() const { return r.netlist.nets; }
    int net(int pin) const { return nets().netOf(c.id, pin); }
    double vNet(int n) const { return n < 0 ? kNan : simdi(r.voltage(n)); }
    double v(int pin) const { return vNet(net(pin)); }
    double vArasi(int a, int b) const { return simdi(r.voltageBetween(net(a), net(b))); }
    double akim(const char* onEk, const Component* kim = nullptr) const
    {
        const Component& k = kim ? *kim : c;
        const auto list = r.netlist.currents.value(k.id);
        for (int i = 0; i < list.size(); ++i)
            if (list[i].label.startsWith(QString::fromUtf8(onEk))) return simdi(r.current(k.id, i));
        return kNan;
    }
    double ic(const char* ad) const
    {
        if (!r.steps.isEmpty()) return kNan;
        const QString vektor = r.netlist.internals.value(c.id).value(QString::fromLatin1(ad));
        return vektor.isEmpty() ? kNan : simdi(r.vectors.value(vektor));
    }
    double param(const char* ad, double varsayilan) const
    {
        const auto m = Library::findModel(s.doc(), c.text(QStringLiteral("model")));
        if (!m) return varsayilan;
        const QRegularExpression re(QStringLiteral("\\b%1\\s*=\\s*([-+0-9.eE]+[a-zA-Zµ]*)").arg(QString::fromLatin1(ad)),
                                    QRegularExpression::CaseInsensitiveOption);
        const auto x = re.match(m->text);
        return x.hasMatch() ? spiceSayisi(x.captured(1)) : varsayilan;
    }
    bool zamanli() const { return r.analysis.type == AnalysisSettings::Transient && r.axis.size() > 2; }
    bool ac() const { return r.analysis.type == AnalysisSettings::Ac; }
    QVector<Komsu> komsular(int n) const
    {
        QVector<Komsu> out;
        if (n < 0) return out;
        for (const PinRef& p : nets().nets[n].pins) {
            if (p.componentId == c.id) continue;
            const Component* k = s.doc().find(p.componentId);
            const PartDef* d = k ? Library::part(k->libraryId) : nullptr;
            if (!d) continue;
            out << Komsu{k, d, p.pin, d->pins.size() == 2 ? nets().netOf(k->id, 1 - p.pin) : -1};
        }
        return out;
    }
    QVector<Komsu> direncler(int n) const
    {
        QVector<Komsu> out;
        for (const Komsu& k : komsular(n))
            if (k.diger >= 0 && (k.d->spice == PartDef::Resistor || k.d->spice == PartDef::Lamp || k.d->spice == PartDef::Thermistor
                                 || k.d->spice == PartDef::Photoresistor))
                out << k;
        return out;
    }
    // Netin yalnız bu eleman ve tek bir dirençten oluştuğu seri bağlantı.
    const Komsu* seriDirenc(int pin, Komsu& yer) const
    {
        const int n = net(pin);
        if (n < 0 || nets().nets[n].ground) return nullptr;
        const auto ks = komsular(n);
        const auto rs = direncler(n);
        if (ks.size() != 1 || rs.size() != 1) return nullptr;
        yer = rs.first();
        return &yer;
    }
    QString ad(const Component* k) const { return k->refdes.isEmpty() ? k->libraryId : k->refdes; }
    QString netAdi(int n) const { return n < 0 ? QString() : nets().nets[n].ground ? QStringLiteral("toprak") : nets().nets[n].name; }

    // Geçici rejimde tam periyotlar üzerinden ortalama ve etkin değer.
    struct Dalga {
        double ort = kNan, etkin = kNan, tepe = kNan, dip = kNan, frekans = kNan;
        double bas = 0, son = 0;
    };
    Dalga dalga(const QVector<double>& y) const
    {
        Dalga d;
        if (!zamanli() || y.size() != r.axis.size()) return d;
        const auto c = Measurement::cycles(r.axis, y);
        d.frekans = c.frequency;
        // Kararlı duruma yakın olsun diye kaydın son yarısı kullanılır, tam periyotlar varsa onlar.
        const bool periyotlu = var(c.frequency) && c.frequency > 0 && c.to > c.from;
        const double yarisi = periyotlu ? qMax(1.0, std::floor((c.to - c.from) * c.frequency / 2)) / c.frequency : 0;
        const double bas = periyotlu ? qMax(c.from, c.to - yarisi) : r.axis.last() / 2;
        const double son = periyotlu ? c.to : r.axis.last();
        d.bas = bas;
        d.son = son;
        d.ort = Measurement::mean(r.axis, y, bas, son);
        d.etkin = Measurement::rms(r.axis, y, bas, son);
        d.tepe = -1e300;
        d.dip = 1e300;
        for (int i = 0; i < y.size(); ++i)
            if (r.axis[i] >= bas && r.axis[i] <= son) d.tepe = qMax(d.tepe, y[i]), d.dip = qMin(d.dip, y[i]);
        if (d.tepe < d.dip) d.tepe = d.dip = kNan;
        return d;
    }
    // Okuma noktasında türev (geçici rejim).
    // ta, tz verilirse türevin alındığı aralık yazılır; akımı aynı aralıkta ortalamak için.
    double turev(const QVector<double>& y, double* ta = nullptr, double* tz = nullptr) const
    {
        if (!zamanli() || y.size() != r.axis.size()) return kNan;
        const double t = s.readPoint();
        int i = int(std::lower_bound(r.axis.begin(), r.axis.end(), t) - r.axis.begin());
        const int n = int(r.axis.size());
        i = qBound(0, i, n - 1);
        // Çözücünün kırılma noktalarındaki çok kısa adımlar türevi bozmasın diye kaydın binde biri kadar bir aralık alınır.
        const double aralik = (r.axis.last() - r.axis.first()) / 1000;
        int a = i, z = i;
        while (a > 0 && r.axis[i] - r.axis[a] < aralik / 2) --a;
        while (z < n - 1 && r.axis[z] - r.axis[i] < aralik / 2) ++z;
        const double dt = r.axis[z] - r.axis[a];
        if (ta) *ta = r.axis[a];
        if (tz) *tz = r.axis[z];
        return dt > 0 ? (y[z] - y[a]) / dt : kNan;
    }
};

void sinirlar(Hesap& h, const VeriSayfasi* v, double gerilim, double akim, double guc, const QString& gerilimAdi, const QString& akimAdi)
{
    if (!v) return;
    h.veri = v;
    if (var(v->gerilim) && var(gerilim) && std::fabs(gerilim) > v->gerilim)
        h.uyarilar << QStringLiteral("%1 = %2, veri sayfasındaki sınır %3. Eleman bozulur.").arg(gerilimAdi, V(std::fabs(gerilim)), V(v->gerilim));
    if (var(v->akim) && var(akim) && std::fabs(akim) > v->akim)
        h.uyarilar << QStringLiteral("%1 = %2, veri sayfasındaki sınır %3.").arg(akimAdi, A(std::fabs(akim)), A(v->akim));
    if (var(v->guc) && var(guc)) {
        const QString kosul = v->kosul.isEmpty() ? QStringLiteral("25 °C ortamda, soğutucusuz") : v->kosul;
        if (guc > v->guc)
            h.uyarilar << QStringLiteral("Harcanan güç %1, sınır %2 (%3). Eleman aşırı ısınır.").arg(W(guc), W(v->guc), kosul);
        else if (guc > 0.8 * v->guc)
            h.uyarilar << QStringLiteral("Harcanan güç %1, sınırın (%2) yüzde 80'ini geçti.").arg(W(guc), W(v->guc));
    }
}

// ---------- İki uçlu pasifler ----------

void direnc(const Baglam& b, Hesap& h)
{
    const double R = Library::resistance(b.c);
    const double v = b.vArasi(0, 1), i = b.akim("I(");
    HesapBolumu ohm{QStringLiteral("Ohm yasası"), {}};
    ohm.satirlar << satir(QStringLiteral("Uçlar arası gerilim"), QStringLiteral("V = V<sub>1</sub> − V<sub>2</sub>"),
                          b.ac() ? QStringLiteral("genlik") : QStringLiteral("= %1 − %2").arg(V(b.v(0)), p(V(b.v(1)))), V(v));
    if (b.def.spice == PartDef::Lamp)
        ohm.satirlar << satir(QStringLiteral("Sıcak direnç"), QStringLiteral("R = U<sub>anma</sub><sup>2</sup> / P<sub>anma</sub>"),
                              QStringLiteral("= (%1)² / %2").arg(V(b.c.number(QStringLiteral("gerilim"))), W(b.c.number(QStringLiteral("guc")))), O(R));
    else if (b.def.spice == PartDef::Thermistor)
        ohm.satirlar << satir(QStringLiteral("NTC direnci"), QStringLiteral("R = R<sub>25</sub> · e<sup>B(1/T − 1/298,15 K)</sup>"),
                              QStringLiteral("T = %1 K").arg(sayi(b.c.number(QStringLiteral("sicaklik")) + 273.15)), O(R),
                              QStringLiteral("Sıcaklık arttıkça direnç üstel olarak azalır."));
    else if (b.def.spice == PartDef::Photoresistor)
        ohm.satirlar << satir(QStringLiteral("LDR direnci"), QStringLiteral("R = R<sub>10</sub> · (E / 10 lx)<sup>−γ</sup>"),
                              QStringLiteral("E = %1 lx, γ = %2").arg(sayi(b.c.number(QStringLiteral("aydinlik"))), sayi(b.c.number(QStringLiteral("gama")))), O(R),
                              QStringLiteral("Işık arttıkça direnç düşer."));
    if (b.c.props.contains(QStringLiteral("tolerans"))) {
        const double t = b.c.number(QStringLiteral("tolerans")) / 100;
        ohm.satirlar << satir(QStringLiteral("Tolerans aralığı"), QStringLiteral("R<sub>min</sub> = R(1 − t), R<sub>maks</sub> = R(1 + t)"),
                              QStringLiteral("t = %%1").arg(sayi(t * 100)), QStringLiteral("%1 … %2").arg(O(R * (1 - t)), O(R * (1 + t))),
                              QStringLiteral("Gerçek direnç bu aralıkta herhangi bir değer olabilir; simülasyon anma değerini kullanır."));
    }
    const double iHesap = v / R;
    ohm.satirlar << satir(QStringLiteral("Akım"), QStringLiteral("I = V / R"), QStringLiteral("= %1 / %2").arg(V(v), O(R)), A(iHesap),
                          karsilastir(iHesap, b.ac() ? std::fabs(i) : i, A(i)));
    h.bolumler << ohm;
    if (b.ac()) return;
    HesapBolumu guc{QStringLiteral("Güç"), {}};
    const double P = v * i;
    guc.satirlar << satir(QStringLiteral("Harcanan güç"), QStringLiteral("P = V · I"), QStringLiteral("= %1 · %2").arg(V(v), p(A(i))), W(P))
                 << satir(QString(), QStringLiteral("P = I<sup>2</sup> · R"), QStringLiteral("= (%1)² · %2").arg(A(i), O(R)), W(i * i * R),
                          QStringLiteral("Aynı güç, akımın karesiyle de bulunur. Güç ısıya dönüşür."));
    h.bolumler << guc;
    if (b.def.spice == PartDef::Resistor && P > 0.25)
        h.uyarilar << QStringLiteral("Direnç %1 harcıyor. Yaygın 1/4 W'lık direnç yetmez, en az %2 W'lık seçin.").arg(W(P), sayi(P > 1 ? std::ceil(P * 2) : P > 0.5 ? 1 : 0.5, 2));
}

void potansiyometre(const Baglam& b, Hesap& h)
{
    const double R = b.c.number(QStringLiteral("deger")), k = b.c.number(QStringLiteral("konum")) / 100;
    HesapBolumu bol{QStringLiteral("Gerilim bölücü"), {}};
    bol.satirlar << satir(QStringLiteral("1 ile W arası"), QStringLiteral("R<sub>1W</sub> = k · R"), QStringLiteral("= %1 · %2").arg(sayi(k), O(R)), O(k * R))
                 << satir(QStringLiteral("W ile 2 arası"), QStringLiteral("R<sub>W2</sub> = (1 − k) · R"), QStringLiteral("= %1 · %2").arg(sayi(1 - k), O(R)), O((1 - k) * R));
    const double v1 = b.v(0), v2 = b.v(1), vw = b.v(2);
    if (!b.ac() && var(v1 + v2 + vw)) {
        const double yuksuz = v2 + (v1 - v2) * (1 - k);
        bol.satirlar << satir(QStringLiteral("Orta uç, yüksüz"), QStringLiteral("V<sub>W</sub> = V<sub>2</sub> + (V<sub>1</sub> − V<sub>2</sub>) · R<sub>W2</sub> / R"),
                              QStringLiteral("= %1 + (%2 − %3) · %4").arg(V(v2), V(v1), p(V(v2)), sayi(1 - k)), V(yuksuz),
                              karsilastir(yuksuz, vw, V(vw))
                                  + (std::fabs(yuksuz - vw) > 0.02 * std::fabs(v1 - v2) + 1e-6 ? QStringLiteral(" Orta uçtan akım çekildiği için gerilim düşer.") : QString()));
    }
    h.bolumler << bol;
}

void kondansator(const Baglam& b, Hesap& h)
{
    const double Cd = b.c.number(QStringLiteral("deger"));
    const double v = b.vArasi(0, 1), i = b.akim("I(");
    HesapBolumu bol{QStringLiteral("Kondansatör"), {}};
    if (b.ac()) {
        const double f = b.s.readPoint(), X = 1 / (2 * kPi * f * Cd);
        bol.satirlar << satir(QStringLiteral("Kapasitif reaktans"), QStringLiteral("X<sub>C</sub> = 1 / (2πfC)"), QStringLiteral("= 1 / (2π · %1 · %2)").arg(Hz(f), F(Cd)), O(X),
                              QStringLiteral("Frekans arttıkça reaktans düşer; DC'de açık devre, yüksek frekansta kısa devre gibidir."))
                     << satir(QStringLiteral("Akım genliği"), QStringLiteral("|I| = |V| / X<sub>C</sub>"), QStringLiteral("= %1 / %2").arg(V(v), O(X)), A(v / X), karsilastir(v / X, i, A(i)))
                     << satir(QStringLiteral("Faz"), QStringLiteral("φ = +90°"), QString(), QStringLiteral("akım gerilimden 90° önde"));
        h.bolumler << bol;
        return;
    }
    bol.satirlar << satir(QStringLiteral("Gerilim"), QStringLiteral("V = V<sub>1</sub> − V<sub>2</sub>"), QStringLiteral("= %1 − %2").arg(V(b.v(0)), p(V(b.v(1)))), V(v))
                 << satir(QStringLiteral("Yük"), QStringLiteral("Q = C · V"), QStringLiteral("= %1 · %2").arg(F(Cd), p(V(v))), C(Cd * v))
                 << satir(QStringLiteral("Depolanan enerji"), QStringLiteral("E = ½ · C · V<sup>2</sup>"), QStringLiteral("= 0,5 · %1 · (%2)²").arg(F(Cd), V(v)), J(0.5 * Cd * v * v));
    double ta = 0, tz = 0;
    const double dv = b.turev(b.r.voltageBetween(b.net(0), b.net(1)), &ta, &tz);
    if (var(dv)) {
        const double iOrt = tz > ta ? Measurement::mean(b.r.axis, b.r.current(b.c.id), ta, tz) : i;
        bol.satirlar << satir(QStringLiteral("Akım"), QStringLiteral("i = C · dv/dt"), QStringLiteral("= %1 · %2/s").arg(F(Cd), V(dv)), A(Cd * dv),
                              karsilastir(Cd * dv, iOrt, A(iOrt), 1e-6)
                                  + QStringLiteral(" Türev ve simülatör akımı, okuma noktasının çevresindeki kısa bir aralıkta (%1) alınır.").arg(Sn(tz - ta)));
    }
    else
        bol.satirlar << satir(QStringLiteral("Akım"), QStringLiteral("i = C · dv/dt"), QStringLiteral("DC çözümde dv/dt = 0"), A(0),
                              QStringLiteral("Kararlı DC durumda kondansatör açık devredir."));
    h.bolumler << bol;
    Komsu yer;
    const Komsu* seri = b.seriDirenc(0, yer);
    if (!seri) seri = b.seriDirenc(1, yer);
    if (seri) {
        const double R = Library::resistance(*seri->c), tau = R * Cd;
        HesapBolumu rc{QStringLiteral("RC zaman sabiti"), {}};
        rc.satirlar << satir(QStringLiteral("Zaman sabiti"), QStringLiteral("τ = R · C"), QStringLiteral("= %1 (%2) · %3").arg(O(R), b.ad(seri->c), F(Cd)), Sn(tau),
                             QStringLiteral("%1 kondansatörle seri. Hesap, devrenin geri kalanının ideal bir kaynak olduğunu varsayar.").arg(b.ad(seri->c)))
                    << satir(QStringLiteral("Dolma"), QStringLiteral("v(t) = V<sub>son</sub> · (1 − e<sup>−t/τ</sup>)"), QStringLiteral("t = 1τ, 2τ, 3τ, 4τ, 5τ"),
                             QStringLiteral("%63,2 · %86,5 · %95,0 · %98,2 · %99,3"), QStringLiteral("Boşalmada kalan oran e<sup>−t/τ</sup>: 1τ'da %36,8."))
                    << satir(QStringLiteral("Yaklaşık tam dolma"), QStringLiteral("t ≈ 5τ"), QStringLiteral("= 5 · %1").arg(Sn(tau)), Sn(5 * tau), QStringLiteral("5τ sonunda %99,3 dolar."))
                    << satir(QStringLiteral("Kesim frekansı"), QStringLiteral("f<sub>c</sub> = 1 / (2πRC)"), QStringLiteral("= 1 / (2π · %1)").arg(Sn(tau)), Hz(1 / (2 * kPi * tau)),
                             QStringLiteral("RC süzgeç olarak kullanıldığında çıkış bu frekansta 3 dB düşer."));
        h.bolumler << rc;
    }
    if (b.c.libraryId == u"ecap" && v < -0.5)
        h.uyarilar << QStringLiteral("Elektrolitik kondansatör ters kutuplanmış (%1). Gerçekte ısınıp bozulur.").arg(V(v));
}

void bobin(const Baglam& b, Hesap& h)
{
    const double L = b.c.number(QStringLiteral("deger"));
    const double v = b.vArasi(0, 1), i = b.akim("I(");
    HesapBolumu bol{QStringLiteral("Bobin"), {}};
    if (b.ac()) {
        const double f = b.s.readPoint(), X = 2 * kPi * f * L;
        bol.satirlar << satir(QStringLiteral("Endüktif reaktans"), QStringLiteral("X<sub>L</sub> = 2πfL"), QStringLiteral("= 2π · %1 · %2").arg(Hz(f), H(L)), O(X),
                              QStringLiteral("Frekans arttıkça reaktans artar; DC'de kısa devre gibidir."))
                     << satir(QStringLiteral("Akım genliği"), QStringLiteral("|I| = |V| / X<sub>L</sub>"), QStringLiteral("= %1 / %2").arg(V(v), O(X)), A(v / X), karsilastir(v / X, i, A(i)))
                     << satir(QStringLiteral("Faz"), QStringLiteral("φ = −90°"), QString(), QStringLiteral("akım gerilimden 90° geride"));
        h.bolumler << bol;
        return;
    }
    bol.satirlar << satir(QStringLiteral("Akım"), QStringLiteral("I<sub>L</sub>"), QStringLiteral("simülasyondan"), A(i))
                 << satir(QStringLiteral("Depolanan enerji"), QStringLiteral("E = ½ · L · I<sup>2</sup>"), QStringLiteral("= 0,5 · %1 · (%2)²").arg(H(L), A(i)), J(0.5 * L * i * i));
    double ta = 0, tz = 0;
    const double di = b.turev(b.r.current(b.c.id), &ta, &tz);
    if (var(di)) {
        const double vOrt = tz > ta ? Measurement::mean(b.r.axis, b.r.voltageBetween(b.net(0), b.net(1)), ta, tz) : v;
        bol.satirlar << satir(QStringLiteral("Uç gerilimi"), QStringLiteral("v = L · di/dt"), QStringLiteral("= %1 · %2/s").arg(H(L), A(di)), V(L * di),
                              karsilastir(L * di, vOrt, V(vOrt), 0.01) + QStringLiteral(" Bobinin kendi direnci yoktur; seri direnç ayrı eleman olarak çizilir."));
    }
    else
        bol.satirlar << satir(QStringLiteral("Uç gerilimi"), QStringLiteral("v = L · di/dt"), QStringLiteral("DC çözümde di/dt = 0"), V(0),
                              QStringLiteral("Kararlı DC durumda bobin kısa devredir."));
    h.bolumler << bol;
    Komsu yer;
    const Komsu* seri = b.seriDirenc(0, yer);
    if (!seri) seri = b.seriDirenc(1, yer);
    if (seri) {
        const double R = Library::resistance(*seri->c), tau = L / R;
        HesapBolumu rl{QStringLiteral("RL zaman sabiti"), {}};
        rl.satirlar << satir(QStringLiteral("Zaman sabiti"), QStringLiteral("τ = L / R"), QStringLiteral("= %1 / %2 (%3)").arg(H(L), O(R), b.ad(seri->c)), Sn(tau),
                             QStringLiteral("Akım 5τ'da son değerine yaklaşır."));
        h.bolumler << rl;
    }
}

// ---------- Diyotlar ----------

void diyot(const Baglam& b, Hesap& h)
{
    const double vd = b.v(0) - b.v(1), id = b.akim("I(");
    if (!var(vd) || !var(id)) return;
    const bool led = b.c.libraryId == u"led";
    HesapBolumu bol{QStringLiteral("Uç değerleri"), {}};
    bol.satirlar << satir(QStringLiteral("Diyot gerilimi"), QStringLiteral("V<sub>D</sub> = V<sub>A</sub> − V<sub>K</sub>"),
                          QStringLiteral("= %1 − %2").arg(V(b.v(0)), p(V(b.v(1)))), V(vd))
                 << satir(QStringLiteral("Diyot akımı"), QStringLiteral("I<sub>D</sub>"), QStringLiteral("simülasyondan"), A(id));
    const bool ileri = vd > 0 && id > 1e-6;
    h.durum = ileri ? QStringLiteral("İleri kutuplama, iletimde") : vd < 0 ? QStringLiteral("Ters kutuplama, kesimde") : QStringLiteral("Kesimde");
    h.bolumler << bol;

    const double IS = b.param("IS", 1e-14), N = b.param("N", 1), RS = b.param("RS", 0);
    HesapBolumu sh{QStringLiteral("Shockley diyot denklemi"), {}};
    const double ic = vd - id * RS, hesap = IS * (std::exp(ic / (N * kVt)) - 1);
    sh.satirlar << satir(QStringLiteral("Isıl gerilim"), QStringLiteral("V<sub>T</sub> = kT / q"), QStringLiteral("T = 300,15 K (27 °C)"), V(kVt))
                << satir(QStringLiteral("Akım"), QStringLiteral("I<sub>D</sub> = I<sub>S</sub> · (e<sup>(V<sub>D</sub> − I<sub>D</sub>R<sub>S</sub>) / (n·V<sub>T</sub>)</sup> − 1)"),
                         QStringLiteral("I<sub>S</sub> = %1, n = %2, R<sub>S</sub> = %3").arg(A(IS), sayi(N), O(RS)), A(hesap),
                         (ileri ? karsilastir(hesap, id, A(id)) + QStringLiteral(" I<sub>S</sub>, n ve R<sub>S</sub> modelden alınır.")
                                    : QStringLiteral("Simülatör: %1. Ters yönde formül yalnız −I<sub>S</sub> sızıntısını verir; geçici rejimde ölçülen akıma eklem kapasitesinin "
                                                     "dolup boşalma akımı da katılır.").arg(A(id))));
    if (ileri) {
        const double rd = N * kVt / id, gd = b.ic("gd");
        sh.satirlar << satir(QStringLiteral("Dinamik direnç"), QStringLiteral("r<sub>d</sub> = n · V<sub>T</sub> / I<sub>D</sub>"),
                             QStringLiteral("= %1 · %2 / %3").arg(sayi(N), V(kVt), A(id)), O(rd),
                             (var(gd) && gd > 0 ? karsilastir(rd, 1 / gd, O(1 / gd)) + u' ' : QString())
                                 + QStringLiteral("Küçük işaretlerde diyot bu direnç gibi davranır; akım arttıkça küçülür."));
    }
    if (b.c.libraryId == u"varikap" && vd < 0) {
        const double cjo = b.param("CJO", 0), vj = b.param("VJ", 1), m = b.param("M", 0.5), Cj = cjo / std::pow(1 - vd / vj, m);
        sh.satirlar << satir(QStringLiteral("Eklem kapasitesi"), QStringLiteral("C = C<sub>J0</sub> / (1 + V<sub>R</sub>/V<sub>J</sub>)<sup>M</sup>"),
                             QStringLiteral("= %1 / (1 + %2/%3)^%4").arg(F(cjo), V(-vd), V(vj), sayi(m)), F(Cj), QStringLiteral("Ters gerilim arttıkça kapasite azalır."));
    }
    h.bolumler << sh;

    const double P = vd * id;
    HesapBolumu guc{QStringLiteral("Güç ve seri direnç"), {}};
    guc.satirlar << satir(QStringLiteral("Harcanan güç"), QStringLiteral("P = V<sub>D</sub> · I<sub>D</sub>"), QStringLiteral("= %1 · %2").arg(V(vd), p(A(id))), W(P));
    for (int pin : {0, 1}) {
        Komsu yer;
        if (const Komsu* k = b.seriDirenc(pin, yer)) {
            const double R = Library::resistance(*k->c), uzak = b.vNet(k->diger), yakin = b.v(pin);
            const double iR = pin == 0 ? (uzak - yakin) / R : (yakin - uzak) / R;
            guc.satirlar << satir(QStringLiteral("Seri direnç akımı"), pin == 0 ? QStringLiteral("I = (V<sub>uç</sub> − V<sub>A</sub>) / R") : QStringLiteral("I = (V<sub>K</sub> − V<sub>uç</sub>) / R"),
                                  pin == 0 ? QStringLiteral("= (%1 − %2) / %3 (%4)").arg(V(uzak), p(V(yakin)), O(R), b.ad(k->c))
                                           : QStringLiteral("= (%1 − %2) / %3 (%4)").arg(V(yakin), p(V(uzak)), O(R), b.ad(k->c)),
                                  A(iR), QStringLiteral("Seri bağlı olduğu için diyot akımına eşittir."));
        }
    }
    h.bolumler << guc;
    const VeriSayfasi* vs = Library::veriSayfasi(b.c.text(QStringLiteral("model")));
    sinirlar(h, vs, vd < 0 ? -vd : kNan, id > 0 ? id : kNan, P, led ? QStringLiteral("Ters gerilim") : QStringLiteral("Ters gerilim (VRRM)"), QStringLiteral("İleri akım"));
    if (led && vs && id > 0 && var(vs->akim))
        h.bilgiler << QStringLiteral("LED akımı veri sayfası sınırının %1'i. Gösterge LED'lerinde genellikle 5-20 mA yeterlidir.").arg(yuzde(id / vs->akim));
}

void zener(const Baglam& b, Hesap& h)
{
    const double vd = b.v(0) - b.v(1), id = b.akim("I(");
    if (!var(vd) || !var(id)) return;
    const double vzt = b.c.number(QStringLiteral("vz")), izt = b.c.number(QStringLiteral("iz")), rz = b.c.number(QStringLiteral("rz"));
    const VeriSayfasi* vs = Library::veriSayfasi(b.c.text(QStringLiteral("parca")));
    const double izk = vs && vs->zenerDiz > 0 ? vs->zenerDiz : 0.1 * izt;
    const double vz = -vd, iz = -id;
    HesapBolumu bol{QStringLiteral("Zener değerleri"), {}};
    if (id > 1e-6) {
        h.durum = QStringLiteral("İleri kutuplama, normal diyot gibi iletimde");
        bol.satirlar << satir(QStringLiteral("İleri gerilim"), QStringLiteral("V<sub>F</sub> = V<sub>A</sub> − V<sub>K</sub>"), QStringLiteral("= %1 − %2").arg(V(b.v(0)), p(V(b.v(1)))), V(vd));
        h.bolumler << bol;
        return;
    }
    const bool kirilma = iz > izk;
    h.durum = kirilma ? QStringLiteral("Kırılma bölgesinde, gerilimi sabitliyor") : iz > 1e-6 ? QStringLiteral("Diz bölgesinde, sabitleme zayıf") : QStringLiteral("Kesimde, gerilimi sabitlemiyor");
    bol.satirlar << satir(QStringLiteral("Zener gerilimi"), QStringLiteral("V<sub>Z</sub> = V<sub>K</sub> − V<sub>A</sub>"), QStringLiteral("= %1 − %2").arg(V(b.v(1)), p(V(b.v(0)))), V(vz))
                 << satir(QStringLiteral("Zener akımı"), QStringLiteral("I<sub>Z</sub> = −I<sub>D</sub>"), QStringLiteral("katottan anoda"), A(iz));
    if (rz > 0 && kirilma) {
        const double tahmin = vzt + rz * (iz - izt);
        bol.satirlar << satir(QStringLiteral("Doğrusal model"), QStringLiteral("V<sub>Z</sub> ≈ V<sub>ZT</sub> + r<sub>z</sub> · (I<sub>Z</sub> − I<sub>ZT</sub>)"),
                              QStringLiteral("= %1 + %2 · (%3 − %4)").arg(V(vzt), O(rz), A(iz), A(izt)), V(tahmin),
                              karsilastir(tahmin, vz, V(vz)) + QStringLiteral(" Akım test akımından uzaklaştıkça gerilim r<sub>z</sub> kadar değişir."));
    }
    const double P = vz * iz;
    bol.satirlar << satir(QStringLiteral("Zener gücü"), QStringLiteral("P<sub>Z</sub> = V<sub>Z</sub> · I<sub>Z</sub>"), QStringLiteral("= %1 · %2").arg(V(vz), A(iz)), W(P));
    h.bolumler << bol;

    // Şönt regülatör: katot netine yüksek gerilimden gelen tek seri direnç ve yük.
    const int k = b.net(1);
    QVector<Komsu> besleyen, yuk;
    for (const Komsu& r : b.direncler(k)) (b.vNet(r.diger) > b.v(1) + 1e-3 ? besleyen : yuk) << r;
    if (besleyen.size() == 1) {
        const Komsu& rs = besleyen.first();
        const double Rs = Library::resistance(*rs.c), vin = b.vNet(rs.diger), ir = (vin - b.v(1)) / Rs, il = ir - iz;
        HesapBolumu reg{QStringLiteral("Zener regülatörü"), {}};
        reg.satirlar << satir(QStringLiteral("Seri direnç akımı"), QStringLiteral("I<sub>R</sub> = (V<sub>giriş</sub> − V<sub>Z</sub>) / R<sub>S</sub>"),
                              QStringLiteral("= (%1 − %2) / %3 (%4)").arg(V(vin), V(b.v(1)), O(Rs), b.ad(rs.c)), A(ir))
                     << satir(QStringLiteral("Yük akımı"), QStringLiteral("I<sub>L</sub> = I<sub>R</sub> − I<sub>Z</sub>"), QStringLiteral("= %1 − %2").arg(A(ir), A(iz)), A(il),
                              QStringLiteral("Kirchhoff akım yasası: seri dirençten gelen akım zener ile yük arasında paylaşılır."));
        for (const Komsu& y : yuk) {
            const double Rl = Library::resistance(*y.c);
            reg.satirlar << satir(QStringLiteral("Yük direnci akımı"), QStringLiteral("I = V<sub>Z</sub> / R<sub>L</sub>"),
                                  QStringLiteral("= %1 / %2 (%3)").arg(V(b.v(1) - b.vNet(y.diger)), O(Rl), b.ad(y.c)), A((b.v(1) - b.vNet(y.diger)) / Rl));
        }
        if (il >= 0) {
            const double rsMax = (vin - vz) / (il + izk);
            reg.satirlar << satir(QStringLiteral("En büyük seri direnç"), QStringLiteral("R<sub>S,maks</sub> = (V<sub>giriş</sub> − V<sub>Z</sub>) / (I<sub>L</sub> + I<sub>ZK</sub>)"),
                                  QStringLiteral("= (%1 − %2) / (%3 + %4)").arg(V(vin), V(vz), A(il), A(izk)), O(rsMax),
                                  QStringLiteral("R<sub>S</sub> bundan büyük olursa bu yükte zener diz akımının altına düşer ve sabitleyemez. I<sub>ZK</sub> %1.")
                                      .arg(vs && vs->zenerDiz > 0 ? QStringLiteral("veri sayfasından") : QStringLiteral("test akımının onda biri alındı")));
        }
        reg.satirlar << satir(QStringLiteral("Seri direnç gücü"), QStringLiteral("P<sub>R</sub> = I<sub>R</sub><sup>2</sup> · R<sub>S</sub>"),
                              QStringLiteral("= (%1)² · %2").arg(A(ir), O(Rs)), W(ir * ir * Rs));
        h.bolumler << reg;
    }
    if (!kirilma && b.v(1) > b.v(0))
        h.uyarilar << QStringLiteral("Zener akımı (%1) diz akımının (%2) altında. Gerilim sabitlenmiyor; seri direnci küçültün veya yükü azaltın.").arg(A(iz), A(izk));
    if (vs) {
        h.veri = vs;
        if (iz > vs->akim) h.uyarilar << QStringLiteral("Zener akımı %1, veri sayfasındaki IZM %2.").arg(A(iz), A(vs->akim));
        sinirlar(h, vs, kNan, kNan, P, QString(), QString());
    }
}

// ---------- Transistörler ----------

void bjt(const Baglam& b, Hesap& h)
{
    const bool pnp = b.c.libraryId == u"pnp" || b.c.libraryId == u"darlp";
    const bool darlington = b.c.libraryId.startsWith(u"darl");
    const double s = pnp ? -1 : 1;
    const double vc = b.v(0), vb = b.v(1), ve = b.v(2);
    const double ic = b.akim("IC("), ib = b.akim("IB(");
    if (!var(vc + vb + ve) || !var(ic) || !var(ib)) return;
    const double vbe = vb - ve, vce = vc - ve, vbc = vb - vc, ie = ic + ib;
    const double esik = darlington ? 0.9 : 0.45;
    const bool beIleri = s * vbe > esik, bcIleri = s * vbc > (darlington ? 0.0 : 0.4);
    h.durum = !beIleri ? QStringLiteral("Kesim") : bcIleri ? QStringLiteral("Doyma") : QStringLiteral("Aktif bölge");

    HesapBolumu ug{QStringLiteral("Uç gerilimleri"), {}};
    ug.satirlar << satir(QStringLiteral("Baz-emetör gerilimi"), QStringLiteral("V<sub>BE</sub> = V<sub>B</sub> − V<sub>E</sub>"), QStringLiteral("= %1 − %2").arg(V(vb), p(V(ve))), V(vbe),
                         QStringLiteral("Silisyum transistörde iletimde yaklaşık %1 V'tur%2.").arg(darlington ? QStringLiteral("1,2-1,4") : QStringLiteral("0,6-0,7"),
                                                                                              pnp ? QStringLiteral(", PNP'de işareti eksidir") : QString()))
                << satir(QStringLiteral("Kollektör-emetör gerilimi"), QStringLiteral("V<sub>CE</sub> = V<sub>C</sub> − V<sub>E</sub>"), QStringLiteral("= %1 − %2").arg(V(vc), p(V(ve))), V(vce))
                << satir(QStringLiteral("Baz-kollektör gerilimi"), QStringLiteral("V<sub>BC</sub> = V<sub>B</sub> − V<sub>C</sub>"), QStringLiteral("= %1 − %2").arg(V(vb), p(V(vc))), V(vbc));
    h.bolumler << ug;

    HesapBolumu bolge{QStringLiteral("Çalışma bölgesi"), {}};
    bolge.satirlar << satir(QStringLiteral("B-E eklemi"), pnp ? QStringLiteral("V<sub>EB</sub> > %1 V ise ileri").arg(sayi(esik, 2)) : QStringLiteral("V<sub>BE</sub> > %1 V ise ileri").arg(sayi(esik, 2)),
                            QStringLiteral("%1 = %2").arg(pnp ? QStringLiteral("V<sub>EB</sub>") : QStringLiteral("V<sub>BE</sub>"), V(s * vbe)), beIleri ? QStringLiteral("ileri") : QStringLiteral("ileri değil"))
                   << satir(QStringLiteral("B-C eklemi"), pnp ? QStringLiteral("V<sub>CB</sub> > 0,4 V ise ileri") : QStringLiteral("V<sub>BC</sub> > 0,4 V ise ileri"),
                            QStringLiteral("%1 = %2").arg(pnp ? QStringLiteral("V<sub>CB</sub>") : QStringLiteral("V<sub>BC</sub>"), V(s * vbc)), bcIleri ? QStringLiteral("ileri") : QStringLiteral("ters"),
                            h.durum == u"Aktif bölge" ? QStringLiteral("B-E ileri, B-C ters: transistör yükselteç olarak çalışır, I<sub>C</sub> ≈ β·I<sub>B</sub>.")
                            : h.durum == u"Doyma" ? QStringLiteral("İki eklem de ileri: transistör kapalı anahtar gibidir, I<sub>C</sub> < β·I<sub>B</sub> ve V<sub>CE</sub> çok küçüktür.")
                                                  : QStringLiteral("B-E eklemi iletmiyor: akım akmaz, transistör açık anahtar gibidir."));
    h.bolumler << bolge;

    HesapBolumu ak{QStringLiteral("Akımlar"), {}};
    ak.satirlar << satir(QStringLiteral("Kollektör akımı"), QStringLiteral("I<sub>C</sub>"), QStringLiteral("simülasyondan"), A(ic))
                << satir(QStringLiteral("Baz akımı"), QStringLiteral("I<sub>B</sub>"), QStringLiteral("simülasyondan"), A(ib))
                << satir(QStringLiteral("Emetör akımı"), QStringLiteral("I<sub>E</sub> = I<sub>C</sub> + I<sub>B</sub>"), QStringLiteral("= %1 + %2").arg(A(ic), p(A(ib))), A(ie),
                         QStringLiteral("Kirchhoff akım yasası: transistöre giren akımların toplamı emetörden çıkar."));
    const double beta = std::fabs(ib) > 1e-12 ? ic / ib : kNan;
    if (var(beta) && beIleri) {
        ak.satirlar << satir(QStringLiteral("DC akım kazancı"), QStringLiteral("β = h<sub>FE</sub> = I<sub>C</sub> / I<sub>B</sub>"), QStringLiteral("= %1 / %2").arg(A(ic), p(A(ib))), sayi(beta, 4),
                             h.durum == u"Doyma" ? QStringLiteral("Doymada bu oran transistörün kazancından küçüktür; zorlanmış β denir.") : QString())
                    << satir(QStringLiteral("Ortak bazlı kazanç"), QStringLiteral("α = I<sub>C</sub> / I<sub>E</sub> = β / (β + 1)"), QStringLiteral("= %1 / %2").arg(sayi(beta, 4), sayi(beta + 1, 4)),
                             sayi(beta / (beta + 1), 4));
    }
    h.bolumler << ak;

    if (!darlington && h.durum == u"Aktif bölge" && std::fabs(ic) > 1e-9) {
        HesapBolumu ki{QStringLiteral("Küçük işaret modeli (hibrit π)"), {}};
        const double gm = std::fabs(ic) / kVt, gmSim = b.ic("gm"), gpi = b.ic("gpi"), go = b.ic("go"), vaf = b.param("VAF", kNan);
        ki.satirlar << satir(QStringLiteral("Geçiş iletkenliği"), QStringLiteral("g<sub>m</sub> = I<sub>C</sub> / V<sub>T</sub>"), QStringLiteral("= %1 / %2").arg(A(std::fabs(ic)), V(kVt)), Sm(gm),
                             karsilastir(gm, gmSim, Sm(gmSim))
                                 + (var(gmSim) && std::fabs(gm - gmSim) > 0.05 * gmSim ? QStringLiteral(" Büyük akımda fark, modeldeki yüksek akım etkisinden (IKF) ve iç dirençlerden gelir.") : QString()));
        if (var(beta)) {
            const double rpi = std::fabs(beta) / gm;
            ki.satirlar << satir(QStringLiteral("Giriş direnci"), QStringLiteral("r<sub>π</sub> = β / g<sub>m</sub>"), QStringLiteral("= %1 / %2").arg(sayi(std::fabs(beta), 4), Sm(gm)), O(rpi),
                                 (var(gpi) && gpi > 0 ? karsilastir(rpi, 1 / gpi, O(1 / gpi))
                                                            + (std::fabs(rpi * gpi - 1) > 0.02 ? QStringLiteral(" Simülatör r<sub>π</sub>'yi küçük işaret β'sıyla bulur, fark buradan gelir.") : QString())
                                                      : QString()));
        }
        ki.satirlar << satir(QStringLiteral("Emetör direnci"), QStringLiteral("r<sub>e</sub> = V<sub>T</sub> / I<sub>E</sub>"), QStringLiteral("= %1 / %2").arg(V(kVt), A(std::fabs(ie))), O(kVt / std::fabs(ie)));
        if (var(vaf))
            ki.satirlar << satir(QStringLiteral("Çıkış direnci"), QStringLiteral("r<sub>o</sub> = (V<sub>A</sub> + |V<sub>CE</sub>|) / I<sub>C</sub> ≈ V<sub>A</sub> / I<sub>C</sub>"),
                                 QStringLiteral("= (%1 + %2) / %3").arg(V(vaf), V(std::fabs(vce)), A(std::fabs(ic))), O((vaf + std::fabs(vce)) / std::fabs(ic)),
                                 (var(go) && go > 0 ? karsilastir((vaf + std::fabs(vce)) / std::fabs(ic), 1 / go, O(1 / go)) + u' ' : QString())
                                     + QStringLiteral("V<sub>A</sub> (Early gerilimi) modelden alınır."));
        h.bolumler << ki;
    }

    const double P = vce * ic + vbe * ib;
    HesapBolumu gu{QStringLiteral("Güç"), {}};
    gu.satirlar << satir(QStringLiteral("Harcanan güç"), QStringLiteral("P = V<sub>CE</sub> · I<sub>C</sub> + V<sub>BE</sub> · I<sub>B</sub>"),
                         QStringLiteral("= %1 · %2 + %3 · %4").arg(V(vce), p(A(ic)), V(vbe), p(A(ib))), W(P));
    h.bolumler << gu;

    // Kutuplama: NPN için baza bağlı dirençlerden Thevenin eşdeğeri, kollektör ve emetör dirençleri.
    const auto rcList = b.direncler(b.net(0)), reList = b.direncler(b.net(2)), rbList = b.direncler(b.net(1));
    HesapBolumu ku{QStringLiteral("Kutuplama devresi"), {}};
    for (const Komsu& k : rcList) {
        const double R = Library::resistance(*k.c), uzak = b.vNet(k.diger), i = (uzak - vc) / R;
        ku.satirlar << satir(QStringLiteral("Kollektör direnci %1").arg(b.ad(k.c)), QStringLiteral("I = (V<sub>uç</sub> − V<sub>C</sub>) / R<sub>C</sub>"),
                             QStringLiteral("= (%1 − %2) / %3").arg(V(uzak), p(V(vc)), O(R)), A(i),
                             rcList.size() == 1 && std::fabs(i - ic) < 0.05 * std::fabs(ic) + 1e-9 ? QStringLiteral("Kollektör akımının tamamı bu dirençten geçer.") : QString());
    }
    for (const Komsu& k : reList) {
        const double R = Library::resistance(*k.c), uzak = b.vNet(k.diger), i = (ve - uzak) / R;
        ku.satirlar << satir(QStringLiteral("Emetör direnci %1").arg(b.ad(k.c)), QStringLiteral("I = (V<sub>E</sub> − V<sub>uç</sub>) / R<sub>E</sub>"),
                             QStringLiteral("= (%1 − %2) / %3").arg(V(ve), p(V(uzak)), O(R)), A(i));
    }
    // Baz direnci: tek direnç (sabit kutuplama) veya biri yukarı biri aşağı giden iki direnç (gerilim bölücü).
    bool sadeBaz = b.net(0) != b.net(1);
    for (const Komsu& k : b.komsular(b.net(1)))
        if (k.d->spice != PartDef::Resistor && k.d->spice != PartDef::Capacitor) sadeBaz = false;
    if (sadeBaz && !pnp && !darlington && !rbList.isEmpty() && rbList.size() <= 2 && reList.size() <= 1) {
        double vth = kNan, rth = kNan;
        if (rbList.size() == 1) {
            rth = Library::resistance(*rbList[0].c);
            vth = b.vNet(rbList[0].diger);
            ku.satirlar << satir(QStringLiteral("Baz direnci %1").arg(b.ad(rbList[0].c)), QStringLiteral("V<sub>BB</sub>, R<sub>B</sub>"),
                                 QStringLiteral("R<sub>B</sub> öbür ucu %1").arg(V(vth)), O(rth), QStringLiteral("Sabit baz kutuplaması."));
        } else {
            const Komsu& u = b.vNet(rbList[0].diger) >= b.vNet(rbList[1].diger) ? rbList[0] : rbList[1];
            const Komsu& a = &u == &rbList[0] ? rbList[1] : rbList[0];
            const double r1 = Library::resistance(*u.c), r2 = Library::resistance(*a.c), v1 = b.vNet(u.diger), v2 = b.vNet(a.diger);
            vth = (v1 * r2 + v2 * r1) / (r1 + r2);
            rth = r1 * r2 / (r1 + r2);
            ku.satirlar << satir(QStringLiteral("Thevenin gerilimi"), QStringLiteral("V<sub>TH</sub> = V<sub>1</sub> · R<sub>2</sub> / (R<sub>1</sub> + R<sub>2</sub>)"),
                                 v2 == 0 ? QStringLiteral("= %1 · %2 / (%3 + %2)").arg(V(v1), O(r2), O(r1))
                                         : QStringLiteral("= (%1 · %2 + %3 · %4) / (%4 + %2)").arg(V(v1), O(r2), V(v2), O(r1)),
                                 V(vth), QStringLiteral("R<sub>1</sub> = %1, R<sub>2</sub> = %2. Gerilim bölücülü kutuplama.").arg(b.ad(u.c), b.ad(a.c)))
                        << satir(QStringLiteral("Thevenin direnci"), QStringLiteral("R<sub>TH</sub> = R<sub>1</sub> ∥ R<sub>2</sub> = R<sub>1</sub>R<sub>2</sub> / (R<sub>1</sub> + R<sub>2</sub>)"),
                                 QStringLiteral("= %1 · %2 / (%1 + %2)").arg(O(r1), O(r2)), O(rth));
        }
        const double re = reList.isEmpty() ? 0 : Library::resistance(*reList[0].c);
        const double vee = reList.isEmpty() ? ve : b.vNet(reList[0].diger);
        if (var(beta) && h.durum == u"Aktif bölge") {
            const double ibHesap = (vth - vbe - vee) / (rth + (beta + 1) * re);
            ku.satirlar << satir(QStringLiteral("Baz akımı (hesap)"), re > 0 ? QStringLiteral("I<sub>B</sub> = (V<sub>TH</sub> − V<sub>BE</sub> − V<sub>EE</sub>) / (R<sub>TH</sub> + (β + 1) · R<sub>E</sub>)")
                                                                          : QStringLiteral("I<sub>B</sub> = (V<sub>TH</sub> − V<sub>BE</sub> − V<sub>E</sub>) / R<sub>TH</sub>"),
                                 re > 0 ? QStringLiteral("= (%1 − %2 − %3) / (%4 + %5 · %6)").arg(V(vth), V(vbe), p(V(vee)), O(rth), sayi(beta + 1, 4), O(re))
                                        : QStringLiteral("= (%1 − %2 − %3) / %4").arg(V(vth), V(vbe), p(V(vee)), O(rth)),
                                 A(ibHesap), karsilastir(ibHesap, ib, A(ib)) + QStringLiteral(" Baz-emetör çevresinde Kirchhoff gerilim yasası."))
                        << satir(QStringLiteral("Kollektör akımı (hesap)"), QStringLiteral("I<sub>C</sub> = β · I<sub>B</sub>"), QStringLiteral("= %1 · %2").arg(sayi(beta, 4), A(ibHesap)),
                                 A(beta * ibHesap), karsilastir(beta * ibHesap, ic, A(ic)));
        }
        if (rcList.size() == 1) {
            const double rc = Library::resistance(*rcList[0].c), vcc = b.vNet(rcList[0].diger);
            const double icDoyma = (vcc - vee) / (rc + re), vceKesim = vcc - vee;
            ku.satirlar << satir(QStringLiteral("Yük doğrusu, doyma ucu"), QStringLiteral("I<sub>C,doyma</sub> = (V<sub>CC</sub> − V<sub>EE</sub>) / (R<sub>C</sub> + R<sub>E</sub>)"),
                                 QStringLiteral("= (%1 − %2) / (%3 + %4)").arg(V(vcc), p(V(vee)), O(rc), O(re)), A(icDoyma),
                                 QStringLiteral("V<sub>CE</sub> = 0 kabul edilir. Gerçekte doymada V<sub>CE</sub> 0,1-0,3 V kalır."))
                        << satir(QStringLiteral("Yük doğrusu, kesim ucu"), QStringLiteral("V<sub>CE,kesim</sub> = V<sub>CC</sub> − V<sub>EE</sub>"), QStringLiteral("= %1 − %2").arg(V(vcc), p(V(vee))), V(vceKesim))
                        << satir(QStringLiteral("Çalışma noktası"), QStringLiteral("Q = (V<sub>CEQ</sub>, I<sub>CQ</sub>)"), QString(), QStringLiteral("(%1, %2)").arg(V(vce), A(ic)),
                                 icDoyma > 0 ? QStringLiteral("Q, yük doğrusunun %1 noktasında. Simetrik kırpılma için ortası (%50) uygundur.").arg(yuzde(ic / icDoyma)) : QString());
        }
    }
    if (!ku.satirlar.isEmpty()) h.bolumler << ku;
    sinirlar(h, Library::veriSayfasi(b.c.text(QStringLiteral("model"))), vce, ic, P, QStringLiteral("|V<sub>CE</sub>|"), QStringLiteral("|I<sub>C</sub>|"));
}

void fet(const Baglam& b, Hesap& h)
{
    const QString id_ = b.c.libraryId;
    const bool pKanal = id_ == u"pmos" || id_ == u"pguc" || id_ == u"pjf";
    const bool jfet = b.def.spice == PartDef::Jfet, guc = b.def.spice == PartDef::PowerMosfet;
    const double s = pKanal ? -1 : 1;
    const double vd = b.v(0), vg = b.v(1), vs_ = b.v(2), id = b.akim("ID(");
    if (!var(vd + vg + vs_) || !var(id)) return;
    const double vgs = vg - vs_, vds = vd - vs_;
    const double vgsE = s * vgs, vdsE = s * vds, idE = s * id;
    HesapBolumu ug{QStringLiteral("Uç değerleri"), {}};
    ug.satirlar << satir(QStringLiteral("Geçit-kaynak gerilimi"), QStringLiteral("V<sub>GS</sub> = V<sub>G</sub> − V<sub>S</sub>"), QStringLiteral("= %1 − %2").arg(V(vg), p(V(vs_))), V(vgs))
                << satir(QStringLiteral("Akaç-kaynak gerilimi"), QStringLiteral("V<sub>DS</sub> = V<sub>D</sub> − V<sub>S</sub>"), QStringLiteral("= %1 − %2").arg(V(vd), p(V(vs_))), V(vds))
                << satir(QStringLiteral("Akaç akımı"), QStringLiteral("I<sub>D</sub>"), QStringLiteral("simülasyondan"), A(id),
                         jfet ? QStringLiteral("Geçit ters kutuplu bir eklemdir, geçit akımı yok denecek kadar azdır.") : QStringLiteral("Geçit yalıtkandır, DC geçit akımı sıfırdır."));
    h.bolumler << ug;
    const double gmSim = b.ic("gm"), gds = b.ic("gds");

    if (jfet) {
        const double vto = b.param("VTO", -2), beta = b.param("BETA", 1e-4), lam = b.param("LAMBDA", 0);
        const double idss = beta * vto * vto, vp = vto;
        const bool kesim = vgsE <= vp, ohmik = !kesim && vdsE < vgsE - vp;
        h.durum = kesim ? QStringLiteral("Kesim (kanal tamamen kısılmış)") : ohmik ? QStringLiteral("Ohmik bölge") : QStringLiteral("Doyma (sabit akım) bölgesi");
        HesapBolumu sh{QStringLiteral("Shockley JFET denklemi"), {}};
        sh.satirlar << satir(QStringLiteral("Doyma akımı"), QStringLiteral("I<sub>DSS</sub> = β · V<sub>P</sub><sup>2</sup>"), QStringLiteral("= %1 A/V² · (%2)²").arg(sayi(beta), V(vp)), A(idss),
                             QStringLiteral("V<sub>GS</sub> = 0'daki akım. β (BETA) ve V<sub>P</sub> (VTO) modelden alınır%1.").arg(pKanal ? QStringLiteral("; P kanalda işaretler terstir") : QString()))
                    << satir(QStringLiteral("Bölge koşulu"), QStringLiteral("V<sub>DS</sub> ≥ V<sub>GS</sub> − V<sub>P</sub> ise doyma"),
                             QStringLiteral("%1 ≥ %2 − %3").arg(V(vdsE), V(vgsE), p(V(vp))), ohmik ? QStringLiteral("ohmik") : kesim ? QStringLiteral("kesim") : QStringLiteral("doyma"));
        if (!kesim && !ohmik) {
            const double hesap = idss * std::pow(1 - vgsE / vp, 2) * (1 + lam * vdsE);
            sh.satirlar << satir(QStringLiteral("Akaç akımı"), QStringLiteral("I<sub>D</sub> = I<sub>DSS</sub> · (1 − V<sub>GS</sub>/V<sub>P</sub>)<sup>2</sup> · (1 + λV<sub>DS</sub>)"),
                                 QStringLiteral("= %1 · (1 − %2/%3)² · (1 + %4 · %5)").arg(A(idss), p(V(vgsE)), p(V(vp)), sayi(lam), V(vdsE)), A(hesap), karsilastir(hesap, idE, A(idE)));
            const double gm0 = 2 * idss / std::fabs(vp), gm = gm0 * (1 - vgsE / vp);
            sh.satirlar << satir(QStringLiteral("En büyük geçiş iletkenliği"), QStringLiteral("g<sub>m0</sub> = 2 · I<sub>DSS</sub> / |V<sub>P</sub>|"), QStringLiteral("= 2 · %1 / %2").arg(A(idss), V(std::fabs(vp))), Sm(gm0))
                        << satir(QStringLiteral("Geçiş iletkenliği"), QStringLiteral("g<sub>m</sub> = g<sub>m0</sub> · (1 − V<sub>GS</sub>/V<sub>P</sub>)"),
                                 QStringLiteral("= %1 · (1 − %2/%3)").arg(Sm(gm0), p(V(vgsE)), p(V(vp))), Sm(gm), karsilastir(gm, gmSim, Sm(gmSim)));
        }
        h.bolumler << sh;
        // Kendinden kutuplama: kaynak direnci ve topraklı geçit.
        const auto rsList = b.direncler(b.net(2));
        if (rsList.size() == 1) {
            const double R = Library::resistance(*rsList[0].c);
            HesapBolumu ku{QStringLiteral("Kendinden kutuplama"), {}};
            ku.satirlar << satir(QStringLiteral("Kaynak direnci gerilimi"), QStringLiteral("V<sub>S</sub> = I<sub>D</sub> · R<sub>S</sub> + V<sub>uç</sub>"),
                                 QStringLiteral("= %1 · %2 + %3").arg(A(id), O(R), V(b.vNet(rsList[0].diger))), V(id * R + b.vNet(rsList[0].diger)),
                                 QStringLiteral("Geçit toprağa bağlıysa V<sub>GS</sub> = −I<sub>D</sub>·R<sub>S</sub> olur; akım arttıkça V<sub>GS</sub> daha negatif olur ve akımı geri çeker."));
            h.bolumler << ku;
        }
    } else {
        double vt = guc ? b.param("VTO", 2) : b.ic("von");
        if (!var(vt)) vt = b.param("VTO", 0);
        const double vtE = s * vt, vov = vgsE - vtE;
        const bool kesim = vov <= 0, triyot = !kesim && vdsE < vov;
        h.durum = kesim ? QStringLiteral("Kesim") : triyot ? QStringLiteral("Doğrusal (triyot) bölge") : QStringLiteral("Doyma (sabit akım) bölgesi");
        const double kp = b.param("KP", guc ? 1 : 2e-5), lam = b.param("LAMBDA", 0);
        const double wl = guc ? 1 : b.c.number(QStringLiteral("w")) / b.c.number(QStringLiteral("l"));
        const double k = kp * wl;
        HesapBolumu kd{QStringLiteral("Kare yasası"), {}};
        kd.satirlar << satir(QStringLiteral("Eşik gerilimi"), QStringLiteral("V<sub>T</sub>"), guc ? QStringLiteral("modelden (VTO)") : QStringLiteral("simülatörden"), V(vt))
                    << satir(QStringLiteral("Aşırı sürüş gerilimi"), QStringLiteral("V<sub>OV</sub> = V<sub>GS</sub> − V<sub>T</sub>"), QStringLiteral("= %1 − %2").arg(V(vgsE), p(V(vtE))), V(vov),
                             pKanal ? QStringLiteral("P kanalda V<sub>SG</sub> ve |V<sub>T</sub>| ile hesaplanır.") : QString())
                    << satir(QStringLiteral("Bölge koşulu"), QStringLiteral("V<sub>DS</sub> ≥ V<sub>OV</sub> ise doyma"), QStringLiteral("%1 ≥ %2").arg(V(vdsE), V(vov)),
                             kesim ? QStringLiteral("kesim") : triyot ? QStringLiteral("triyot") : QStringLiteral("doyma"),
                             kesim ? QStringLiteral("V<sub>GS</sub> eşiğin altında, kanal oluşmaz.")
                             : triyot ? QStringLiteral("Kanal sonuna kadar açık; MOSFET bir direnç gibi davranır (anahtar olarak kapalı).")
                                      : QStringLiteral("Kanal akaç ucunda kısılmış; akım V<sub>DS</sub>'den az etkilenir (yükselteç bölgesi)."));
        if (!kesim) {
            const QString kf = guc ? QStringLiteral("K<sub>P</sub>") : QStringLiteral("K<sub>P</sub>·W/L");
            const QString kv = guc ? sayi(kp) : QStringLiteral("%1 · %2").arg(sayi(kp), sayi(wl));
            const double hesap = triyot ? k * (vov * vdsE - vdsE * vdsE / 2) * (1 + lam * vdsE) : k / 2 * vov * vov * (1 + lam * vdsE);
            kd.satirlar << satir(QStringLiteral("Akaç akımı"),
                                 triyot ? QStringLiteral("I<sub>D</sub> = %1 · (V<sub>OV</sub>V<sub>DS</sub> − V<sub>DS</sub><sup>2</sup>/2) · (1 + λV<sub>DS</sub>)").arg(kf)
                                        : QStringLiteral("I<sub>D</sub> = ½ · %1 · V<sub>OV</sub><sup>2</sup> · (1 + λV<sub>DS</sub>)").arg(kf),
                                 triyot ? QStringLiteral("= %1 · (%2 · %3 − (%3)²/2) · (1 + %4 · %3)").arg(kv, V(vov), V(vdsE), sayi(lam))
                                        : QStringLiteral("= 0,5 · %1 · (%2)² · (1 + %3 · %4)").arg(kv, V(vov), sayi(lam), V(vdsE)),
                                 A(hesap), karsilastir(hesap, idE, A(idE)) + (guc ? QStringLiteral(" Güç MOSFET modelinde iç dirençler (RD, RS) farkı büyütür.") : QString()));
            if (!triyot) {
                const double gm = 2 * std::fabs(id) / vov;
                kd.satirlar << satir(QStringLiteral("Geçiş iletkenliği"), QStringLiteral("g<sub>m</sub> = 2 · I<sub>D</sub> / V<sub>OV</sub>"), QStringLiteral("= 2 · %1 / %2").arg(A(std::fabs(id)), V(vov)), Sm(gm),
                                     karsilastir(gm, gmSim, Sm(gmSim)));
            } else if (std::fabs(id) > 1e-9) {
                kd.satirlar << satir(QStringLiteral("İletim direnci"), QStringLiteral("R<sub>DS(on)</sub> = V<sub>DS</sub> / I<sub>D</sub>"), QStringLiteral("= %1 / %2").arg(V(vdsE), A(idE)), O(vdsE / idE),
                                     QStringLiteral("Anahtar olarak kullanıldığında kayıp bu dirençten gelir."));
            }
            if (var(gds) && gds > 0 && !triyot)
                kd.satirlar << satir(QStringLiteral("Çıkış direnci"), QStringLiteral("r<sub>o</sub> = 1 / g<sub>ds</sub>"), QStringLiteral("simülatörden"), O(1 / gds));
        }
        h.bolumler << kd;
    }
    const double P = vds * id;
    HesapBolumu gu{QStringLiteral("Güç"), {}};
    gu.satirlar << satir(QStringLiteral("Harcanan güç"), QStringLiteral("P = V<sub>DS</sub> · I<sub>D</sub>"), QStringLiteral("= %1 · %2").arg(V(vds), p(A(id))), W(P));
    for (const Komsu& k : b.direncler(b.net(0))) {
        const double R = Library::resistance(*k.c), uzak = b.vNet(k.diger);
        gu.satirlar << satir(QStringLiteral("Akaç direnci %1").arg(b.ad(k.c)), QStringLiteral("I = (V<sub>uç</sub> − V<sub>D</sub>) / R<sub>D</sub>"),
                             QStringLiteral("= (%1 − %2) / %3").arg(V(uzak), p(V(vd)), O(R)), A((uzak - vd) / R));
    }
    h.bolumler << gu;
    sinirlar(h, Library::veriSayfasi(b.c.text(QStringLiteral("model"))), vds, jfet ? kNan : id, P, QStringLiteral("|V<sub>DS</sub>|"), QStringLiteral("|I<sub>D</sub>|"));
}

// ---------- Opamp ----------

void opamp(const Baglam& b, Hesap& h)
{
    const bool ideal = b.def.spice == PartDef::IdealOpamp, karsilastirici = b.c.libraryId == u"karsilastirici";
    const int cikis = ideal ? 2 : 4;
    const double vp = b.v(0), vn = b.v(1), vo = b.v(cikis);
    if (!var(vp + vn + vo)) return;
    const double vcc = ideal ? b.c.number(QStringLiteral("doyma")) : b.v(2), vee = ideal ? -b.c.number(QStringLiteral("doyma")) : b.v(3);
    HesapBolumu ug{QStringLiteral("Uç gerilimleri"), {}};
    ug.satirlar << satir(QStringLiteral("Fark girişi"), QStringLiteral("V<sub>d</sub> = V<sub>+</sub> − V<sub>−</sub>"), QStringLiteral("= %1 − %2").arg(V(vp), p(V(vn))), V(vp - vn))
                << satir(QStringLiteral("Çıkış"), QStringLiteral("V<sub>o</sub>"), QStringLiteral("simülasyondan"), V(vo));
    if (!ideal)
        ug.satirlar << satir(QStringLiteral("Besleme"), QStringLiteral("V<sub>CC</sub>, V<sub>EE</sub>"), QString(), QStringLiteral("%1, %2").arg(V(vcc), V(vee)));
    h.bolumler << ug;

    const double ust = ideal ? vcc : vcc - b.param("VHI", 1.5), alt = ideal ? vee : vee + b.param("VLO", 1.5);
    const bool doyma = vo > ust - 0.25 || vo < alt + 0.25;
    const int nNet = b.net(1), oNet = b.net(cikis), pNet = b.net(0);
    // Geri besleme: çıkış ile eksi giriş arasındaki dirençler; eksi girişe giden diğer dirençler girişlerdir.
    QVector<Komsu> rf, rg;
    bool kondansatorGeri = false;
    for (const Komsu& k : b.komsular(nNet)) {
        if (k.diger < 0) continue;
        const bool direnc = k.d->spice == PartDef::Resistor;
        if (k.diger == oNet) {
            if (direnc) rf << k;
            else if (k.d->spice == PartDef::Capacitor) kondansatorGeri = true;
        } else if (direnc) {
            rg << k;
        }
    }
    HesapBolumu dv{QStringLiteral("Devre"), {}};
    if (karsilastirici || (rf.isEmpty() && nNet != oNet && !kondansatorGeri)) {
        h.durum = QStringLiteral("Karşılaştırıcı (geri besleme yok)");
        dv.satirlar << satir(QStringLiteral("Karar"), QStringLiteral("V<sub>+</sub> > V<sub>−</sub> ise çıkış yüksek, değilse alçak"),
                             QStringLiteral("%1 %2 %3").arg(V(vp), vp > vn ? QStringLiteral(">") : QStringLiteral("<"), V(vn)),
                             vp > vn ? QStringLiteral("yüksek") : QStringLiteral("alçak"),
                             QStringLiteral("Açık çevrim kazancı çok büyük olduğundan çok küçük bir fark bile çıkışı beslemeye dayar."));
        h.bolumler << dv;
        return;
    }
    if (nNet == oNet) {
        h.durum = QStringLiteral("Gerilim izleyici");
        dv.satirlar << satir(QStringLiteral("Kazanç"), QStringLiteral("A<sub>v</sub> = 1, V<sub>o</sub> = V<sub>+</sub>"), QStringLiteral("= %1").arg(V(vp)), V(vp), karsilastir(vp, vo, V(vo), 0.1)
                                 + QStringLiteral(" Giriş direnci çok büyük, çıkış direnci çok küçüktür; tampon olarak kullanılır."));
    } else if (kondansatorGeri && rf.isEmpty()) {
        h.durum = QStringLiteral("İntegral alıcı");
        if (rg.size() == 1) {
            double Cf = 0;
            for (const Komsu& k : b.komsular(nNet)) if (k.diger == oNet && k.d->spice == PartDef::Capacitor) Cf += k.c->number(QStringLiteral("deger"));
            const double R = Library::resistance(*rg[0].c);
            dv.satirlar << satir(QStringLiteral("Çıkış"), QStringLiteral("V<sub>o</sub>(t) = −(1 / RC) ∫ V<sub>giriş</sub> dt"),
                                 QStringLiteral("1/RC = 1 / (%1 · %2)").arg(O(R), F(Cf)), QStringLiteral("%1 1/s").arg(sayi(1 / (R * Cf))),
                                 QStringLiteral("Sabit giriş gerilimi çıkışı doğrusal olarak değiştirir; kare dalga üçgene döner."));
        }
    } else if (!rf.isEmpty()) {
        double gf = 0;
        for (const Komsu& k : rf) gf += 1 / Library::resistance(*k.c);
        const double Rf = 1 / gf;
        double gtop = 0, toplam = 0;
        QStringList terimler;
        bool hepsiToprak = true;
        for (const Komsu& k : rg) {
            const double R = Library::resistance(*k.c), vi = b.vNet(k.diger);
            gtop += 1 / R;
            toplam += vi / R;
            terimler << QStringLiteral("%1/%2").arg(V(vi), O(R));
            if (!b.nets().nets[k.diger].ground) hepsiToprak = false;
        }
        bool artiToprak = pNet >= 0 && b.nets().nets[pNet].ground;
        if (pNet >= 0 && !artiToprak) {
            const auto ks = b.komsular(pNet);
            artiToprak = !ks.isEmpty();
            for (const Komsu& k : ks)
                if (k.d->spice != PartDef::Resistor || k.diger < 0 || !b.nets().nets[k.diger].ground) artiToprak = false;
        }
        const double tahmin = vp * (1 + Rf * gtop) - Rf * toplam;
        if (hepsiToprak && !rg.isEmpty()) {
            h.durum = QStringLiteral("Evirmeyen yükselteç");
            const double R1 = 1 / gtop;
            dv.satirlar << satir(QStringLiteral("Kazanç"), QStringLiteral("A<sub>v</sub> = 1 + R<sub>f</sub> / R<sub>1</sub>"), QStringLiteral("= 1 + %1 / %2").arg(O(Rf), O(R1)), sayi(1 + Rf / R1),
                                 QStringLiteral("R<sub>f</sub> = %1, R<sub>1</sub> = %2.").arg(b.ad(rf[0].c), b.ad(rg[0].c)));
        } else if (artiToprak && rg.size() == 1) {
            h.durum = QStringLiteral("Eviren yükselteç");
            const double R1 = 1 / gtop;
            dv.satirlar << satir(QStringLiteral("Kazanç"), QStringLiteral("A<sub>v</sub> = −R<sub>f</sub> / R<sub>giriş</sub>"), QStringLiteral("= −%1 / %2").arg(O(Rf), O(R1)), sayi(-Rf / R1),
                                 QStringLiteral("Eksi giriş sanal topraktır (V<sub>−</sub> ≈ V<sub>+</sub> = 0). Giriş direnci R<sub>giriş</sub> = %1.").arg(O(R1)));
        } else if (artiToprak) {
            h.durum = QStringLiteral("Toplayıcı");
        } else {
            h.durum = QStringLiteral("Fark yükselteci veya genel geri beslemeli devre");
        }
        dv.satirlar << satir(QStringLiteral("Çıkış (ideal opamp)"), QStringLiteral("V<sub>o</sub> = V<sub>+</sub> · (1 + R<sub>f</sub> · Σ1/R<sub>i</sub>) − R<sub>f</sub> · Σ V<sub>i</sub>/R<sub>i</sub>"),
                             QStringLiteral("R<sub>f</sub> = %1; V<sub>+</sub> = %2; Σ = %3").arg(O(Rf), V(vp), terimler.isEmpty() ? QStringLiteral("0") : terimler.join(QStringLiteral(" + "))),
                             V(tahmin), karsilastir(tahmin, vo, V(vo), 0.1)
                                 + QStringLiteral(" Süperpozisyon ve sanal kısa devre (V<sub>−</sub> = V<sub>+</sub>, giriş akımı 0) varsayımıyla."));
    }
    if (doyma) {
        dv.satirlar << satir(QStringLiteral("Doyma"), QStringLiteral("V<sub>o</sub> beslemeye dayandı"), QStringLiteral("%1 ile %2 arası").arg(V(alt), V(ust)), QStringLiteral("doyumda"),
                             QStringLiteral("Çıkış besleme sınırına ulaştığı için sanal kısa devre geçerli değil; formül sonucu ile simülasyon farklıdır."));
        h.uyarilar << QStringLiteral("Opamp çıkışı doyumda (%1). Kazancı veya giriş genliğini düşürün.").arg(V(vo));
    }
    if (!dv.satirlar.isEmpty()) h.bolumler << dv;
    if (!ideal) sinirlar(h, Library::veriSayfasi(b.c.text(QStringLiteral("model"))), vcc - vee, kNan, kNan, QStringLiteral("Toplam besleme"), QString());
}

// ---------- Regülatör, 555, köprü, trafo, kaynaklar ----------

void regulator(const Baglam& b, Hesap& h)
{
    const bool ayarli = b.c.libraryId == u"ayarli", negatif = b.c.libraryId == u"negregulator";
    const double vi = b.v(0), vc = b.v(1), vo = b.v(2);
    const double iin = b.akim("IGİRİŞ("), iout = -b.akim("IÇIKIŞ(");
    if (!var(vi + vc + vo)) return;
    const double fark = negatif ? vo - vi : vi - vo;
    const double vd = b.param("VD", 2);
    h.durum = fark >= vd ? QStringLiteral("Regüle ediyor") : QStringLiteral("Giriş yetersiz (dropout)");
    HesapBolumu bol{QStringLiteral("Regülatör"), {}};
    bol.satirlar << satir(QStringLiteral("Giriş-çıkış farkı"), negatif ? QStringLiteral("V<sub>fark</sub> = V<sub>O</sub> − V<sub>I</sub>") : QStringLiteral("V<sub>fark</sub> = V<sub>I</sub> − V<sub>O</sub>"),
                          negatif ? QStringLiteral("= %1 − %2").arg(V(vo), p(V(vi))) : QStringLiteral("= %1 − %2").arg(V(vi), p(V(vo))), V(fark),
                          QStringLiteral("Regülasyon için en az %1 olmalı (modeldeki düşme gerilimi).").arg(V(vd)));
    if (ayarli) {
        const auto r1s = b.direncler(b.net(2)), r2s = b.direncler(b.net(1));
        const Komsu* r1 = nullptr;
        for (const Komsu& k : r1s) if (k.diger == b.net(1)) r1 = &k;
        const Komsu* r2 = nullptr;
        for (const Komsu& k : r2s) if (k.diger != b.net(2)) r2 = &k;
        if (r1 && r2) {
            const double R1 = Library::resistance(*r1->c), R2 = Library::resistance(*r2->c), iadj = 50e-6;
            const double tahmin = 1.25 * (1 + R2 / R1) + iadj * R2 + b.vNet(r2->diger);
            bol.satirlar << satir(QStringLiteral("Çıkış gerilimi"), QStringLiteral("V<sub>O</sub> = 1,25 V · (1 + R<sub>2</sub>/R<sub>1</sub>) + I<sub>ADJ</sub> · R<sub>2</sub>"),
                                  QStringLiteral("= 1,25 · (1 + %1/%2) + 50 µA · %1").arg(O(R2), O(R1)), V(tahmin),
                                  karsilastir(tahmin, vo, V(vo)) + QStringLiteral(" R<sub>1</sub> = %1 (ÇIKIŞ-ADJ), R<sub>2</sub> = %2 (ADJ-toprak).").arg(b.ad(r1->c), b.ad(r2->c)));
        }
    }
    if (var(iin) && var(iout)) {
        // Ayarlı regülatörün ADJ ucu toprak değildir; güçler toprağa göre hesaplanır.
        const double ref = ayarli ? 0 : vc;
        const double pin = std::fabs(vi - ref) * std::fabs(iin), pout = std::fabs(vo - ref) * std::fabs(iout), pd = pin - pout;
        bol.satirlar << satir(QStringLiteral("Çıkış akımı"), QStringLiteral("I<sub>O</sub>"), QStringLiteral("simülasyondan"), A(iout))
                     << satir(QStringLiteral("Boşta akım"), QStringLiteral("I<sub>Q</sub> = I<sub>I</sub> − I<sub>O</sub>"), QStringLiteral("= %1 − %2").arg(A(iin), p(A(iout))), A(iin - iout))
                     << satir(QStringLiteral("Kayıp güç"), QStringLiteral("P<sub>D</sub> = V<sub>I</sub>·I<sub>I</sub> − V<sub>O</sub>·I<sub>O</sub> ≈ (V<sub>I</sub> − V<sub>O</sub>) · I<sub>O</sub>"),
                              QStringLiteral("= %1 − %2").arg(W(pin), W(pout)), W(pd), QStringLiteral("Bu güç ısıya dönüşür; 1 W'ın üstünde soğutucu gerekir."))
                     << satir(QStringLiteral("Verim"), QStringLiteral("η = P<sub>O</sub> / P<sub>I</sub>"), QStringLiteral("= %1 / %2").arg(W(pout), W(pin)), pin > 0 ? yuzde(pout / pin) : QStringLiteral("-"),
                              QStringLiteral("Doğrusal regülatörün verimi yaklaşık V<sub>O</sub>/V<sub>I</sub>'dır."));
        if (pd > 1) h.bilgiler << QStringLiteral("Regülatör %1 harcıyor; gerçek devrede soğutucu kullanın.").arg(W(pd));
    }
    h.bolumler << bol;
    if (fark < vd) h.uyarilar << QStringLiteral("Giriş-çıkış farkı %1, gereken en az %2. Çıkış regüle edilmiyor.").arg(V(fark), V(vd));
    sinirlar(h, Library::veriSayfasi(b.c.text(QStringLiteral("model"))), ayarli ? fark : vi - vc, iout, kNan, ayarli ? QStringLiteral("Giriş-çıkış farkı") : QStringLiteral("Giriş gerilimi"),
             QStringLiteral("Çıkış akımı"));
}

void zamanlayici(const Baglam& b, Hesap& h)
{
    const double vcc = b.v(7) - b.v(0);
    if (!var(vcc)) return;
    HesapBolumu bol{QStringLiteral("555 zamanlayıcı"), {}};
    bol.satirlar << satir(QStringLiteral("Alt eşik (TRIG)"), QStringLiteral("V<sub>alt</sub> = V<sub>CC</sub> / 3"), QStringLiteral("= %1 / 3").arg(V(vcc)), V(vcc / 3))
                 << satir(QStringLiteral("Üst eşik (THR)"), QStringLiteral("V<sub>üst</sub> = 2 · V<sub>CC</sub> / 3"), QStringLiteral("= 2 · %1 / 3").arg(V(vcc)), V(2 * vcc / 3),
                          QStringLiteral("Kondansatör gerilimi bu iki eşik arasında dolup boşalır."));
    const int thr = b.net(5), trig = b.net(1), dis = b.net(6), vccNet = b.net(7);
    double C = 0;
    for (const Komsu& k : b.komsular(thr)) if (k.d->spice == PartDef::Capacitor && k.diger >= 0 && k.diger != vccNet) C += k.c->number(QStringLiteral("deger"));
    const Komsu* ra = nullptr;
    const Komsu* rb = nullptr;
    QVector<Komsu> dl = b.direncler(dis), tl = b.direncler(thr);
    for (const Komsu& k : dl) if (k.diger != thr && b.vNet(k.diger) > b.v(6)) ra = &k;
    for (const Komsu& k : dl) if (k.diger == thr) rb = &k;
    if (thr == trig && dis != thr && ra && rb && C > 0) {
        h.durum = QStringLiteral("Kararsız (astable) çalışma");
        const double Ra = Library::resistance(*ra->c), Rb = Library::resistance(*rb->c);
        const double th = std::log(2) * (Ra + Rb) * C, tl_ = std::log(2) * Rb * C, f = 1 / (th + tl_);
        bol.satirlar << satir(QStringLiteral("Yüksek süre"), QStringLiteral("t<sub>H</sub> = ln2 · (R<sub>A</sub> + R<sub>B</sub>) · C"), QStringLiteral("= 0,693 · (%1 + %2) · %3").arg(O(Ra), O(Rb), F(C)), Sn(th),
                              QStringLiteral("C, R<sub>A</sub> ve R<sub>B</sub> üzerinden dolar. R<sub>A</sub> = %1, R<sub>B</sub> = %2.").arg(b.ad(ra->c), b.ad(rb->c)))
                     << satir(QStringLiteral("Alçak süre"), QStringLiteral("t<sub>L</sub> = ln2 · R<sub>B</sub> · C"), QStringLiteral("= 0,693 · %1 · %2").arg(O(Rb), F(C)), Sn(tl_),
                              QStringLiteral("C, yalnız R<sub>B</sub> üzerinden DIS ucuna boşalır."))
                     << satir(QStringLiteral("Frekans"), QStringLiteral("f = 1 / (t<sub>H</sub> + t<sub>L</sub>) ≈ 1,44 / ((R<sub>A</sub> + 2R<sub>B</sub>) · C)"),
                              QStringLiteral("= 1 / (%1 + %2)").arg(Sn(th), Sn(tl_)), Hz(f))
                     << satir(QStringLiteral("Doluluk oranı"), QStringLiteral("D = t<sub>H</sub> / (t<sub>H</sub> + t<sub>L</sub>)"), QStringLiteral("= %1 / %2").arg(Sn(th), Sn(th + tl_)), yuzde(th / (th + tl_)),
                              QStringLiteral("Bu bağlantıda doluluk her zaman %50'nin üstündedir."));
        const auto d = b.dalga(b.r.voltage(b.net(2)));
        if (var(d.frekans))
            bol.satirlar.last().aciklama += QStringLiteral(" Simülasyonda ölçülen frekans: %1 (fark %2).").arg(Hz(d.frekans), yuzde(std::fabs(f - d.frekans) / d.frekans));
    } else if (dis == thr && C > 0) {
        for (const Komsu& k : tl)
            if (k.diger != b.net(0) && b.vNet(k.diger) > vcc / 2) {
                const double R = Library::resistance(*k.c);
                h.durum = QStringLiteral("Tek kararlı (monostable) çalışma");
                bol.satirlar << satir(QStringLiteral("Darbe süresi"), QStringLiteral("T = ln3 · R · C ≈ 1,1 · R · C"), QStringLiteral("= 1,1 · %1 · %2").arg(O(R), F(C)), Sn(1.0986 * R * C),
                                      QStringLiteral("TRIG ucu V<sub>CC</sub>/3'ün altına çekilince çıkış bu süre kadar yüksek kalır."));
            }
    }
    h.bolumler << bol;
    sinirlar(h, Library::veriSayfasi(b.c.text(QStringLiteral("model"))), vcc, kNan, kNan, QStringLiteral("Besleme"), QString());
}

void kopru(const Baglam& b, Hesap& h)
{
    HesapBolumu bol{QStringLiteral("Köprü doğrultucu"), {}};
    const auto giris = b.dalga(b.r.voltageBetween(b.net(0), b.net(1)));
    const auto cikis = b.dalga(b.r.voltageBetween(b.net(2), b.net(3)));
    if (!var(giris.tepe) || !var(cikis.tepe)) {
        const double vin = b.vArasi(0, 1), vout = b.vArasi(2, 3);
        bol.satirlar << satir(QStringLiteral("Çıkış"), QStringLiteral("V<sub>çıkış</sub> ≈ |V<sub>giriş</sub>| − 2V<sub>F</sub>"), QStringLiteral("|%1| − 2V<sub>F</sub>").arg(V(vin)), V(vout),
                              QStringLiteral("Her yarım periyotta iki diyot seri iletir. Dalga biçimi için geçici rejim çözün."));
        h.bolumler << bol;
        return;
    }
    const double vm = qMax(giris.tepe, -giris.dip), vp = cikis.tepe, iort = b.dalga(b.r.current(b.c.id)).ort;
    bol.satirlar << satir(QStringLiteral("Giriş tepe değeri"), QStringLiteral("V<sub>m</sub> = √2 · V<sub>etkin</sub>"), QStringLiteral("= 1,414 · %1").arg(V(giris.etkin)), V(1.41421356 * giris.etkin),
                          QStringLiteral("Ölçülen tepe: %1.").arg(V(vm)))
                 << satir(QStringLiteral("Çıkış tepe değeri"), QStringLiteral("V<sub>çıkış,tepe</sub> = V<sub>m</sub> − 2V<sub>F</sub>"), QStringLiteral("ölçülen %1 → 2V<sub>F</sub> = %2").arg(V(vp), V(vm - vp)), V(vp),
                          QStringLiteral("Her yarım periyotta akım iki diyottan geçer, iki diyot düşümü kaybolur."))
                 << satir(QStringLiteral("Ortalama (DC) çıkış"), QStringLiteral("V<sub>DC</sub>"), QStringLiteral("son periyotların ortalaması"), V(cikis.ort),
                          QStringLiteral("Süzgeçsiz tam dalgada V<sub>DC</sub> = 2V<sub>tepe</sub>/π = %1 olur; kondansatör varsa tepeye yaklaşır.").arg(V(2 * vp / kPi)))
                 << satir(QStringLiteral("Dalgalanma"), QStringLiteral("V<sub>r</sub> = V<sub>maks</sub> − V<sub>min</sub>"), QStringLiteral("= %1 − %2").arg(V(cikis.tepe), p(V(cikis.dip))), V(cikis.tepe - cikis.dip));
    double C = 0;
    for (const Komsu& k : b.komsular(b.net(2))) if (k.d->spice == PartDef::Capacitor && k.diger == b.net(3)) C += k.c->number(QStringLiteral("deger"));
    const double f = giris.frekans;
    if (b.net(3) >= 0 && b.nets().nets[b.net(3)].ground && C > 0 && var(f) && var(iort)) {
        const double vr = std::fabs(iort) / (2 * f * C);
        bol.satirlar << satir(QStringLiteral("Dalgalanma (hesap)"), QStringLiteral("V<sub>r</sub> ≈ I<sub>yük</sub> / (2 · f · C)"), QStringLiteral("= %1 / (2 · %2 · %3)").arg(A(std::fabs(iort)), Hz(f), F(C)), V(vr),
                              karsilastir(vr, cikis.tepe - cikis.dip, V(cikis.tepe - cikis.dip)) + QStringLiteral(" Tam dalgada dalgalanma frekansı girişin iki katıdır (%1).").arg(Hz(2 * f)));
    }
    bol.satirlar << satir(QStringLiteral("Diyot ters gerilimi"), QStringLiteral("PIV ≈ V<sub>m</sub>"), QString(), V(vm), QStringLiteral("Seçilen diyotun VRRM değeri bundan büyük olmalı."));
    h.bolumler << bol;
    sinirlar(h, Library::veriSayfasi(b.c.text(QStringLiteral("model"))), vm, iort, kNan, QStringLiteral("Diyot ters gerilimi"), QStringLiteral("Ortalama akım"));
}

void trafo(const Baglam& b, Hesap& h)
{
    const double n = b.c.number(QStringLiteral("oran"));
    HesapBolumu bol{QStringLiteral("Trafo"), {}};
    const auto v1 = b.dalga(b.r.voltageBetween(b.net(0), b.net(1)));
    const bool ortaUclu = b.def.spice == PartDef::TappedTransformer;
    const auto v2 = b.dalga(b.r.voltageBetween(b.net(2), b.net(3)));
    if (!var(v1.etkin) || !var(v2.etkin)) {
        bol.satirlar << satir(QStringLiteral("Sarım oranı"), QStringLiteral("a = N<sub>1</sub> / N<sub>2</sub> = V<sub>1</sub> / V<sub>2</sub>"), QString(), sayi(n),
                              QStringLiteral("Trafo yalnız değişen gerilimi aktarır; değerler için geçici rejim çözün."));
        h.bolumler << bol;
        return;
    }
    bol.satirlar << satir(QStringLiteral("Primer etkin gerilim"), QStringLiteral("V<sub>1,etkin</sub>"), QStringLiteral("ölçülen"), V(v1.etkin))
                 << satir(ortaUclu ? QStringLiteral("İdeal sekonder (S1-CT yarısı)") : QStringLiteral("İdeal sekonder"), QStringLiteral("V<sub>2</sub> = V<sub>1</sub> / a"), QStringLiteral("= %1 / %2").arg(V(v1.etkin), sayi(n)), V(v1.etkin / n),
                          karsilastir(v1.etkin / n, v2.etkin, V(v2.etkin)) + QStringLiteral(" Fark, sargı dirençleri ve yük akımından gelir."))
                 << satir(QStringLiteral("Sekonder tepe"), QStringLiteral("V<sub>2,tepe</sub> = √2 · V<sub>2,etkin</sub>"), QStringLiteral("= 1,414 · %1").arg(V(v2.etkin)), V(1.41421356 * v2.etkin));
    // Anlık gücün tam periyotlar üzerinden ortalaması gerçek (aktif) güçtür; mıknatıslama akımının reaktif kısmı sıfıra iner.
    auto guc = [&](int a, int z, int akim) {
        const QVector<double> v = b.r.voltageBetween(b.net(a), b.net(z)), i = b.r.current(b.c.id, akim);
        if (v.size() != i.size() || v.isEmpty() || v1.son <= v1.bas) return kNan;
        QVector<double> carpim(v.size());
        for (int k = 0; k < v.size(); ++k) carpim[k] = v[k] * i[k];
        return std::fabs(Measurement::mean(b.r.axis, carpim, v1.bas, v1.son));
    };
    const double p1 = guc(0, 1, 0), p2 = guc(2, 3, 1) + (ortaUclu ? guc(3, 4, 2) : 0.0);
    const auto i1 = b.dalga(b.r.current(b.c.id, 0));
    if (var(p1) && var(p2) && p1 > 1e-9) {
        bol.satirlar << satir(QStringLiteral("Primer akımı"), QStringLiteral("I<sub>1,etkin</sub>"), QStringLiteral("ölçülen"), A(i1.etkin),
                              QStringLiteral("Mıknatıslama akımı da içindedir; bu akım gerilimden 90° geride olduğundan güç taşımaz."))
                     << satir(QStringLiteral("Primer gücü"), QStringLiteral("P<sub>1</sub> = (1/T) ∫ v<sub>1</sub> · i<sub>1</sub> dt"), QStringLiteral("tam periyotların ortalaması"), W(p1))
                     << satir(QStringLiteral("Sekonder gücü"), QStringLiteral("P<sub>2</sub> = (1/T) ∫ v<sub>2</sub> · i<sub>2</sub> dt"), QStringLiteral("tam periyotların ortalaması"), W(p2));
        if (p2 <= p1)
            bol.satirlar << satir(QStringLiteral("Verim"), QStringLiteral("η = P<sub>2</sub> / P<sub>1</sub>"), QStringLiteral("= %1 / %2").arg(W(p2), W(p1)), yuzde(p2 / p1),
                                  QStringLiteral("Kayıp %1; sargı dirençlerinde ısıya dönüşür. Mıknatıslama akımı da R<sub>p</sub>'de kayıp oluşturur.").arg(W(p1 - p2)));
        else
            h.bilgiler << QStringLiteral("Sekonder gücü primer gücünden büyük çıktı: trafo henüz kararlı duruma gelmedi, açılıştaki mıknatıslama akımı sönüyor. "
                                         "Verim için çözüm süresini uzatın.");
    }
    h.bolumler << bol;
}

void kaynak(const Baglam& b, Hesap& h)
{
    const bool tekUc = b.def.pins.size() == 1;
    const double v = tekUc ? b.v(0) : b.vArasi(0, 1), i = b.akim("I(");
    HesapBolumu bol{QStringLiteral("Kaynak"), {}};
    bol.satirlar << satir(QStringLiteral("Uç gerilimi"), tekUc ? QStringLiteral("V") : QStringLiteral("V = V<sub>+</sub> − V<sub>−</sub>"), QStringLiteral("simülasyondan"), V(v));
    if (b.def.spice == PartDef::Battery) {
        const double e = b.c.number(QStringLiteral("gerilim")), ri = b.c.number(QStringLiteral("ic"));
        bol.satirlar << satir(QStringLiteral("Uç gerilimi (hesap)"), QStringLiteral("V = E − I · r<sub>iç</sub>"), QStringLiteral("= %1 − %2 · %3").arg(V(e), A(-i), O(ri)), V(e + i * ri),
                              QStringLiteral("Pil akım verdikçe iç direncinde gerilim düşer."));
    }
    if (b.def.spice == PartDef::Mains) {
        const double ve = b.c.number(QStringLiteral("etkin")), f = b.c.number(QStringLiteral("frekans"));
        bol.satirlar << satir(QStringLiteral("Tepe değer"), QStringLiteral("V<sub>m</sub> = √2 · V<sub>etkin</sub>"), QStringLiteral("= 1,414 · %1").arg(V(ve)), V(1.41421356 * ve))
                     << satir(QStringLiteral("Periyot"), QStringLiteral("T = 1 / f"), QStringLiteral("= 1 / %1").arg(Hz(f)), Sn(1 / f))
                     << satir(QStringLiteral("Açısal frekans"), QStringLiteral("ω = 2πf"), QStringLiteral("= 2π · %1").arg(Hz(f)), QStringLiteral("%1 rad/s").arg(sayi(2 * kPi * f)));
    }
    if (b.def.spice == PartDef::Generator) {
        const double a = b.c.number(QStringLiteral("genlik")), f = b.c.number(QStringLiteral("frekans"));
        bol.satirlar << satir(QStringLiteral("Periyot"), QStringLiteral("T = 1 / f"), QStringLiteral("= 1 / %1").arg(Hz(f)), Sn(1 / f));
        if (b.c.text(QStringLiteral("dalga")) == u"sinus")
            bol.satirlar << satir(QStringLiteral("Etkin değer"), QStringLiteral("V<sub>etkin</sub> = V<sub>m</sub> / √2"), QStringLiteral("= %1 / 1,414").arg(V(a)), V(a / 1.41421356),
                                  QStringLiteral("Ofset sıfırken geçerlidir."));
    }
    if (var(i)) {
        bol.satirlar << satir(QStringLiteral("Kaynak akımı"), QStringLiteral("I"), QStringLiteral("simülasyondan"), A(-i), QStringLiteral("Kaynağın + ucundan devreye çıkan akım."))
                     << satir(QStringLiteral("Verilen güç"), QStringLiteral("P = V · I"), QStringLiteral("= %1 · %2").arg(V(v), p(A(-i))), W(-v * i),
                              QStringLiteral("Eksi çıkarsa kaynak güç veriyor değil, alıyordur (ör. dolan pil)."));
    }
    h.bolumler << bol;
}

void denetimli(const Baglam& b, Hesap& h)
{
    const double k = b.c.number(QStringLiteral("kazanc")), vc = b.vArasi(2, 3), vo = b.vArasi(0, 1);
    HesapBolumu bol{QStringLiteral("Denetimli kaynak"), {}};
    if (b.def.spice == PartDef::Vcvs)
        bol.satirlar << satir(QStringLiteral("Çıkış"), QStringLiteral("V<sub>o</sub> = μ · V<sub>c</sub>"), QStringLiteral("= %1 · %2").arg(sayi(k), V(vc)), V(k * vc), karsilastir(k * vc, vo, V(vo)));
    else if (b.def.spice == PartDef::Vccs)
        bol.satirlar << satir(QStringLiteral("Çıkış akımı"), QStringLiteral("I = g<sub>m</sub> · V<sub>c</sub>"), QStringLiteral("= %1 · %2").arg(Sm(k), V(vc)), A(k * vc),
                              QStringLiteral("Transistörün küçük işaret modelindeki g<sub>m</sub>·v<sub>be</sub> kaynağı budur."));
    else
        return;
    h.bolumler << bol;
}

}

Hesap Session::hesap(const Component& c) const
{
    Hesap h;
    const PartDef* def = Library::part(c.libraryId);
    h.baslik = (c.refdes.isEmpty() ? QString() : c.refdes + QStringLiteral(" · ")) + (def ? def->name : c.libraryId);
    const QString model = c.text(QStringLiteral("model"));
    if (!model.isEmpty()) h.baslik += QStringLiteral(" · ") + model;
    else if (!c.text(QStringLiteral("parca")).isEmpty()) h.baslik += QStringLiteral(" · ") + c.text(QStringLiteral("parca"));
    h.veri = Library::veriSayfasi(model.isEmpty() ? c.text(QStringLiteral("parca")) : model);
    if (!def) return h;
    if (!result_.ok) {
        h.bos = QStringLiteral("Hesap için önce devreyi çözün (F5).");
        return h;
    }
    if (result_.netlist.nets.netOf(c.id, 0) < 0 && !def->pins.isEmpty()) {
        h.bos = QStringLiteral("Eleman devreye bağlı değil.");
        return h;
    }
    h.okuma = result_.axis.isEmpty() ? QStringLiteral("DC çalışma noktası") : readPointText();
    const Baglam b{*this, c, *def, result_, [this](const QVector<double>& v) { return valueNow(v); }};
    const bool ac = result_.analysis.type == AnalysisSettings::Ac;
    switch (def->spice) {
    case PartDef::Resistor:
    case PartDef::Lamp:
    case PartDef::Thermistor:
    case PartDef::Photoresistor: direnc(b, h); break;
    case PartDef::Potentiometer: potansiyometre(b, h); break;
    case PartDef::Capacitor: kondansator(b, h); break;
    case PartDef::Inductor: bobin(b, h); break;
    default:
        if (ac) {
            h.bos = QStringLiteral("Bu elemanın hesabı çalışma noktası, geçici rejim veya DC taramada yapılır. Frekans analizinde direnç, kondansatör ve bobin hesaplanır.");
            return h;
        }
        switch (def->spice) {
        case PartDef::Diode:
        case PartDef::Photodiode: diyot(b, h); break;
        case PartDef::Zener: zener(b, h); break;
        case PartDef::Bjt: bjt(b, h); break;
        case PartDef::Mosfet:
        case PartDef::PowerMosfet:
        case PartDef::Jfet: fet(b, h); break;
        case PartDef::IdealOpamp: opamp(b, h); break;
        case PartDef::Bridge: kopru(b, h); break;
        case PartDef::Transformer:
        case PartDef::TappedTransformer: trafo(b, h); break;
        case PartDef::VDc:
        case PartDef::VSin:
        case PartDef::VPulse:
        case PartDef::Generator:
        case PartDef::Mains:
        case PartDef::Battery:
        case PartDef::Rail: kaynak(b, h); break;
        case PartDef::Vcvs:
        case PartDef::Vccs: denetimli(b, h); break;
        case PartDef::Block:
            if (c.libraryId.startsWith(u"darl")) bjt(b, h);
            else if (c.libraryId == u"opamp" || c.libraryId == u"karsilastirici") opamp(b, h);
            else if (c.libraryId.contains(QStringLiteral("regulator")) || c.libraryId == u"ayarli") regulator(b, h);
            else if (c.libraryId == u"ne555") zamanlayici(b, h);
            break;
        default: break;
        }
    }
    if (h.bolumler.isEmpty() && h.bos.isEmpty()) h.bos = QStringLiteral("Bu eleman için formül sayfası yok.");
    return h;
}
