#include "il2.h"
#define X(r, n, a) n##_t il_##n;
IL2FUNCS(X)
#undef X
int il2_load(HMODULE ga)
{
    int ok = 1;
#define X(r, n, a) if (!(il_##n = (n##_t)GetProcAddress(ga, "il2cpp_" #n))) { jlog("missing il2cpp_" #n); ok = 0; }
    IL2FUNCS(X)
#undef X
    return ok;
}
/* どのアセンブリにあってもよいよう全部のイメージから名前で探す */
P il2_class(const char *ns, const char *name)
{
    size_t n = 0;
    P *as = il_domain_get_assemblies(il_domain_get(), &n);
    for (size_t i = 0; i < n; i++) {
        P k = il_class_from_name(il_assembly_get_image(as[i]), ns, name);
        if (k) return k;
    }
    jlog("class not found: %s.%s", ns, name);
    return NULL;
}
P il2_method(P k, const char *name, int argc)
{
    P m = k ? il_class_get_method_from_name(k, name, argc) : NULL;
    if (!m) jlog("method not found: %s/%d", name, argc);
    return m;
}
int il2_off(P k, const char *f)
{
    P x = k ? il_class_get_field_from_name(k, f) : NULL;
    if (!x) { jlog("field not found: %s", f); return -1; }
    return (int)il_field_get_offset(x);
}
/* MethodInfo の先頭は実体の番地 */
int il2_hook(P m, void *detour, void **orig)
{
    return il2_hook_ptr(m ? *(void **)m : NULL, detour, orig);
}
int il2_hook_ptr(void *t, void *detour, void **orig)
{
    int r;
    if (!t) { jlog("hook target missing"); return 0; }
    r = MH_CreateHook(t, detour, orig);
    if (r == MH_OK) r = MH_EnableHook(t);
    if (r != MH_OK) { jlog("hook failed %p %d", t, r); return 0; }
    return 1;
}
