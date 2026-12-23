#pragma once
#include <atomic>
#include <cstdint>

enum FeatureId : int {
    F_AIMBOT = 0,
    F_AIM_PREDICT = 1,
    F_AUTO_DODGE = 2,
    F_DODGE_PROJECTILES = 3,
    F_SHOW_STATUS = 4,
    F_COUNT = 5
};

struct MenuState {
    std::atomic<bool> enabled[F_COUNT];

    MenuState() {
        for (int i = 0; i < F_COUNT; ++i) {
            enabled[i].store(false, std::memory_order_relaxed);
        }
        enabled[F_AIMBOT].store(true, std::memory_order_relaxed);
        enabled[F_AIM_PREDICT].store(true, std::memory_order_relaxed);
        enabled[F_AUTO_DODGE].store(true, std::memory_order_relaxed);
        enabled[F_DODGE_PROJECTILES].store(true, std::memory_order_relaxed);
    }

    bool get(int id) const {
        if (id < 0 || id >= F_COUNT) return false;
        return enabled[id].load(std::memory_order_relaxed);
    }

    void set(int id, bool v) {
        if (id < 0 || id >= F_COUNT) return;
        enabled[id].store(v, std::memory_order_relaxed);
    }
};

inline MenuState g_menu;
