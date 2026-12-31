// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// A tiny VST3 host for Windows (run under Wine): loads the plugin, plays a note, opens its window for a while, twice.
// winhost.exe plugin.vst3 [seconds]
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>
#include <vector>
#include <windows.h>
typedef uint8_t Tuid[16];
#define FN(obj, idx, ret, ...) ((ret(__stdcall*)(void*, ##__VA_ARGS__))((*(void***)(obj))[idx]))
static void id(Tuid t, uint32_t a, uint32_t b, uint32_t c, uint32_t d) // COM byte order
{
    const uint8_t v[16] = {(uint8_t)a, (uint8_t)(a >> 8), (uint8_t)(a >> 16), (uint8_t)(a >> 24), (uint8_t)(b >> 16), (uint8_t)(b >> 24), (uint8_t)b, (uint8_t)(b >> 8),
                           (uint8_t)(c >> 24), (uint8_t)(c >> 16), (uint8_t)(c >> 8), (uint8_t)c, (uint8_t)(d >> 24), (uint8_t)(d >> 16), (uint8_t)(d >> 8), (uint8_t)d};
    memcpy(t, v, 16);
}
struct Info { Tuid cid; int32_t card; char cat[32]; char name[64]; };
struct Rect { int32_t l, t, r, b; };
struct Setup { int32_t mode, sample, block; double rate; };
struct Bus { int32_t ch; uint64_t silent; float** buf; };
struct Data { int32_t mode, sample, n, ins, outs; Bus *in, *out; void *pi, *po, *ei, *eo, *ctx; };
// what the plugin asks a host for: messages with values in them, somewhere to report edits, a frame for its window
#define COM virtual int32_t __stdcall
struct Unk {
    int refs = 1;
    COM qi(const uint8_t*, void** o) { *o = this; return 0; }
    virtual uint32_t __stdcall ref() { return ++refs; }
    virtual uint32_t __stdcall unref() { return --refs; } // a test may leak
};
struct Attr : Unk {
    std::map<std::string, int64_t> i;
    std::map<std::string, double> f;
    std::map<std::string, std::vector<uint8_t>> d;
    COM si(const char* k, int64_t v) { i[k] = v; return 0; }
    COM gi(const char* k, int64_t* v) { return i.count(k) ? *v = i[k], 0 : 1; }
    COM sf(const char* k, double v) { f[k] = v; return 0; }
    COM gf(const char* k, double* v) { return f.count(k) ? *v = f[k], 0 : 1; }
    COM ss(const char* k, const int16_t* s) { size_t n = 0; while (s[n]) ++n; d[k].assign((uint8_t*)s, (uint8_t*)(s + n + 1)); return 0; }
    COM gs(const char* k, int16_t* s, uint32_t n) { if (!d.count(k)) return 1; memcpy(s, d[k].data(), std::min<size_t>(n, d[k].size())); return 0; }
    COM sb(const char* k, const void* p, uint32_t n) { d[k].assign((uint8_t*)p, (uint8_t*)p + n); return 0; }
    COM gb(const char* k, const void** p, uint32_t* n) { if (!d.count(k)) return 1; *p = d[k].data(), *n = d[k].size(); return 0; }
};
struct Msg : Unk {
    std::string name;
    Attr a;
    virtual const char* __stdcall gid() { return name.c_str(); }
    virtual void __stdcall sid(const char* s) { name = s ? s : ""; }
    virtual void* __stdcall attrs() { return &a; }
};
struct Host : Unk {
    COM name(int16_t* s) { const char* n = "winhost"; while ((*s++ = *n++)) {} return 0; }
    COM make(const uint8_t*, const uint8_t*, void** o) { *o = new Msg; return 0; }
} host;
struct Handler : Unk {
    COM begin(uint32_t) { return 0; }
    COM perform(uint32_t, double) { return 0; }
    COM end(uint32_t) { return 0; }
    COM restart(int32_t) { return 0; }
} handler;
struct Stream : Unk { // what a host saves a song in
    std::string s;
    size_t at = 0;
    COM read(void* p, int32_t n, int32_t* got) { const int32_t k = (int32_t)std::min<size_t>(n, s.size() - at); memcpy(p, s.data() + at, k); at += k; if (got) *got = k; return 0; }
    COM write(void* p, int32_t n, int32_t* did) { s.append((char*)p, n); if (did) *did = n; return 0; }
    COM seek(int64_t, int32_t, int64_t*) { return 1; }
    COM tell(int64_t*) { return 1; }
    double value(const std::string& key) const { const size_t i = s.find(std::string(1, 0) + key + std::string(1, 0)); return i == std::string::npos ? -99 : atof(s.c_str() + i + key.size() + 2); }
};
struct Frame : Unk {
    COM resize(void*, void*) { return 0; }
} frame;
static LONG WINAPI crash(EXCEPTION_POINTERS* e)
{
    printf("CRASH %08lx at %p\n", e->ExceptionRecord->ExceptionCode, e->ExceptionRecord->ExceptionAddress);
    fflush(stdout);
    ExitProcess(3);
}
int main(int c, char** v)
{
    SetUnhandledExceptionFilter(crash);
    HMODULE m = LoadLibraryA(v[1]);
    if (!m) return printf("does not load: %lu\n", GetLastError()), 1;
    if (auto init = (bool (*)())GetProcAddress(m, "InitDll")) printf("InitDll %d\n", init());
    void* f = ((void* (*)())GetProcAddress(m, "GetPluginFactory"))();
    const int n = FN(f, 4, int32_t)(f);
    Info info{}, first{};
    for (int i = 0; i < n; ++i) {
        FN(f, 5, int32_t, int32_t, Info*)(f, i, &info);
        printf("class %d: %s / %s\n", i, info.cat, info.name);
        if (!i) first = info;
    }
    Tuid comp, ctl, proc, conn;
    id(comp, 0xE831FF31, 0xF2D54301, 0x928EBBEE, 0x25697802);
    id(ctl, 0xDCD7BBE3, 0x7742448D, 0xA874AACC, 0x979C759E);
    id(proc, 0x42043F99, 0xB7DA453C, 0xA569E79D, 0x9AAEC33D);
    id(conn, 0x70A4156F, 0x6E6E4026, 0x989148BF, 0xAA60D8D1);
    void *k = nullptr, *e = nullptr, *p = nullptr;
    int r = FN(f, 6, int32_t, const uint8_t*, const uint8_t*, void**)(f, first.cid, comp, &k);
    printf("component %d %p\n", r, k);
    r = FN(k, 3, int32_t, void*)(k, &host);
    printf("initialize %d\n", r);
    if (FN(k, 0, int32_t, const uint8_t*, void**)(k, ctl, &e) != 0 || !e) {
        Tuid cc;
        FN(k, 5, int32_t, uint8_t*)(k, cc);
        FN(f, 6, int32_t, const uint8_t*, const uint8_t*, void**)(f, cc, ctl, &e);
        FN(e, 3, int32_t, void*)(e, &host);
        void *a = nullptr, *b = nullptr;
        FN(k, 0, int32_t, const uint8_t*, void**)(k, conn, &a);
        FN(e, 0, int32_t, const uint8_t*, void**)(e, conn, &b);
        if (a && b) FN(a, 3, int32_t, void*)(a, b), FN(b, 3, int32_t, void*)(b, a);
    }
    FN(e, 16, int32_t, void*)(e, &handler);
    printf("parameters %d\n", FN(e, 8, int32_t)(e));
    FN(k, 0, int32_t, const uint8_t*, void**)(k, proc, &p);
    Setup s{0, 0, 512, 48000};
    printf("setup %d\n", FN(p, 7, int32_t, Setup*)(p, &s));
    FN(k, 10, int32_t, int32_t, int32_t, int32_t, uint8_t)(k, 0, 1, 0, 1);
    FN(k, 11, int32_t, uint8_t)(k, 1);
    FN(p, 8, int32_t, uint8_t)(p, 1);
    static float a[4][512];
    float *ib[2] = {a[0], a[1]}, *ob[2] = {a[2], a[3]};
    Bus in{2, 0, ib}, out{2, 0, ob};
    Data d{0, 0, 512, 1, 1, &in, &out, nullptr, nullptr, nullptr, nullptr, nullptr};
    auto play = [&] { return FN(p, 9, int32_t, Data*)(p, &d); };
    printf("process %d\n", play());
    { // a new one has the sharp attack and the open filter of Init; a song from before those settings had neither
        Stream fresh, song, back;
        FN(k, 13, int32_t, void*)(k, &fresh);
        const auto z = [](const char* t) { return std::string(t) + std::string(1, 0); };
        song.s = z("__dpf_parameters_begin__") + z("ctrl_level") + z("0.7") + z("filter_free") + z("0") + z("__dpf_parameters_end__") + "\xfe";
        const int r = FN(k, 12, int32_t, void*)(k, &song);
        FN(k, 13, int32_t, void*)(k, &back);
        const bool ok = fresh.value("gate_attack") == 0 && fresh.value("filter_base") > 0.8 && r == 0 && back.value("filter_base") == 0 && back.value("gate_attack") > 0.3 && std::fabs(back.value("ctrl_level") - 0.7) < 1e-4;
        printf("old song %s (%d: new %g %g, old %g %g %g)\n", ok ? "kept" : "CHANGED", r, fresh.value("filter_base"), fresh.value("gate_attack"), back.value("filter_base"), back.value("gate_attack"), back.value("ctrl_level"));
        fresh.at = 0;
        FN(k, 12, int32_t, void*)(k, &fresh);
        Stream named = fresh; // the name of the sound comes back with the song, and is there when the window opens
        named.at = 0;
        const std::string was = z("sound") + z(""), now = z("sound") + z("f:Five Heralds\n");
        const size_t i = named.s.find(was);
        if (i != std::string::npos) named.s.replace(i, was.size(), now);
        FN(k, 12, int32_t, void*)(k, &named);
        Stream again;
        FN(k, 13, int32_t, void*)(k, &again);
        printf("sound name %s\n", again.s.find(now) != std::string::npos ? "kept" : "LOST");
    }
    WNDCLASSA wc{};
    wc.lpfnWndProc = DefWindowProcA;
    wc.lpszClassName = "winhost";
    wc.hbrBackground = (HBRUSH)GetStockObject(WHITE_BRUSH);
    RegisterClassA(&wc);
    const double secs = c > 2 ? atof(v[2]) : 6;
    for (int go = 0; go < 2; ++go) {
        void* w = FN(e, 17, void*, const char*)(e, "editor");
        printf("view %p\n", w);
        FN(w, 12, int32_t, void*)(w, &frame);
        Rect q{};
        FN(w, 9, int32_t, Rect*)(w, &q);
        printf("size %d x %d\n", (int)(q.r - q.l), (int)(q.b - q.t));
        HWND h = CreateWindowA("winhost", "winhost", WS_POPUP | WS_VISIBLE, 0, 0, q.r - q.l, q.b - q.t, nullptr, nullptr, nullptr, nullptr);
        printf("attached %d\n", FN(w, 4, int32_t, void*, const char*)(w, h, "HWND"));
        for (int want : {900, 700, 300}) { // a smaller window, as a host asks for it
            Rect r = q;
            r.r = r.l + want, r.b = r.t + want * (q.b - q.t) / (q.r - q.l);
            FN(w, 14, int32_t, Rect*)(w, &r);
            SetWindowPos(h, nullptr, 0, 0, r.r - r.l, r.b - r.t, SWP_NOMOVE | SWP_NOZORDER);
            FN(w, 10, int32_t, Rect*)(w, &r);
            Rect g{};
            FN(w, 9, int32_t, Rect*)(w, &g);
            printf("asked for %d, got %d x %d\n", want, (int)(g.r - g.l), (int)(g.b - g.t));
        }
        fflush(stdout);
        const DWORD t0 = GetTickCount();
        MSG msg;
        while (GetTickCount() - t0 < secs * 1000) {
            while (PeekMessageA(&msg, nullptr, 0, 0, PM_REMOVE)) TranslateMessage(&msg), DispatchMessageA(&msg);
            play();
            Sleep(10);
        }
        FN(w, 5, int32_t)(w);
        FN(w, 2, uint32_t)(w);
        DestroyWindow(h);
        printf("closed\n");
        fflush(stdout);
    }
    return 0;
}
