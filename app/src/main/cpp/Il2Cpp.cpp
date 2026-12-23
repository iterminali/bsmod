#include "Il2Cpp.h"
#include "Offsets.h"

#include <dlfcn.h>
#include <link.h>
#include <android/log.h>
#include <pthread.h>
#include <cstring>

#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, "bsmod", __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, "bsmod", __VA_ARGS__)

namespace {
    void* g_il2cpp = nullptr;
    uintptr_t g_base = 0;

    using domain_get_t = void* (*)();
    using thread_attach_t = void* (*)(void*);
    domain_get_t p_domain_get = nullptr;
    thread_attach_t p_thread_attach = nullptr;

    int PhdrCb(struct dl_phdr_info* info, size_t, void*) {
        if (info && info->dlpi_name && std::strstr(info->dlpi_name, "libil2cpp.so")) {
            g_base = static_cast<uintptr_t>(info->dlpi_addr);
            return 1;
        }
        return 0;
    }
}

namespace Il2Cpp {

bool Init() {
    if (g_il2cpp && g_base != 0) return true;

    g_il2cpp = dlopen("libil2cpp.so", RTLD_NOW | RTLD_NOLOAD);
    if (!g_il2cpp) {
        g_il2cpp = dlopen("libil2cpp.so", RTLD_NOW);
    }
    if (!g_il2cpp) {
        LOGE("libil2cpp.so not found");
        return false;
    }

    p_domain_get = reinterpret_cast<domain_get_t>(dlsym(g_il2cpp, Offsets::IL2CPP_DOMAIN_GET));
    p_thread_attach = reinterpret_cast<thread_attach_t>(dlsym(g_il2cpp, Offsets::IL2CPP_THREAD_ATTACH));

    g_base = 0;
    dl_iterate_phdr(PhdrCb, nullptr);

    LOGI("il2cpp base=%p domain_get=%p thread_attach=%p",
         reinterpret_cast<void*>(g_base),
         reinterpret_cast<void*>(p_domain_get),
         reinterpret_cast<void*>(p_thread_attach));
    return g_base != 0;
}

void* DomainGet() {
    return p_domain_get ? p_domain_get() : nullptr;
}

void* ThreadAttach(void* domain) {
    return (p_thread_attach && domain) ? p_thread_attach(domain) : nullptr;
}

uintptr_t ImageBase() {
    return g_base;
}

void* ResolveRva(uintptr_t rva) {
    if (rva == 0 || g_base == 0) return nullptr;
    return reinterpret_cast<void*>(g_base + rva);
}

} // namespace Il2Cpp
