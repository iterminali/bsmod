#include "Features.h"
#include "Offsets.h"
#include "Menu.h"

#include <android/log.h>
#include <cmath>
#include <cstring>
#include <mutex>
#include <cstdio>

#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, "bsmod", __VA_ARGS__)

namespace {
    std::mutex g_mtx;
    PlayerSlot g_players[Offsets::MAX_PLAYERS];
    ProjectileSlot g_projectiles[Offsets::MAX_PROJECTILES];
    int g_playerCount = 0;
    int g_projCount = 0;
    int g_localIndex = -1;
    char g_status[160] = "waiting for hooks / offsets";

    template <typename T>
    T Read(void* base, int32_t off) {
        if (!base || off <= 0) return T{};
        T v{};
        std::memcpy(&v, reinterpret_cast<uint8_t*>(base) + off, sizeof(T));
        return v;
    }

    template <typename T>
    void Write(void* base, int32_t off, const T& v) {
        if (!base || off <= 0) return;
        std::memcpy(reinterpret_cast<uint8_t*>(base) + off, &v, sizeof(T));
    }

    int FindPlayer(void* obj) {
        for (int i = 0; i < g_playerCount; ++i) {
            if (g_players[i].obj == obj) return i;
        }
        return -1;
    }

    int FindProjectile(void* obj) {
        for (int i = 0; i < g_projCount; ++i) {
            if (g_projectiles[i].obj == obj) return i;
        }
        return -1;
    }
}

float Vec2::len() const {
    return std::sqrt(len2());
}

Vec2 Vec2::norm() const {
    float l = len();
    if (l <= 0.0001f) return {0.0f, 0.0f};
    return {x / l, y / l};
}

