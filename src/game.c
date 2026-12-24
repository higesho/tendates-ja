/* 文章・字幕・フォントの差し替え。場所はすべて名前で探す（番地は持たない）。
   ・LocalizationFile の英語（en / en_hh）の欄を、起動時にメモリの上だけで日本語に書きかえる
   ・SubtitleParser.Parse が作った字幕の一覧の文だけを日本語に入れかえる（時刻はゲームのもの）
   ・日本語フォント（DLL の中）から TMP の動的フォントを作り、予備のフォントとして足す */
#include "il2.h"
extern HINSTANCE g_inst;

/* ---- 訳文の表: u32 件数, {u64 鍵, u32 位置, u32 長さ}[件数], UTF-16 の文 ---- */
#pragma pack(push, 4)
typedef struct { uint64_t k; uint32_t off, len; } Ent;
#pragma pack(pop)
static const Ent *g_ent; static uint32_t g_n; static const wchar_t *g_txt;
static const void *res(int id, DWORD *n)
{
    HRSRC r = FindResourceA(g_inst, MAKEINTRESOURCEA(id), MAKEINTRESOURCEA(10));
    if (!r) return NULL;
    *n = SizeofResource(g_inst, r);
    return LockResource(LoadResource(g_inst, r));
}
static uint64_t fnv(uint64_t h, const wchar_t *s, int n, int skip)
{
    for (int i = 0; i < n; i++) {
        wchar_t c = s[i];
        if (skip && (c == L' ' || c == L'\r' || c == L'\n' || c == L'\t' || c == 0xfeff)) continue;
        h = (h ^ (c & 255)) * 0x100000001b3ull;
        h = (h ^ (c >> 8)) * 0x100000001b3ull;
    }
    return h;
}
static uint64_t mkkey(wchar_t kind, const wchar_t *name, int nn, int occ, const wchar_t *en, int ne)
{
    wchar_t t[3] = {0x1f, (wchar_t)occ, 0x1f};
    uint64_t h = fnv(0xcbf29ce484222325ull, &kind, 1, 0);
    h = fnv(h, t, 1, 0); h = fnv(h, name, nn, 0); h = fnv(h, t, 3, 0);
    return fnv(h, en, ne, 1);
}
static const Ent *find(uint64_t k)
{
    uint32_t a = 0, b = g_n;
    while (a < b) { uint32_t m = (a + b) / 2; if (g_ent[m].k < k) a = m + 1; else b = m; }
    return a < g_n && g_ent[a].k == k ? &g_ent[a] : NULL;
}
static P jstr(const Ent *e) { return il_string_new_utf16(g_txt + e->off, (int)e->len); }

/* ---- 一覧（List<T>）の中身 ---- */
#define LIST_N(l) (*(int32_t *)((char *)(l) + 0x18))
#define LIST_A(l) (*(P *)((char *)(l) + 0x10))
#define ARR(a, i) (((P *)((char *)(a) + 0x20))[i])
static void setref(P obj, P *slot, P v) { il_gc_wbarrier_set_field(obj, slot, v); }
static int streq(P s, const wchar_t *w) { int n = (int)wcslen(w); return s && STR_LEN(s) == n && !wmemcmp(STR_W(s), w, n); }
P call(P m, P obj, P *a)
{
    P exc = NULL, r = il_runtime_invoke(m, obj, a, &exc);
    if (exc) { jlog("exception in %s: %s", il_method_get_name(m), il_class_get_name(il_object_get_class(exc))); return NULL; }
    return r;
}

/* ---- フォント ---- */
static P g_font[2], g_bytes[2], g_fa[2];
static int (*ld_bytes)(P, int);
static int (*ld_bytes_f)(P, int, int);
static int (*o_lf1)(P, int);
static int (*o_lf2)(P, int, int);
static int ours(P f) { return f && f == g_font[0] ? 1 : f && f == g_font[1] ? 2 : 0; }
static int ld(int i, int size) { return ld_bytes ? ld_bytes(g_bytes[i], size) : ld_bytes_f(g_bytes[i], size, 0); }
static int h_lf1(P f, int size) { int i = ours(f); return i ? ld(i - 1, size) : o_lf1(f, size); }
static int h_lf2(P f, int size, int face) { int i = ours(f); return i ? ld(i - 1, size) : o_lf2(f, size, face); }

