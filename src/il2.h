/* il2cpp の関数。GameAssembly.dll のエクスポート名から引く（番地は書かない） */
#pragma once
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <stdint.h>
#include "MinHook.h"
typedef void *P;
#define IL2FUNCS(X) \
 X(P, domain_get, (void)) \
 X(P *, domain_get_assemblies, (P, size_t *)) \
 X(P, assembly_get_image, (P)) \
 X(const char *, image_get_name, (P)) \
 X(size_t, image_get_class_count, (P)) \
 X(P, image_get_class, (P, size_t)) \
 X(P, class_from_name, (P, const char *, const char *)) \
 X(const char *, class_get_name, (P)) \
 X(const char *, class_get_namespace, (P)) \
 X(P, class_get_parent, (P)) \
 X(P, class_get_declaring_type, (P)) \
 X(P, class_get_nested_types, (P, P *)) \
 X(P, class_get_methods, (P, P *)) \
 X(P, class_get_fields, (P, P *)) \
 X(P, class_get_method_from_name, (P, const char *, int)) \
 X(P, class_get_field_from_name, (P, const char *)) \
 X(P, class_get_type, (P)) \
 X(P, class_from_type, (P)) \
 X(int, class_is_assignable_from, (P, P)) \
 X(const char *, method_get_name, (P)) \
 X(P, method_get_return_type, (P)) \
 X(uint32_t, method_get_param_count, (P)) \
 X(P, method_get_param, (P, uint32_t)) \
 X(uint32_t, method_get_flags, (P, uint32_t *)) \
 X(const char *, field_get_name, (P)) \
 X(size_t, field_get_offset, (P)) \
 X(P, field_get_type, (P)) \
 X(int, field_get_flags, (P)) \
 X(void, field_static_get_value, (P, void *)) \
 X(char *, type_get_name, (P)) \
 X(P, type_get_object, (P)) \
 X(void, free, (P)) \
 X(P, object_get_class, (P)) \
 X(P, object_new, (P)) \
 X(P, object_unbox, (P)) \
 X(P, string_new_utf16, (const wchar_t *, int32_t)) \
 X(P, array_new, (P, uintptr_t)) \
 X(uint32_t, array_length, (P)) \
 X(P, runtime_invoke, (P, P, P *, P *)) \
 X(void, runtime_class_init, (P)) \
 X(uint32_t, gchandle_new, (P, int)) \
 X(P, resolve_icall, (const char *)) \
 X(void, gc_wbarrier_set_field, (P, P *, P))
#define X(r, n, a) typedef r (*n##_t) a; extern n##_t il_##n;
IL2FUNCS(X)
#undef X
#ifdef TDJP_TEST
void jlog(const char *fmt, ...);
void test_pump(void);
void test_init(void);
#else
#define jlog(...) ((void)0)
#endif
int il2_load(HMODULE ga);
P il2_class(const char *ns, const char *name);
P il2_method(P klass, const char *name, int argc);
int il2_off(P klass, const char *field);
int il2_hook(P method, void *detour, void **orig);
int il2_hook_ptr(void *t, void *detour, void **orig);
#define STR_LEN(s) (*(int32_t *)((char *)(s) + 16))
#define STR_W(s) ((wchar_t *)((char *)(s) + 20))
#define FLD(o, off, t) (*(t *)((char *)(o) + (off)))