namespace Features {

static Vec2 PredictPos(const PlayerSlot& target, const PlayerSlot& local, float projectileSpeed) {
    if (!g_menu.get(F_AIM_PREDICT) || projectileSpeed <= 0.001f) {
        return target.pos;
    }
    Vec2 toTarget = target.pos - local.pos;
    float dist = toTarget.len();
    float t = dist / projectileSpeed;
    if (t > Offsets::PREDICT_MAX_SECONDS) t = Offsets::PREDICT_MAX_SECONDS;
    // Linear prediction: pos + vel * t (first-order; good baseline for most shots).
    return target.pos + (target.vel * t);
}

static int PickAimTarget(const PlayerSlot& local) {
    int best = -1;
    float bestD2 = Offsets::AIM_RADIUS_UNITS * Offsets::AIM_RADIUS_UNITS;
    for (int i = 0; i < g_playerCount; ++i) {
        const auto& p = g_players[i];
        if (!p.valid || p.isLocal || p.hp <= 0) continue;
        if (local.team >= 0 && p.team == local.team) continue;
        float d2 = (p.pos - local.pos).len2();
        if (d2 < bestD2) {
            bestD2 = d2;
            best = i;
        }
    }
    return best;
}

static bool ComputeDodge(const PlayerSlot& local, Vec2& outMove) {
    // Dodge nearest threatening projectile by moving perpendicular to its velocity.
    float bestD2 = Offsets::DODGE_RADIUS_UNITS * Offsets::DODGE_RADIUS_UNITS;
    const ProjectileSlot* threat = nullptr;

    for (int i = 0; i < g_projCount; ++i) {
        const auto& pr = g_projectiles[i];
        if (!pr.valid) continue;
        if (pr.owner == local.obj) continue; // don't dodge own shots

        Vec2 rel = pr.pos - local.pos;
        float d2 = rel.len2();
        if (d2 > bestD2) continue;

        // Threat check: projectile moving toward us (dot < 0).
        float toward = rel.x * pr.vel.x + rel.y * pr.vel.y;
        if (toward >= 0.0f) continue;

        bestD2 = d2;
        threat = &pr;
    }

    if (!threat) return false;

    Vec2 v = threat->vel.norm();
    // Two perpendiculars; pick the one that moves away from projectile current pos.
    Vec2 left{-v.y, v.x};
    Vec2 right{v.y, -v.x};
    Vec2 rel = threat->pos - local.pos;
    float dl = left.x * rel.x + left.y * rel.y;
    float dr = right.x * rel.x + right.y * rel.y;
    outMove = (dl < dr) ? left : right;
    return true;
}

void OnPlayerUpdate(void* playerObj) {
    if (!playerObj) return;
    std::lock_guard<std::mutex> lk(g_mtx);

    int idx = FindPlayer(playerObj);
    if (idx < 0) {
        if (g_playerCount >= Offsets::MAX_PLAYERS) return;
        idx = g_playerCount++;
        g_players[idx] = PlayerSlot{};
        g_players[idx].obj = playerObj;
    }

    auto& p = g_players[idx];
    p.valid = true;
    p.pos.x = Read<float>(playerObj, Offsets::OFF_POS_X);
    p.pos.y = Read<float>(playerObj, Offsets::OFF_POS_Y);
    p.vel.x = Read<float>(playerObj, Offsets::OFF_VEL_X);
    p.vel.y = Read<float>(playerObj, Offsets::OFF_VEL_Y);
    p.hp = Read<int>(playerObj, Offsets::OFF_HP);
    p.maxHp = Read<int>(playerObj, Offsets::OFF_MAX_HP);
    p.team = Read<int>(playerObj, Offsets::OFF_TEAM);
    p.isLocal = Read<bool>(playerObj, Offsets::OFF_IS_OWN);
    if (p.isLocal) {
        g_localIndex = idx;
    }
}

void OnProjectileUpdate(void* projObj) {
    if (!projObj || !g_menu.get(F_DODGE_PROJECTILES)) return;
    std::lock_guard<std::mutex> lk(g_mtx);

    int idx = FindProjectile(projObj);
    if (idx < 0) {
        if (g_projCount >= Offsets::MAX_PROJECTILES) {
            // recycle oldest slot (simple ring head)
            idx = 0;
        } else {
            idx = g_projCount++;
        }
        g_projectiles[idx] = ProjectileSlot{};
        g_projectiles[idx].obj = projObj;
    }

    auto& pr = g_projectiles[idx];
    pr.valid = true;
    pr.pos.x = Read<float>(projObj, Offsets::OFF_POS_X);
    pr.pos.y = Read<float>(projObj, Offsets::OFF_POS_Y);
    pr.vel.x = Read<float>(projObj, Offsets::OFF_VEL_X);
    pr.vel.y = Read<float>(projObj, Offsets::OFF_VEL_Y);
    pr.owner = Read<void*>(projObj, Offsets::OFF_PROJ_OWNER);
}

void OnBattleTick(void* /*battleObj*/) {
    std::lock_guard<std::mutex> lk(g_mtx);
    if (g_localIndex < 0 || g_localIndex >= g_playerCount) {
        std::snprintf(g_status, sizeof(g_status), "no local player (fill Offsets.h)");
        return;
    }

    auto& local = g_players[g_localIndex];
    if (!local.valid) {
        std::snprintf(g_status, sizeof(g_status), "local invalid");
        return;
    }

    // Auto aim: pick closest enemy, predict, compute aim direction.
    // Application point: write aim dir to OFF_AIM_X/Y when those offsets are filled.
    if (g_menu.get(F_AIMBOT)) {
        int targetIdx = PickAimTarget(local);
        if (targetIdx >= 0) {
            float projSpeed = 8.0f; // FILL: read from current brawler/attack if exposed
            Vec2 aimPoint = PredictPos(g_players[targetIdx], local, projSpeed);
            Vec2 dir = (aimPoint - local.pos).norm();
            if (Offsets::OFF_AIM_X > 0 && Offsets::OFF_AIM_Y > 0) {
                Write<float>(local.obj, Offsets::OFF_AIM_X, dir.x);
                Write<float>(local.obj, Offsets::OFF_AIM_Y, dir.y);
            }
        }
    }

    // Auto dodge: compute escape vector away from nearest incoming projectile.
    // Application point: write move dir to OFF_MOVE_X/Y when those offsets are filled.
    if (g_menu.get(F_AUTO_DODGE)) {
        Vec2 dodge{0.0f, 0.0f};
        if (ComputeDodge(local, dodge)) {
            if (Offsets::OFF_MOVE_X > 0 && Offsets::OFF_MOVE_Y > 0) {
                Write<float>(local.obj, Offsets::OFF_MOVE_X, dodge.x);
                Write<float>(local.obj, Offsets::OFF_MOVE_Y, dodge.y);
            }
        }
    }

    std::snprintf(g_status, sizeof(g_status), "p:%d proj:%d local:%s aim:%d dodge:%d",
                  g_playerCount, g_projCount, local.valid ? "yes" : "no",
                  g_menu.get(F_AIMBOT) ? 1 : 0,
                  g_menu.get(F_AUTO_DODGE) ? 1 : 0);
}

void Reset() {
    std::lock_guard<std::mutex> lk(g_mtx);
    g_playerCount = 0;
    g_projCount = 0;
    g_localIndex = -1;
    std::memset(g_players, 0, sizeof(g_players));
    std::memset(g_projectiles, 0, sizeof(g_projectiles));
    std::snprintf(g_status, sizeof(g_status), "reset");
}

const char* Status() {
    return g_status;
}

} // namespace Features