static P method_with(P k, const char *name, int argc, int at, const char *type)
{
    P it = NULL, m;
    while (k && (m = il_class_get_methods(k, &it))) {
        char *t; int ok;
        if (strcmp(il_method_get_name(m), name) || (int)il_method_get_param_count(m) != argc) continue;
        t = il_type_get_name(il_method_get_param(m, at)); ok = t && !strcmp(t, type); il_free(t);
        if (ok) return m;
    }
    jlog("method not found: %s(%s)", name, type);
    return NULL;
}
static void keep(P o)
{
    static void (*hf)(P, int);
    if (!hf) hf = (void (*)(P, int))il_resolve_icall("UnityEngine.Object::set_hideFlags(UnityEngine.Object,UnityEngine.HideFlags)");
    if (hf && o) hf(o, 61);
}
static void list_add(P owner, int off, P item, int front)
{
    P l = FLD(owner, off, P), k, m;
    if (!l) { jlog("null list"); return; }
    k = il_object_get_class(l);
    if (front) { int z = 0; P a[2]; a[0] = &z; a[1] = item; m = il2_method(k, "Insert", 2); if (m) { call(m, l, a); return; } }
    m = il2_method(k, "Add", 1);
    if (m) call(m, l, &item);
}
static int make_fonts(void)
{
    static int done;
    void (*mkfont)(P, P); P kf, kfe, kb, kfa, cf, m; int sz = 64, pad = 6, mode = 4165, w = 2048, h = 2048, pop = 1; char multi = 1;
    if (done) return g_fa[0] != NULL;
    done = 1;
    kf = il2_class("UnityEngine", "Font"); kfe = il2_class("UnityEngine.TextCore.LowLevel", "FontEngine");
    kb = il2_class("System", "Byte"); kfa = il2_class("TMPro", "TMP_FontAsset");
    if (!kf || !kfe || !kb || !kfa) return 0;
#define FE "UnityEngine.TextCore.LowLevel.FontEngine::"
    ld_bytes = (int (*)(P, int))il_resolve_icall(FE "LoadFontFace_With_Size_FromSourceFontFile_Internal(System.Byte[],System.Int32)");
    ld_bytes_f = (int (*)(P, int, int))il_resolve_icall(FE "LoadFontFace_With_Size_And_FaceIndex_FromSourceFontFile_Internal(System.Byte[],System.Int32,System.Int32)");
    jlog("font loaders %p %p", ld_bytes, ld_bytes_f);
    if (!ld_bytes && !ld_bytes_f) return 0;
    /* ラッパーは呼び出し元に展開されることがあるので、エンジン側の本体に組み込む */
    if (!il2_hook_ptr(il_resolve_icall(FE "LoadFontFace_With_Size_FromFont_Internal(UnityEngine.Font,System.Int32)"), h_lf1, (void **)&o_lf1)) return 0;
    il2_hook_ptr(il_resolve_icall(FE "LoadFontFace_With_Size_and_FaceIndex_FromFont_Internal(UnityEngine.Font,System.Int32,System.Int32)"), h_lf2, (void **)&o_lf2);
    mkfont = (void (*)(P, P))il_resolve_icall("UnityEngine.Font::Internal_CreateFont(UnityEngine.Font,System.String)");   /* C# 側の作成処理は削られているので、エンジンの本体を呼ぶ */
    cf = method_with(kfa, "CreateFontAsset", 8, 0, "UnityEngine.Font");
    if (!mkfont || !cf) return 0;
    for (int i = 0; i < 2; i++) {
        DWORD n = 0; const void *d = res(20 + i, &n); P a[8], fa;
        if (!d) return 0;
        g_bytes[i] = il_array_new(kb, n); il_gchandle_new(g_bytes[i], 1);
        memcpy((char *)g_bytes[i] + 0x20, d, n);
        g_font[i] = il_object_new(kf); il_gchandle_new(g_font[i], 1);
        mkfont(g_font[i], NULL); keep(g_font[i]);
        a[0] = g_font[i]; a[1] = &sz; a[2] = &pad; a[3] = &mode; a[4] = &w; a[5] = &h; a[6] = &pop; a[7] = &multi;
        fa = call(cf, NULL, a);
        jlog("font asset %d = %p", i, fa);
        if (!fa) return 0;
        il_gchandle_new(fa, 1); keep(fa); g_fa[i] = fa;
        { int om = il2_off(il_class_get_parent(kfa), "material"), ot = il2_off(kfa, "m_AtlasTexture");
          if (om > 0) keep(FLD(fa, om, P)); if (ot > 0) keep(FLD(fa, ot, P)); }
    }
    /* どのフォントに字がなくても、最後に日本語フォントを見る */
    { P ks = il2_class("TMPro", "TMP_Settings"), s; m = il2_method(ks, "get_instance", 0);
      s = m ? call(m, NULL, NULL) : NULL;
      if (s) list_add(s, il2_off(ks, "m_fallbackFontAssets"), g_fa[0], 0); }
    return 1;
}

