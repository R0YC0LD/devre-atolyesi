// ngspice paylaşımlı kütüphane arayüzünün kullanılan bölümü.
// İmzalar ngspice kullanıcı kılavuzunun "ngspice as shared library" bölümüne göredir.
#pragma once

using NgBool = bool;

struct NgComplex {
    double re;
    double im;
};

struct VectorInfo {
    char* v_name;
    int v_type;
    short v_flags;
    double* v_realdata;
    NgComplex* v_compdata;
    int v_length;
};

extern "C" {
typedef int (*NgSendChar)(char*, int, void*);
typedef int (*NgSendStat)(char*, int, void*);
typedef int (*NgControlledExit)(int, NgBool, NgBool, int, void*);
typedef int (*NgSendData)(void*, int, int, void*);
typedef int (*NgSendInitData)(void*, int, void*);
typedef int (*NgBgThread)(NgBool, int, void*);

typedef int (*NgInit)(NgSendChar, NgSendStat, NgControlledExit, NgSendData, NgSendInitData, NgBgThread, void*);
typedef int (*NgCommand)(char*);
typedef int (*NgCirc)(char**);
typedef VectorInfo* (*NgVecInfo)(char*);
typedef char* (*NgCurPlot)();
typedef char** (*NgAllVecs)(char*);
}
