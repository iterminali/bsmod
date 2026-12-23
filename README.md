# BS Mod (Android, no-PC runtime)

Mod-menu APK for Brawl Stars (il2cpp/ARM). Builds on GitHub Actions and installs on a tablet. No PC cable needed at runtime.

## What it does
- Floating overlay menu (draggable bubble + toggles)
- Auto Aim (nearest enemy in radius, team check)
- Aim Prediction (linear lead: `pos + vel * t`)
- Auto Dodge (moves perpendicular away from nearest incoming projectile)
- Projectile tracking (ignores own projectiles)

All feature toggles are live via JNI.

## Build (GitHub Actions)
1. Push this `bsmod/` folder as a repo (or copy its contents to repo root).
2. Make sure `.github/workflows/main.yml` is in the repo.
3. GitHub → Actions → run `build-apk` (or push to `main`).
4. Download artifact `bsmod-debug` → unzip → `app-debug.apk`.

## Install / use (tablet only)
1. Install `app-debug.apk` on the tablet.
2. Open it → grant "Display over other apps" → Start menu.
3. Load it into the game process (no PC cable):
   - **Non-root (easiest):** use a virtual/cloner app to run Brawl Stars and load this module inside the virtual space.
   - **Modded APK (no cloner):** use MT Manager on-tablet to add `libbsmod.so` to the game's `lib/arm64-v8a/` and add a `System.loadLibrary("bsmod")` smali stub in the game's static initializer, then re-sign and install.

## The one thing you must fill (per game update)
`app/src/main/cpp/Offsets.h` is the single offset block. After every Brawl Stars update:
1. Extract `libil2cpp.so` + `global-metadata.dat` from the game APK.
2. Run Il2CppDumper to get `dump.cs`.
3. Fill the `RVA_*` (method RVAs) and `OFF_*` (field offsets) marked `FILL`.
4. Push → CI rebuilds the APK.

Until offsets are filled, hooks are skipped safely (no crash) and status shows "waiting for hooks / offsets".

## Notes / limits
- Aim/dodge are applied by writing `OFF_AIM_X/Y` and `OFF_MOVE_X/Y`. You must map those fields from `dump.cs` for the current version (names vary by build). The targeting/prediction/dodge math runs regardless.
- `projSpeed` is a default (8.0) in `Features.cpp`; replace with the brawler's real projectile speed field when you map it.
- Modded clients can be detected and accounts can be banned. Test on a throwaway account.
- Build targets `arm64-v8a` and `armeabi-v7a` (minSdk 24).