/* ---- 画面の文章 ---- */
static int is_en(P id) { return streq(id, L"en") || streq(id, L"en_hh"); }
static void patch_file(P f)
{
    static P seen;
    P kl = il2_class("WalesInteractive.Localization", "LocalizationFileLanguage"), kf, langs, keys; int oid, oval, oobj;
    P kfa = il2_class("TMPro", "TMP_FontAsset");
    if (!f || f == seen) return;
    seen = f;
    if (!make_fonts()) { jlog("no font: stay English"); g_n = 0; return; }
    kf = il_object_get_class(f);
    langs = FLD(f, il2_off(kf, "Languages"), P); keys = FLD(f, il2_off(kf, "Keys"), P);
    oid = il2_off(kl, "Id"); oval = il2_off(kl, "Values"); oobj = il2_off(kl, "Objects");
    if (!langs || !keys || oid < 0 || oval < 0) return;
    for (int i = 0; i < LIST_N(langs); i++) {
        P L = ARR(LIST_A(langs), i), v = FLD(L, oval, P), ob = oobj > 0 ? FLD(L, oobj, P) : NULL; int hit = 0;
        if (!is_en(FLD(L, oid, P)) || !v) continue;
        for (int j = 0; j < LIST_N(v) && j < LIST_N(keys); j++) {
            P a = LIST_A(v), e = ARR(a, j), k = ARR(LIST_A(keys), j); const Ent *x;
            if (!e || !k || !STR_LEN(e)) continue;
            x = find(mkkey(L'U', STR_W(k), STR_LEN(k), 0, STR_W(e), STR_LEN(e)));
            if (x) { setref(a, &ARR(a, j), jstr(x)); hit++; }
            else jlog("ui miss %.*S", STR_LEN(k), STR_W(k));
        }
        jlog("language %d: %d texts", i, hit);
        /* 英語用フォントの予備の先頭に日本語フォントを足す。太字には太字を当てる */
        for (int j = 0; ob && j < LIST_N(ob); j++) {
            P o = ARR(LIST_A(ob), j), t; static P did[16]; static int nd; int q, bold;
            if (!o || il_object_get_class(o) != kfa) continue;
            for (q = 0; q < nd && did[q] != o; q++);
            if (q < nd || nd == 16) continue;
            did[nd++] = o;
            t = call(il2_method(il2_class("UnityEngine", "Object"), "get_name", 0), o, NULL);
            bold = t && wcsstr(STR_W(t), L"Bold") != NULL;
            jlog("font %S bold=%d", t ? STR_W(t) : L"?", bold);
            list_add(o, il2_off(kfa, "m_FallbackFontAssetTable"), g_fa[bold], 1);
        }
    }
}
static int g_olf;
static void see_system(P s) { if (s && g_olf > 0) patch_file(FLD(s, g_olf, P)); }
static P (*o_get)(P, P, P, P);
static P h_get(P f, P a, P b, P m) { patch_file(f); return o_get(f, a, b, m); }
static P (*o_curlang)(P, P);
static P h_curlang(P s, P m) { see_system(s); return o_curlang(s, m); }
static P (*o_deflang)(P, P);
static P h_deflang(P s, P m) { see_system(s); return o_deflang(s, m); }

/* Ten Dates は起動時に文章を別の表へ写し取る。その前に書きかえておく */
static void (*o_cache)(P, P);
static void h_cache(P s, P m) { see_system(s); o_cache(s, m); }
static void (*o_cacheo)(P, P);
static void h_cacheo(P s, P m) { see_system(s); o_cacheo(s, m); }

