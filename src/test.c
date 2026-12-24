/* 試験版だけに入る部分（配布しない） */
#ifdef TDJP_TEST
#include "il2.h"
#include <ctype.h>
static FILE *g_log;
void jlog(const char *fmt, ...)
{
    va_list ap;
    if (!g_log) g_log = fopen("_jp\\capture\\tdjp.log", "w");
    if (!g_log) return;
    va_start(ap, fmt); vfprintf(g_log, fmt, ap); va_end(ap);
    fputc('\n', g_log); fflush(g_log);
}
static void tn(FILE *f, P t) { char *s = il_type_get_name(t); fputs(s ? s : "?", f); if (s) il_free(s); }
static void dump(void)
{
    HMODULE ga = GetModuleHandleA("GameAssembly.dll");
    size_t n = 0;
    P *as = il_domain_get_assemblies(il_domain_get(), &n);
    FILE *f = fopen("_jp\\work\\dump.txt", "w");
    for (size_t i = 0; i < n; i++) {
        P im = il_assembly_get_image(as[i]);
        const char *in = il_image_get_name(im);
        if (!strncmp(in, "mscorlib", 8) || !strncmp(in, "System", 6) || !strncmp(in, "Newton", 6) || !strncmp(in, "XGam", 4)) continue;
        for (size_t c = 0; c < il_image_get_class_count(im); c++) {
            P k = il_image_get_class(im, c), it = NULL, x, d = il_class_get_declaring_type(k), p = il_class_get_parent(k);
            fprintf(f, "\n[%s] %s.%s%s%s : %s\n", in, il_class_get_namespace(k), d ? il_class_get_name(d) : "", d ? "/" : "", il_class_get_name(k), p ? il_class_get_name(p) : "");
            while ((x = il_class_get_fields(k, &it))) {
                fprintf(f, "  F %s%x ", il_field_get_flags(x) & 16 ? "S" : "", (int)il_field_get_offset(x));
                tn(f, il_field_get_type(x)); fprintf(f, " %s\n", il_field_get_name(x));
            }
            it = NULL;
            while ((x = il_class_get_methods(k, &it))) {
                uint32_t q; char *a = *(char **)x;
                fprintf(f, "  M %s%x ", il_method_get_flags(x, &q) & 16 ? "S" : "", a ? (unsigned)(a - (char *)ga) : 0);
                tn(f, il_method_get_return_type(x)); fprintf(f, " %s(", il_method_get_name(x));
                for (uint32_t j = 0; j < il_method_get_param_count(x); j++) { if (j) fputs(", ", f); tn(f, il_method_get_param(x, j)); }
                fputs(")\n", f);
            }
        }
    }
    fclose(f);
    jlog("dump done");
}
static BOOL CALLBACK ren_cb(HWND h, LPARAM l)
{
    DWORD pid; char cls[64];
    GetWindowThreadProcessId(h, &pid); GetClassNameA(h, cls, sizeof cls);
    if (pid == GetCurrentProcessId() && !strcmp(cls, "UnityWndClass")) { SetWindowTextA(h, "TDJP_TEST"); *(int *)l = 1; }
    return TRUE;
}
static DWORD WINAPI ren_thread(LPVOID p)
{
    (void)p;
    for (;;) { int found = 0; EnumWindows(ren_cb, (LPARAM)&found); Sleep(found ? 2000 : 200); }
}

