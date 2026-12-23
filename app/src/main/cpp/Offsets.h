#pragma once
#include <cstdint>
#include <cstddef>

/*
 * OFFSETS — ONE BLOCK. Update per Brawl Stars version.
 * Source: Il2CppDumper (dump.cs / script.json) for the matching game build.
 *
 * How to refresh:
 *   1) Pull libil2cpp.so + global-metadata.dat from the APK.
 *   2) Run Il2CppDumper -> dump.cs.
 *   3) Search names below and paste RVA/field offsets here.
 *
 * Names are stable more often than numbers; numbers move every update.
 * 0 means "not set" -> hook is skipped safely (no crash).
 */
namespace Offsets {
    // libil2cpp.so exports (resolved by name, no hardcoded RVA)
    constexpr const char* IL2CPP_DOMAIN_GET        = "il2cpp_domain_get";
    constexpr const char* IL2CPP_THREAD_ATTACH     = "il2cpp_thread_attach";
    constexpr const char* IL2CPP_CLASS_FROM_NAME  = "il2cpp_class_from_name";
    constexpr const char* IL2CPP_CLASS_GET_METHOD  = "il2cpp_class_get_method_from_name";
    constexpr const char* IL2CPP_FIELD_GET_OFFSET  = "il2cpp_field_get_offset";
    constexpr const char* IL2CPP_CLASS_GET_FIELD   = "il2cpp_class_get_field_from_name";

    // Game class/method names (from dump.cs). Verify after each update.
    constexpr const char* IMG_ASSEMBLY             = "Assembly-CSharp.dll";
    constexpr const char* CLS_LOGIC_PLAYER         = "LogicCharacter";      // FILL: confirm name in dump.cs
    constexpr const char* CLS_LOGIC_PROJECTILE     = "LogicProjectile";     // FILL: confirm name in dump.cs
    constexpr const char* CLS_BATTLE_MANAGER       = "BattleScreen";        // FILL: confirm name in dump.cs

    // Method RVAs (relative to libil2cpp.so base). FILL per version.
    // Example: 0x00ABCDEF. Set to 0 to disable that hook safely.
    constexpr uintptr_t RVA_PLAYER_UPDATE          = 0x0; // FILL: LogicCharacter::tick/update
    constexpr uintptr_t RVA_PROJECTILE_UPDATE      = 0x0; // FILL: LogicProjectile::tick/update
    constexpr uintptr_t RVA_BATTLE_UPDATE          = 0x0; // FILL: BattleScreen::update/tick
    constexpr uintptr_t RVA_GET_LOCAL_PLAYER       = 0x0; // FILL: method returning local player

    // Field offsets inside objects (from dump.cs). FILL per version.
    constexpr int32_t OFF_POS_X                    = 0x0; // FILL
    constexpr int32_t OFF_POS_Y                    = 0x0; // FILL
    constexpr int32_t OFF_VEL_X                    = 0x0; // FILL
    constexpr int32_t OFF_VEL_Y                    = 0x0; // FILL
    constexpr int32_t OFF_HP                       = 0x0; // FILL
    constexpr int32_t OFF_MAX_HP                   = 0x0; // FILL
    constexpr int32_t OFF_TEAM                     = 0x0; // FILL
    constexpr int32_t OFF_IS_OWN                   = 0x0; // FILL (bool: local player)
    constexpr int32_t OFF_PROJ_OWNER               = 0x0; // FILL (ptr)
    constexpr int32_t OFF_PROJ_SPEED               = 0x0; // FILL (float)
    // Aim/movement write targets (fill to actuate aim/dodge):
    constexpr int32_t OFF_AIM_X                    = 0x0; // FILL
    constexpr int32_t OFF_AIM_Y                    = 0x0; // FILL
    constexpr int32_t OFF_MOVE_X                   = 0x0; // FILL
    constexpr int32_t OFF_MOVE_Y                   = 0x0; // FILL

    // Tuning (safe defaults; not offsets)
    constexpr float AIM_RADIUS_UNITS               = 9.0f;
    constexpr float DODGE_RADIUS_UNITS             = 3.5f;
    constexpr float PREDICT_MAX_SECONDS            = 1.2f;
    constexpr int   MAX_PLAYERS                    = 10;
    constexpr int   MAX_PROJECTILES                = 64;
}