/* ---- 字幕 ---- */
static wchar_t g_sub[260]; static int g_subn; static int g_oname = -1, g_otext;
static char (*o_load)(P, P, uint64_t, P, P);
P g_loader;   /* 試験用 */
static char h_load(P s, P name, uint64_t loc, P cb, P m)
{
    g_subn = 0; g_loader = s;
    if (name && STR_LEN(name) < 256) {
        const wchar_t *w = STR_W(name); int n = STR_LEN(name), a = 0;
        for (int i = 0; i < n; i++) if (w[i] == L'/' || w[i] == L'\\') a = i + 1;
        for (int i = a; i < n && w[i] != L'.'; i++) g_sub[g_subn++] = towlower(w[i]);
        g_sub[g_subn] = 0;
        jlog("subtitle load %S", w);
    }
    return o_load(s, name, loc, cb, m);
}
int g_hit, g_miss;
static char (*o_parse)(P, P, P);
static char h_parse(P text, P list, P m)
{
    char r = o_parse(text, list, m);
    if (list && g_subn && g_n) {
        static uint64_t seen[1024]; int ns = 0, n = LIST_N(list); P a = LIST_A(list);
        for (int i = 0; i < n; i++) {
            P s = ARR(a, i), t = s ? FLD(s, g_otext, P) : NULL; uint64_t k0; int occ = 0; const Ent *x;
            if (!t) continue;
            k0 = mkkey(L'S', g_sub, g_subn, 0, STR_W(t), STR_LEN(t));
            for (int j = 0; j < ns; j++) occ += seen[j] == k0;
            if (ns < 1024) seen[ns++] = k0;
            x = occ ? find(mkkey(L'S', g_sub, g_subn, occ, STR_W(t), STR_LEN(t))) : NULL;
            if (!x) x = find(k0);
            if (x) { setref(s, &FLD(s, g_otext, P), jstr(x)); g_hit++; }
            else { g_miss++; jlog("sub miss %S: %.*S", g_sub, STR_LEN(t), STR_W(t)); }
        }
    }
    return r;
}

/* ---- 翻訳表を通らず画面に直に置かれた文字（広告、Loading） ---- */
static int g_tmt = -1, g_tfs = -1, g_tfb = -1;
static void (*o_tawake)(P, P);
static void h_tawake(P t, P m)
{
    P s = g_tmt > 0 && g_n ? FLD(t, g_tmt, P) : NULL;
    if (s && STR_LEN(s) > 1 && STR_LEN(s) < 200) {
        const Ent *x = find(mkkey(L'T', L"", 0, 0, STR_W(s), STR_LEN(s)));
        if (x && make_fonts()) setref(t, &FLD(t, g_tmt, P), jstr(x));
    }
    o_tawake(t, m);
}

void game_init(void)
{
    DWORD n = 0; const char *d = res(10, &n);
    P ks, kf, kl, kp;
    if (!d) { jlog("no text"); return; }
    g_n = *(uint32_t *)d; g_ent = (const Ent *)(d + 4); g_txt = (const wchar_t *)(d + 4 + g_n * sizeof(Ent));
    jlog("texts %u", g_n);
    ks = il2_class("WalesInteractive.Localization", "LocalizationSystem");
    kf = il2_class("WalesInteractive.Localization", "LocalizationFile");
    kl = il2_class("WalesInteractive.Subtitles", "SubtitleLoader");
    kp = il2_class("WalesInteractive.Subtitles", "SubtitleParser");
    g_otext = il2_off(il2_class("WalesInteractive.Subtitles", "Subtitle"), "text");
    if (!ks || !kf || !kl || !kp || g_otext < 0) return;
    g_olf = il2_off(ks, "LocalizationFile");
    il2_hook(il2_method(kf, "Get", 2), h_get, (void **)&o_get);
    il2_hook(il2_method(ks, "get_CurrentLanguage", 0), h_curlang, (void **)&o_curlang);
    il2_hook(il2_method(ks, "GetDefaultLanguage", 0), h_deflang, (void **)&o_deflang);
    il2_hook(il2_method(ks, "CacheValues", 0), h_cache, (void **)&o_cache);
    il2_hook(il2_method(ks, "CacheObjects", 0), h_cacheo, (void **)&o_cacheo);
    il2_hook(il2_method(kl, "Load", 3), h_load, (void **)&o_load);
    il2_hook(il2_method(kp, "Parse", 2), h_parse, (void **)&o_parse);
    g_tmt = il2_off(il2_class("TMPro", "TMP_Text"), "m_text"); g_tfs = il2_off(il2_class("TMPro", "TMP_Text"), "m_fontSize"); g_tfb = il2_off(il2_class("TMPro", "TMP_Text"), "m_fontSizeBase");
    il2_hook(il2_method(il2_class("TMPro", "TextMeshProUGUI"), "Awake", 0), h_tawake, (void **)&o_tawake);
}