/* ---- 撮影: Present の直前にバックバッファを BMP に書く ---- */
#define COBJMACROS
#include <d3d11.h>
#include <dxgi.h>
static wchar_t g_shot[600]; static volatile LONG g_want;
static HRESULT (WINAPI *o_present)(IDXGISwapChain *, UINT, UINT);
static void save_shot(IDXGISwapChain *sc)
{
    ID3D11Texture2D *bb = NULL, *st = NULL; ID3D11Device *dv = NULL; ID3D11DeviceContext *cx = NULL;
    D3D11_TEXTURE2D_DESC d; D3D11_MAPPED_SUBRESOURCE mp;
    if (FAILED(IDXGISwapChain_GetBuffer(sc, 0, &IID_ID3D11Texture2D, (void **)&bb))) return;
    IDXGISwapChain_GetDevice(sc, &IID_ID3D11Device, (void **)&dv);
    ID3D11Device_GetImmediateContext(dv, &cx);
    ID3D11Texture2D_GetDesc(bb, &d);
    d.Usage = D3D11_USAGE_STAGING; d.BindFlags = 0; d.CPUAccessFlags = D3D11_CPU_ACCESS_READ; d.MiscFlags = 0;
    if (SUCCEEDED(ID3D11Device_CreateTexture2D(dv, &d, NULL, &st))) {
        ID3D11DeviceContext_CopyResource(cx, (ID3D11Resource *)st, (ID3D11Resource *)bb);
        if (SUCCEEDED(ID3D11DeviceContext_Map(cx, (ID3D11Resource *)st, 0, D3D11_MAP_READ, 0, &mp))) {
            FILE *f = _wfopen(g_shot, L"wb"); BITMAPFILEHEADER h = {0x4d42}; BITMAPINFOHEADER i = {sizeof i};
            int bgr = d.Format == DXGI_FORMAT_B8G8R8A8_UNORM || d.Format == DXGI_FORMAT_B8G8R8A8_UNORM_SRGB || d.Format == DXGI_FORMAT_B8G8R8A8_TYPELESS;
            if (f) {
                h.bfOffBits = sizeof h + sizeof i; h.bfSize = h.bfOffBits + d.Width * d.Height * 4;
                i.biWidth = d.Width; i.biHeight = -(LONG)d.Height; i.biPlanes = 1; i.biBitCount = 32;
                fwrite(&h, sizeof h, 1, f); fwrite(&i, sizeof i, 1, f);
                for (UINT y = 0; y < d.Height; y++) {
                    unsigned char *p = (unsigned char *)mp.pData + y * mp.RowPitch;
                    if (!bgr) for (UINT x = 0; x < d.Width; x++) { unsigned char t = p[x * 4]; p[x * 4] = p[x * 4 + 2]; p[x * 4 + 2] = t; }
                    fwrite(p, 4, d.Width, f);
                }
                fclose(f);
            }
            ID3D11DeviceContext_Unmap(cx, (ID3D11Resource *)st, 0);
        }
        ID3D11Texture2D_Release(st);
    }
    ID3D11DeviceContext_Release(cx); ID3D11Device_Release(dv); ID3D11Texture2D_Release(bb);
}
static HRESULT WINAPI h_present(IDXGISwapChain *sc, UINT a, UINT b)
{
    if (g_want == 1) { save_shot(sc); g_want = 2; }
    return o_present(sc, a, b);
}
static void hook_present(void)
{
    HWND w = CreateWindowA("STATIC", "x", WS_POPUP, 0, 0, 8, 8, NULL, NULL, NULL, NULL);
    DXGI_SWAP_CHAIN_DESC d = {0}; IDXGISwapChain *sc = NULL; ID3D11Device *dv = NULL; ID3D11DeviceContext *cx = NULL;
    HRESULT (WINAPI *mk)(IDXGIAdapter *, D3D_DRIVER_TYPE, HMODULE, UINT, const D3D_FEATURE_LEVEL *, UINT, UINT, const DXGI_SWAP_CHAIN_DESC *, IDXGISwapChain **, ID3D11Device **, D3D_FEATURE_LEVEL *, ID3D11DeviceContext **) =
        (void *)GetProcAddress(LoadLibraryA("d3d11.dll"), "D3D11CreateDeviceAndSwapChain");
    d.BufferCount = 1; d.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM; d.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT; d.OutputWindow = w; d.SampleDesc.Count = 1; d.Windowed = TRUE;
    if (SUCCEEDED(mk(NULL, D3D_DRIVER_TYPE_HARDWARE, NULL, 0, NULL, 0, D3D11_SDK_VERSION, &d, &sc, &dv, NULL, &cx))) {
        void *t = (*(void ***)sc)[8];
        if (MH_CreateHook(t, h_present, (void **)&o_present) == MH_OK) MH_EnableHook(t);
        IDXGISwapChain_Release(sc); ID3D11DeviceContext_Release(cx); ID3D11Device_Release(dv);
        jlog("present hooked");
    } else jlog("no dummy swapchain");
    DestroyWindow(w);
}
/* ---- 音を出さない ---- */
static HRESULT (WINAPI *o_cci)(REFCLSID, LPUNKNOWN, DWORD, REFIID, LPVOID *);
static HRESULT WINAPI h_cci(REFCLSID c, LPUNKNOWN u, DWORD x, REFIID i, LPVOID *o)
{
    if (c->Data1 == 0xBCDE0395) { *o = NULL; return REGDB_E_CLASSNOTREG; }
    return o_cci(c, u, x, i, o);
}
static void h_quit(void) { jlog("quit ignored"); }
/* ---- 命令 ---- */
P call(P m, P obj, P *a);
static FILE *g_o; static DWORD g_main; static P g_objs;
static void ps(P s) { if (s) { char b[8192]; int n = WideCharToMultiByte(CP_UTF8, 0, STR_W(s), STR_LEN(s), b, 8191, NULL, NULL); b[n] = 0; for (char *c = b; *c; c++) if (*c == '\n') fputs("\\n", g_o); else if (*c != '\r') fputc(*c, g_o); } }
static P all(const char *ns, const char *cn, int *n)
{
    static P (*fa)(P); P k = il2_class(ns, cn), a;
    static P (*f2)(P, char);
    if (!fa && !f2) {
        fa = (P (*)(P))il_resolve_icall("UnityEngine.ResourcesAPIInternal::FindObjectsOfTypeAll(System.Type)");
        if (!fa) fa = (P (*)(P))il_resolve_icall("UnityEngine.Resources::FindObjectsOfTypeAll(System.Type)");
        f2 = (P (*)(P, char))il_resolve_icall("UnityEngine.Object::FindObjectsOfType(System.Type,System.Boolean)");
        jlog("find %p %p", fa, f2);
    }
    a = !k ? NULL : f2 ? f2(il_type_get_object(il_class_get_type(k)), 1) : fa ? fa(il_type_get_object(il_class_get_type(k))) : NULL;
    *n = a ? (int)il_array_length(a) : 0;
    if (!*n && k && fa) { a = fa(il_type_get_object(il_class_get_type(k))); *n = a ? (int)il_array_length(a) : 0; }   /* 隠しオブジェクト */
    return a;
}
static P m0(P o, const char *n) { P m = il2_method(il_object_get_class(o), n, 0); return m ? call(m, o, NULL) : NULL; }
static int mb(P o, const char *n) { P r = m0(o, n); return r ? *(char *)il_object_unbox(r) : 0; }
static float mf(P o, const char *n) { P r = m0(o, n); return r ? *(float *)il_object_unbox(r) : 0; }
static P jstr8(const char *s) { wchar_t w[2000]; int n = MultiByteToWideChar(CP_UTF8, 0, s, -1, w, 2000); return il_string_new_utf16(w, n - 1); }
static int alpha_ok(P o) { (void)o; return 1; }
static void texts(int all_)
{
    int n; P a = all("TMPro", "TextMeshProUGUI", &n);
    for (int i = 0; i < n; i++) {
        P o = ((P *)((char *)a + 32))[i], t; float *r;
        if (!mb(o, "get_isActiveAndEnabled") && !all_) continue;
        t = m0(o, "get_text"); if (!t || !STR_LEN(t)) continue;
        fprintf(g_o, "%s", alpha_ok(o) ? "V " : "- "); ps(m0(o, "get_name"));
        r = (float *)il_object_unbox(m0(m0(o, "get_rectTransform"), "get_rect"));
        fprintf(g_o, "\tbox %.0fx%.0f draw %.0fx%.0f size %.0f auto%d\t", r[2], r[3], mf(o, "get_renderedWidth"), mf(o, "get_renderedHeight"), mf(o, "get_fontSize"), mb(o, "get_enableAutoSizing"));
        ps(t); fputc('\n', g_o);
    }
    a = all("UnityEngine.UI", "Text", &n);
    for (int i = 0; i < n; i++) {
        P o = ((P *)((char *)a + 32))[i], t;
        if (!mb(o, "get_isActiveAndEnabled") && !all_) continue;
        t = m0(o, "get_text"); if (!t || !STR_LEN(t)) continue;
        fputs("T ", g_o); ps(m0(o, "get_name")); fputc('\t', g_o); ps(t); fputc('\n', g_o);
    }
}
static void run(char *l)
{
    char *a = strchr(l, ' '); int n; if (a) *a++ = 0; else a = "";
    if (!strcmp(l, "texts")) texts(*a);
    else if (!strcmp(l, "shot")) { MultiByteToWideChar(CP_UTF8, 0, a, -1, g_shot, 600); g_want = 1; }
    else if (!strcmp(l, "stat")) { extern int g_hit, g_miss; fprintf(g_o, "sub hit %d miss %d\n", g_hit, g_miss); }
    else if (!strcmp(l, "hash")) {
        char b[600]; FILE *f = fopen("_jp\\work\\names.txt", "r"), *w = fopen("_jp\\work\\hashes.txt", "w");
        P m = il2_method(il2_class("WalesInteractive.Video", "VideoLoader"), "HashFilename", 1);
        while (f && fgets(b, 600, f)) { P s, r; b[strcspn(b, "\r\n")] = 0; s = jstr8(b); r = call(m, NULL, &s); fprintf(w, "%s\t%.*S\n", b, r ? STR_LEN(r) : 0, r ? STR_W(r) : L""); }
        if (f) fclose(f); fclose(w);
    } else if (!strcmp(l, "buttons") || !strcmp(l, "press")) {
        P k = all("WalesInteractive.UI", "ButtonControl", &n);
        for (int i = 0; i < n; i++) {
            P o = ((P *)((char *)k + 32))[i], nm, tx; char b[300]; int c, tn;
            if (!mb(o, "get_isActiveAndEnabled")) continue;
            nm = m0(o, "get_name"); (void)tx; (void)tn;
            c = WideCharToMultiByte(CP_UTF8, 0, STR_W(nm), STR_LEN(nm), b, 299, NULL, NULL); b[c] = 0;
            if (l[0] == 'b') fprintf(g_o, "%d %s\n", i, b);
            else if (atoi(a) == i && (isdigit((unsigned char)*a)) || !strcmp(a, b)) { fprintf(g_o, "press %s\n", b); m0(o, "Press"); break; }
        }
    } else if (!strcmp(l, "do")) {   /* do 名前空間.クラス メソッド [文字列|#整数] : 最初に見つかったものに対して呼ぶ */
        char c[200], m[200], v[600] = "", *d; P k, o, mt, p[1]; int iv, cnt;
        sscanf(a, "%199s %199s %599[^\n]", c, m, v); d = strrchr(c, '.'); *d++ = 0;
        k = all(c, d, &n); cnt = v[0] ? 1 : 0;
        for (int i = 0; i < n; i++) {
            o = ((P *)((char *)k + 32))[i]; if (!mb(o, "get_isActiveAndEnabled")) continue;
            mt = il2_method(il_object_get_class(o), m, cnt); if (!mt) break;
            if (v[0] == '#') { iv = atoi(v + 1); p[0] = &iv; } else p[0] = jstr8(v);
            call(mt, o, cnt ? p : NULL); fprintf(g_o, "called %s.%s\n", d, m); break;
        }
    } else if (!strcmp(l, "suball")) {   /* suball en|en_hh : 全部の字幕をゲームの読み込みに通し、照合もれを数える */
        extern int g_hit, g_miss; extern P g_loader; P k = il2_class("WalesInteractive.Subtitles", "SubtitleSource"), o0, fo; char b[600], nf[600]; FILE *f; int files = 0;
        if (!g_loader) { fputs("no loader\n", g_o); return; }
        o0 = g_loader; fo = m0(o0, "get_SubtitleFolder"); fputs("folder ", g_o); ps(fo); fputc('\n', g_o); jlog("suball folder ok");
        WideCharToMultiByte(CP_UTF8, 0, STR_W(fo), -1, b, 600, NULL, NULL); strcpy(nf, b);
        g_hit = g_miss = 0; f = fopen("_jp\\work\\names.txt", "r");
        while (f && fgets(b, 600, f)) { P s; b[strcspn(b, "\r\n")] = 0; s = il_object_new(k); call(il2_method(k, ".ctor", 0), s, NULL); { P lm = il2_method(k, "LoadSubtitles", 2); (*(char (**)(P, P, uint64_t, P))lm)(s, jstr8(b), 0, lm); } files++; }
        if (f) fclose(f);
        fprintf(g_o, "%s files %d hit %d miss %d\n", nf, files, g_hit, g_miss);
    } else if (!strcmp(l, "opt")) {   /* opt 言語 字幕の大きさ 背景色 文字色 : 設定を変えてゲームに知らせる */
        char lg[20]; int sz, hc, fg = 0; P a1 = all("WalesInteractive.Game", "SaveManager", &n), o, g; void *pp[1];
        if (!n) { fputs("no SaveManager\n", g_o); return; }
        sscanf(a, "%19s %d %d %d", lg, &sz, &hc, &fg); o = m0(((P *)((char *)a1 + 32))[0], "get_Options"); if (!o) { fputs("no options\n", g_o); return; }
        g = il_object_get_class(o); *(P *)((char *)o + il2_off(g, "Language")) = jstr8(lg); *(int *)((char *)o + il2_off(g, "SubtitleSize")) = sz;
        *(int *)((char *)o + il2_off(g, "SubtitleBackground")) = hc; *(int *)((char *)o + il2_off(g, "SubtitleForeground")) = fg; *(char *)((char *)o + il2_off(g, "Subtitles")) = 1;
        a1 = all("WalesInteractive.Localization", "LocalizationSystem", &n); fprintf(g_o, "loc %d\n", n); pp[0] = jstr8(lg);
        if (n) call(il2_method(il_object_get_class(((P *)((char *)a1 + 32))[0]), "set_CurrentLanguage", 1), ((P *)((char *)a1 + 32))[0], pp);
        a1 = all("WalesInteractive.Game", "GameLogic", &n); pp[0] = o; if (n) call(il2_method(il_object_get_class(((P *)((char *)a1 + 32))[0]), "OptionsChanged", 1), ((P *)((char *)a1 + 32))[0], pp);
    } else if (!strcmp(l, "subtext")) {   /* subtext 文 : 字幕欄に文を出す（⏎ で改行） */
        P a1 = all("WalesInteractive.Game", "ChoicePanel", &n), x; char *q; void *pp[1]; while ((q = strstr(a, "\xe2\x8f\x8e"))) { q[0] = '\n'; memmove(q + 1, q + 3, strlen(q + 3) + 1); }
        x = jstr8(a); pp[0] = x;
        for (int i = 0; i < n; i++) { P o = ((P *)((char *)a1 + 32))[i]; if (mb(o, "get_isActiveAndEnabled")) call(il2_method(il_object_get_class(o), "UpdateSubtitleText", 1), o, pp); }
    } else if (!strcmp(l, "fit")) {   /* fit 部品名 : work/fit.txt の「ID<TAB>文」を全部測り work/fitout.txt に ID<TAB>幅<TAB>高さ */
        P a1 = all("TMPro", "TextMeshProUGUI", &n), t = NULL; char b[4000]; FILE *f, *w; int c = 0;
        for (int i = 0; i < n && !t; i++) { P o = ((P *)((char *)a1 + 32))[i]; char nm[200]; P s = m0(o, "get_name"); WideCharToMultiByte(CP_UTF8, 0, STR_W(s), -1, nm, 200, NULL, NULL); if (!strcmp(nm, a) && mb(o, "get_isActiveAndEnabled")) t = o; }
        if (!t) { fputs("no such text\n", g_o); return; }
        fprintf(g_o, "size %.1f max %.1f\n", mf(t, "get_fontSize"), mf(t, "get_fontSizeMax"));
        f = fopen("_jp\\work\\fit.txt", "rb"); w = fopen("_jp\\work\\fitout.txt", "wb");
        while (f && fgets(b, 4000, f)) { char *q, *z = strchr(b, '\t'); void *pp[1]; P r; float *v; if (!z) continue; *z++ = 0; z[strcspn(z, "\r\n")] = 0;
            while ((q = strstr(z, "\xe2\x8f\x8e"))) { q[0] = '\n'; memmove(q + 1, q + 3, strlen(q + 3) + 1); }
            pp[0] = jstr8(z); r = call(il2_method(il_object_get_class(t), "GetPreferredValues", 1), t, pp); v = (float *)il_object_unbox(r); fprintf(w, "%s\t%.0f\t%.0f\n", b, v[0], v[1]); c++; }
        if (f) fclose(f); fclose(w); fprintf(g_o, "measured %d\n", c);
    } else if (!strcmp(l, "names")) {
        char c[200], *d; P k; strncpy(c, a, 199); c[199] = 0; d = strrchr(c, '.'); *d++ = 0; k = all(c, d, &n);
        for (int i = 0; i < n; i++) { P o = ((P *)((char *)k + 32))[i]; ps(m0(o, "get_name")); fputc('\n', g_o); }
    } else fprintf(g_o, "? %s\n", l);
}
static P (*o_ri)(P, P, P *, P *);
static P h_ri(P m, P o, P *a, P *e)
{
    static ULONGLONG t; static int in; P r = o_ri(m, o, a, e); ULONGLONG now;
    if (in || GetCurrentThreadId() != g_main || (now = GetTickCount64()) < t) return r;
    t = now + 50; in = 1;
    if (g_o && g_want != 1) { fputs("#done\n", g_o); fclose(g_o); g_o = NULL; MoveFileExA("_jp\\work\\out.t", "_jp\\work\\out.txt", MOVEFILE_REPLACE_EXISTING); g_want = 0; }
    if (!g_o && GetFileAttributesA("_jp\\work\\cmd.txt") != INVALID_FILE_ATTRIBUTES) {
        static char b[65536]; FILE *f = fopen("_jp\\work\\cmd.txt", "rb"); size_t n;
        if (f) {
            n = fread(b, 1, 65535, f); b[n] = 0; fclose(f); DeleteFileA("_jp\\work\\cmd.txt");
            g_o = fopen("_jp\\work\\out.t", "w");
            for (char *l = strtok(b, "\r\n"); l; ) { char *nx = l + strlen(l) + 1; run(l); l = strtok(nx < b + n ? nx : b + n, "\r\n"); }
        }
    }
    in = 0;
    return r;
}
FARPROC test_ri(FARPROC r) { if (!o_ri) o_ri = (P (*)(P, P, P *, P *))r; return (FARPROC)h_ri; }
void test_early(void)
{
    LoadLibraryA("ole32.dll");
    if (MH_CreateHookApi(L"ole32", "CoCreateInstance", h_cci, (void **)&o_cci) == MH_OK) MH_EnableHook(MH_ALL_HOOKS);
}
/* ---- セーブは Steam ではなく _jp\work\save に置く ---- */
static int g_cb = -1, g_fn;
static void savepath(P name, char *o) { char b[300]; int n = WideCharToMultiByte(CP_UTF8, 0, STR_W(name), STR_LEN(name), b, 299, NULL, NULL); b[n] = 0; for (char *c = b; *c; c++) if (*c == '/' || *c == '\\' || *c == ':') *c = '_'; sprintf(o, "_jp\\work\\save\\%s", b); }
static char h_loadmove(P it, P m)
{
    char p[400]; FILE *f; P cb = FLD(it, g_cb, P), s = NULL; (void)m;
    savepath(FLD(it, g_fn, P), p);
    if ((f = fopen(p, "rb"))) { long n; wchar_t *w; fseek(f, 0, SEEK_END); n = ftell(f) / 2; rewind(f); w = malloc(n * 2 + 2); fread(w, 2, n, f); fclose(f); s = il_string_new_utf16(w, n); free(w); }
    jlog("load %s %s", p, s ? "ok" : "none");
    call(il2_method(il_object_get_class(cb), "Invoke", 1), cb, &s);
    return 0;
}
static void h_save(P t, P name, P data, P x, P m)
{
    char p[400]; FILE *f; (void)t; (void)x; (void)m; savepath(name, p); jlog("save %s", p);
    if (data && (f = fopen(p, "wb"))) { fwrite(STR_W(data), 2, STR_LEN(data), f); fclose(f); }
}
static void h_del(P t, P name, P m) { char p[400]; (void)t; (void)m; savepath(name, p); jlog("delete %s", p); remove(p); }
static char h_steam(P t, uint32_t a, P m) { (void)t; (void)a; (void)m; return 1; }
static int h_zero(P m) { (void)m; return 0; }
static P h_null(P m) { (void)m; return NULL; }
static P h_lang(P m) { (void)m; return il_string_new_utf16(L"english", 7); }
static void hook_save(void)
{
    static void *o0, *o4, *o5, *o6;
    il2_hook(il2_method(il2_class("Steamworks", "SteamApps"), "get_CurrentBetaName", 0), h_null, &o6);
    il2_hook(il2_method(il2_class("Steamworks", "SteamApps"), "get_BuildId", 0), h_zero, &o4);
    il2_hook(il2_method(il2_class("Steamworks", "SteamUtils"), "get_SteamUILanguage", 0), h_lang, &o5);
    static void *o1, *o2, *o3; P k = il2_class("WalesInteractive.Save", "SaveSystemSteam"), it = NULL, c;
    CreateDirectoryA("_jp\\work\\save", NULL);
    il2_hook(il2_method(il2_class("", "SteamManager"), "Initialize", 1), h_steam, &o0);
    while ((c = il_class_get_nested_types(k, &it))) if (strstr(il_class_get_name(c), "LoadFromFile")) {
        g_cb = il2_off(c, "callback"); g_fn = il2_off(c, "filename");
        il2_hook(il2_method(c, "MoveNext", 0), h_loadmove, &o1);
    }
    il2_hook(il2_method(k, "SaveToFile", 3), h_save, &o2);
    il2_hook(il2_method(k, "DeleteFile", 1), h_del, &o3);
}
void test_init(void)
{
    hook_save();
    static void *oq;
    g_main = GetCurrentThreadId();
    CreateThread(NULL, 0, ren_thread, NULL, 0, NULL);
    hook_present();
    if (GetEnvironmentVariableA("TDJP_DUMP", NULL, 0)) dump();
    il2_hook(il2_method(il2_class("UnityEngine", "Application"), "Quit", 0), h_quit, &oq);
}
#endif
