/* Ten Dates 日本語化 version.dll
   Unity が il2cpp_init を取りに来たところで差し替え、初期化が済んだ直後にクラスとメソッドを名前で探して組み込む。 */
#include "il2.h"
void proxy_init(void);
static FARPROC (WINAPI *o_gpa)(HMODULE, LPCSTR);
static int (*o_init)(const char *);
static HMODULE g_ga;
HINSTANCE g_inst;
void game_init(void);
#ifdef TDJP_TEST
void test_early(void);
#endif
static int h_init(const char *d)
{
    int r;
#ifdef TDJP_TEST
    test_early();
#endif
    r = o_init(d);
    jlog("il2cpp_init %d", r);
    if (il2_load(g_ga)) {
#ifndef TDJP_HELP
        game_init();
#endif
#ifdef TDJP_TEST
        test_init();
#endif
    }
    return r;
}
#ifdef TDJP_TEST
FARPROC test_ri(FARPROC r);
void test_early(void);
static int steam_false(void) { return 0; }
#endif
static FARPROC WINAPI h_gpa(HMODULE m, LPCSTR n)
{
    FARPROC r = o_gpa(m, n);
    if (r && ((ULONG_PTR)n >> 16) && !strcmp(n, "il2cpp_init") && !o_init) {
        g_ga = m; o_init = (int (*)(const char *))r;
        return (FARPROC)h_init;
    }
#ifdef TDJP_TEST
    /* 試験版は Steam につながない（実績・プレイ時間に触れない） */
    if (r && ((ULONG_PTR)n >> 16) && !strcmp(n, "il2cpp_runtime_invoke") && m == g_ga) return test_ri(r);
    if (r && ((ULONG_PTR)n >> 16) && !strncmp(n, "SteamAPI_", 9)) {
        jlog("steam %s", n);
        if (!strcmp(n, "SteamAPI_Init") || !strcmp(n, "SteamAPI_RestartAppIfNecessary")) return (FARPROC)steam_false;
    }
#endif
    return r;
}
BOOL WINAPI DllMain(HINSTANCE h, DWORD r, LPVOID p)
{
    (void)p;
    if (r == DLL_PROCESS_ATTACH) {
        wchar_t exe[1024], *b;
        DisableThreadLibraryCalls(h);
        g_inst = h;
        proxy_init();
        GetModuleFileNameW(NULL, exe, 1024);
        b = wcsrchr(exe, L'\\');
        if (!b || _wcsicmp(b + 1, L"TenDates.exe")) return TRUE;
        if (MH_Initialize() == MH_OK && MH_CreateHookApi(L"kernel32", "GetProcAddress", h_gpa, (LPVOID *)&o_gpa) == MH_OK)
            MH_EnableHook(MH_ALL_HOOKS);
        jlog("start");
    }
    return TRUE;
}
