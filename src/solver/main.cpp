// Çözücü yardımcı süreci: standart girdiden netlist alır, ngspice DLL'i ile çözer
// ve sonucu standart çıktıya yazar. Ayrı süreç olduğu için arayüz, çözümü
// beklemeden iptal edebilir ve çözücünün çökmesinden etkilenmez.
//
// Çıktı biçimi (satır sonu \n):
//   SUR <metin>               ngspice sürüm satırı
//   LOG <metin>               ngspice iletisi
//   PRG <0-100>               ilerleme
//   VEC <ad>\t<tür>\t<n>      ardından n adet little-endian double
//   CVC <ad>\t<tür>\t<n>      ardından n adet (gerçel, sanal) double çifti
//   SON <0|1>                 0: başarılı
#include "sharedspice_api.h"

#include <windows.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <io.h>
#include <iostream>
#include <iterator>
#include <mutex>
#include <sstream>
#include <string>
#include <vector>

namespace {

std::mutex ciktiKilidi;

void yaz(const char* etiket, const std::string& metin)
{
    std::lock_guard<std::mutex> kilit(ciktiKilidi);
    std::fprintf(stdout, "%s %s\n", etiket, metin.c_str());
    std::fflush(stdout);
}

int metinGeldi(char* metin, int, void*)
{
    yaz("LOG", metin ? metin : "");
    return 0;
}

int durumGeldi(char* metin, int, void*)
{
    if (!metin) return 0;
    if (const char* iki = std::strstr(metin, "tran:"))
        yaz("PRG", std::to_string(std::atof(iki + 5)));
    return 0;
}

int cikisIstendi(int durum, NgBool, NgBool, int, void*)
{
    yaz("LOG", "stderr Error: ngspice oturumu sonlandırdı (kod " + std::to_string(durum) + ")");
    yaz("SON", "1");
    std::_Exit(3);
}

int veriGeldi(void*, int, int, void*) { return 0; }
int baslangicVerisi(void*, int, void*) { return 0; }
int arkaPlan(NgBool, int, void*) { return 0; }

template <typename F>
F coz(HMODULE dll, const char* ad)
{
    return reinterpret_cast<F>(reinterpret_cast<void*>(GetProcAddress(dll, ad)));
}

std::wstring dllYolu()
{
    wchar_t yol[MAX_PATH * 4];
    DWORD n = GetModuleFileNameW(nullptr, yol, MAX_PATH * 4);
    std::wstring s(yol, n);
    return s.substr(0, s.find_last_of(L"\\/") + 1) + L"ngspice.dll";
}

} // namespace

int main()
{
    _setmode(_fileno(stdout), _O_BINARY);
    _setmode(_fileno(stdin), _O_BINARY);
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);

    const std::string girdi((std::istreambuf_iterator<char>(std::cin)), std::istreambuf_iterator<char>());

    HMODULE dll = LoadLibraryW(dllYolu().c_str());
    if (!dll) {
        yaz("LOG", "stderr Error: ngspice.dll yüklenemedi (Windows hata " + std::to_string(GetLastError()) + ")");
        yaz("SON", "1");
        return 2;
    }

    auto init = coz<NgInit>(dll, "ngSpice_Init");
    auto komut = coz<NgCommand>(dll, "ngSpice_Command");
    auto devre = coz<NgCirc>(dll, "ngSpice_Circ");
    auto vektor = coz<NgVecInfo>(dll, "ngGet_Vec_Info");
    auto simdikiPlot = coz<NgCurPlot>(dll, "ngSpice_CurPlot");
    auto tumVektorler = coz<NgAllVecs>(dll, "ngSpice_AllVecs");
    if (!init || !komut || !devre || !vektor || !simdikiPlot || !tumVektorler) {
        yaz("LOG", "stderr Error: ngspice.dll beklenen API'yi sunmuyor");
        yaz("SON", "1");
        return 2;
    }

    init(metinGeldi, durumGeldi, cikisIstendi, veriGeldi, baslangicVerisi, arkaPlan, nullptr);

    auto calistir = [&](const char* k) {
        std::string s(k);
        return komut(s.data());
    };
    calistir("version -s");

    std::vector<std::string> satirlar;
    std::istringstream akis(girdi);
    for (std::string s; std::getline(akis, s);) {
        if (!s.empty() && s.back() == '\r') s.pop_back();
        satirlar.push_back(s);
    }
    if (satirlar.empty()) {
        yaz("LOG", "stderr Error: netlist boş");
        yaz("SON", "1");
        return 1;
    }
    std::vector<char*> isaretciler;
    for (auto& s : satirlar) isaretciler.push_back(s.data());
    isaretciler.push_back(nullptr);

    if (devre(isaretciler.data()) != 0) {
        yaz("LOG", "stderr Error: netlist ngspice tarafından kabul edilmedi");
        yaz("SON", "1");
        return 1;
    }
    const int kod = calistir("run");

    const std::string plot = simdikiPlot() ? simdikiPlot() : "const";
    if (kod != 0 || plot == "const") {
        yaz("SON", "1");
        return 1;
    }

    for (char** ad = tumVektorler(const_cast<char*>(plot.c_str())); ad && *ad; ++ad) {
        std::string tam = plot + "." + *ad;
        VectorInfo* v = vektor(tam.data());
        if (!v || v->v_length <= 0 || (!v->v_realdata && !v->v_compdata)) continue;
        std::lock_guard<std::mutex> kilit(ciktiKilidi);
        std::fprintf(stdout, "%s %s\t%d\t%d\n", v->v_realdata ? "VEC" : "CVC", *ad, v->v_type, v->v_length);
        if (v->v_realdata) std::fwrite(v->v_realdata, sizeof(double), size_t(v->v_length), stdout);
        else std::fwrite(v->v_compdata, sizeof(NgComplex), size_t(v->v_length), stdout);
    }
    yaz("SON", "0");
    std::fflush(stdout);
    std::_Exit(0);
}
