#include <jni.h>
#include <pthread.h>
#include <unistd.h>
#include <android/log.h>
#include <dobby.h>

#include "Il2Cpp.h"
#include "Offsets.h"
#include "Menu.h"
#include "Features.h"

#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, "bsmod", __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, "bsmod", __VA_ARGS__)

// --- Hook trampolines ---
static void (*orig_PlayerUpdate)(void* self) = nullptr;
static void (*orig_ProjectileUpdate)(void* self) = nullptr;
static void (*orig_BattleUpdate)(void* self) = nullptr;

static void hk_PlayerUpdate(void* self) {
    if (self) {
        Features::OnPlayerUpdate(self);
    }
    if (orig_PlayerUpdate) {
        orig_PlayerUpdate(self);
    }
}

static void hk_ProjectileUpdate(void* self) {
    if (self) {
        Features::OnProjectileUpdate(self);
    }
    if (orig_ProjectileUpdate) {
        orig_ProjectileUpdate(self);
    }
}

static void hk_BattleUpdate(void* self) {
    // Run game tick first so positions/velocities are fresh.
    if (orig_BattleUpdate) {
        orig_BattleUpdate(self);
    }
    Features::OnBattleTick(self);
}

static bool InstallHook(uintptr_t rva, void* hk, void** orig, const char* name) {
    void* target = Il2Cpp::ResolveRva(rva);
    if (!target) {
        LOGI("skip hook %s (rva not set)", name);
        return false;
    }
    int r = DobbyHook(target, hk, orig);
    if (r != 0) {
        LOGE("hook %s failed: %d", name, r);
        return false;
    }
    LOGI("hooked %s at %p", name, target);
    return true;
}

static void* InitThread(void*) {
    // Wait for libil2cpp.so to be mapped (game loads it early).
    for (int i = 0; i < 50; ++i) {
        if (Il2Cpp::Init()) break;
        usleep(200 * 1000); // 200ms, bounded (10s total)
    }

    if (Il2Cpp::ImageBase() == 0) {
        LOGE("il2cpp init failed (base still 0)");
        return nullptr;
    }

    void* domain = Il2Cpp::DomainGet();
    Il2Cpp::ThreadAttach(domain);

    // Install hooks (safe no-ops when RVAs are 0).
    InstallHook(Offsets::RVA_PLAYER_UPDATE,     reinterpret_cast<void*>(hk_PlayerUpdate),     reinterpret_cast<void**>(&orig_PlayerUpdate),     "PlayerUpdate");
    InstallHook(Offsets::RVA_PROJECTILE_UPDATE, reinterpret_cast<void*>(hk_ProjectileUpdate), reinterpret_cast<void**>(&orig_ProjectileUpdate), "ProjectileUpdate");
    InstallHook(Offsets::RVA_BATTLE_UPDATE,     reinterpret_cast<void*>(hk_BattleUpdate),     reinterpret_cast<void**>(&orig_BattleUpdate),     "BattleUpdate");

    LOGI("bsmod init done. base=%p", reinterpret_cast<void*>(Il2Cpp::ImageBase()));
    return nullptr;
}

__attribute__((constructor))
static void OnLoad() {
    pthread_t t{};
    if (pthread_create(&t, nullptr, InitThread, nullptr) == 0) {
        pthread_detach(t);
    } else {
        LOGE("failed to start init thread");
    }
}

// JNI bridge for MenuService
extern "C" JNIEXPORT void JNICALL
Java_com_ollie_bsmod_MenuService_nativeSetFeature(JNIEnv*, jclass, jint id, jboolean on) {
    g_menu.set(static_cast<int>(id), static_cast<bool>(on));
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_ollie_bsmod_MenuService_nativeGetFeature(JNIEnv*, jclass, jint id) {
    return static_cast<jboolean>(g_menu.get(static_cast<int>(id)));
}

extern "C" JNIEXPORT jstring JNICALL
Java_com_ollie_bsmod_MenuService_nativeStatus(JNIEnv* env, jclass) {
    return env->NewStringUTF(Features::Status());
}
