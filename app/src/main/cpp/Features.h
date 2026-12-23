#pragma once
#include <cstdint>
#include <cstddef>

struct Vec2 {
    float x{0.0f};
    float y{0.0f};

    Vec2() = default;
    Vec2(float x_, float y_) : x(x_), y(y_) {}

    Vec2 operator+(const Vec2& o) const { return {x + o.x, y + o.y}; }
    Vec2 operator-(const Vec2& o) const { return {x - o.x, y - o.y}; }
    Vec2 operator*(float s) const { return {x * s, y * s}; }

    float len2() const { return x * x + y * y; }
    float len() const;
    Vec2 norm() const;
};

struct PlayerSlot {
    void* obj{nullptr};
    Vec2 pos{};
    Vec2 vel{};
    int hp{0};
    int maxHp{0};
    int team{-1};
    bool isLocal{false};
    bool valid{false};
};

struct ProjectileSlot {
    void* obj{nullptr};
    Vec2 pos{};
    Vec2 vel{};
    void* owner{nullptr};
    bool valid{false};
};

namespace Features {
    void OnPlayerUpdate(void* playerObj);
    void OnProjectileUpdate(void* projObj);
    void OnBattleTick(void* battleObj);
    void Reset();
    const char* Status();
}
