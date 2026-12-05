# Changelog

All notable changes to **RE4 UHD — Dynamic HUD** will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [1.0.2] - 2026-12-05

### Fixed
- **Cutscene & Scripted Event HUD Stuck Visible (Separate Ways Church RGB Light Puzzle & Similar Events):** Fixed an issue where, if the HUD had already faded out before a scripted puzzle or cutscene began (such as solving the red/green/blue Los Illuminados light puzzle in Separate Ways' Church), leaving gameplay caused `ForceRestoreHudNow()` to unconditionally clear RE4's native hide flags (`IDSystem::m_disp_off_2C`), overwriting the engine's one-shot hide request and leaving the HUD stuck visible for the entire cutscene.
- **Engine Hide-State Ownership Tracking (`IDSystem::disp` & `IDSystem::clear`):** Added dynamic AoB MinHook hooks on `IDSystem::disp` and `IDSystem::clear` to track which HUD classes (`IDC_LIFE_METER`, `IDC_BLLT_ICON`, `IDC_LASER_GAUGE`) `bio4.exe` itself has hidden (`g_gameDispOffMask`), composing final visibility via logical OR (`modWantsHidden || gameWantsHidden`). Hardened `ForceRestoreHudNow` and `inGameplay` (`!gameHidHud`) so RE4's own hide calls are always respected while Inventory, Scopes, gameplay wakeup, and the `F9` master toggle continue restoring cleanly.
- **Diagnostic Logging:** Added `gdo=<mask>` (game `disp_off` mask) to `[DynamicHUD][diag]` lines in `DynamicHUD.log`.

## [1.0.1] - 2026-12-02

### Changed
- Translated all configuration comments in `DynamicHUD.ini` from Portuguese to English (pure ASCII for clean display across all system locales).
- No changes to compiled binaries (`DynamicHUD.asi` and `winmm.dll` remain byte-for-byte identical to `v1.0.0`).

## [1.0.0] - Initial Release

### Added
- **Smart Context-Aware HUD Hiding:** Automatically fades out Leon/Ashley's Health Ring, Bullet Icon/Ammo Counter, and PRL 412 Charge Gauge during calm exploration, protecting OLED/QD-OLED/WOLED panels from static pixel burn-in and elevating survival horror immersion.
- **Synchronous Linear Fade Engine:** Hooks `IDSystem::move` synchronously, restoring pre-move native `col_A_100`, allowing RE4's native Hermite alpha curves (`pAlphaCurve_13C`) and parent/child opacity hierarchies to evaluate cleanly, then applying linear post-move fade scaling before `IDSystem::draw` (zero flickering on the blue pulsing ammo orb).
- **RE4 Remake-Style Enemy Aggro Detector (`ShowOnEnemyAggro`):** Scans `cEmMgr` for hostile enemies actively targeting Leon (Ganados, Zealots, Soldiers, Garradors, Verdugo, Novistadors, Regenerators, Iron Maidens, awakened Colmillos, Plagas, Spiders, Armaduras, and Bosses) while ignoring passive wildlife (crows, chickens, cows, fish, bats, snakes) and the Merchant.
- **Full Contextual Triggers:** Wakes HUD immediately on aiming (`Kamae`), firing, reloading (including `re4_tweaks` *Reload Without Aiming*), closing the Attaché Case, player/Ashley damage or healing, red critical HP (`AlwaysOnCritical`), and Wait/Follow Me commands.
- **Ashley Danger & Blocked/Wait-to-Catch Sustained Trigger:** Monitors active/visible `IDC_LIFE_METER` (`0x21`) units for Ashley (`pAS + 0x100 == 0x03`), keeping the HUD visible continuously during both the red carried-away DANGER icon (`markNo 0x1C`) and the yellow blocked/wait-to-catch prohibition icon (`markNo 0x1B` on ladders/ledges, guarded against dumpster hiding `STA_ASHLEY_HIDE`) without interfering with flat-ground `Wait` (`0x1A`) or `Follow` (`0x1E`).
- **Smart Knife-Slash Suppression:** Prevents quick-knife or crate/barrel-smashing slashes from waking the HUD needlessly during calm exploration (immediately overridden by aiming a firearm).
- **Zero-Interference Guarantee:** Preserves interaction prompts (`Open`, `Pick up`, `Examine`, `Kick`), Sniper Scopes, Binoculars, Briefcase Inventory, Merchant Shop, Map, Save Typewriter, Cutscenes, and Area Loads untouched.
- **Live In-Game Dear ImGui Overlay (`F9`):** Real-time configuration sliders/toggles with automatic DPI scaling (720p up to 5K DSR), one-click INI saving (`Bin32\scripts\DynamicHUD.ini`), and master bypass toggle (`EnableDynamicHUD`).
- **Standalone `winmm.dll` ASI Loader Proxy:** Minimalist 192-export proxy importing only `KERNEL32.dll` (zero CRT overhead, loader-lock-safe worker loading) plus static x86 `DynamicHUD.asi` (`-static`) — works completely alone or alongside existing ASI Loaders.

### Compatibility & Stability
- **Bidirectional Pause Reconciliation (`re4_tweaks` Compatibility):** Pauses the world cleanly using RE4's native `flags_STOP[0]` (`0xFFFFFF3F`) when `F9` opens and coordinates with `re4_tweaks` `F1` (`0xBFFFFF3F`) so opening and closing both overlays in any order never traps the world paused or breaks camera aim.
- **COM-Instance Input Isolation:** Intercepts `IDirectInputDevice8A` mouse/keyboard vtables, `PadRead`, `XInputGetState`, and `WndProc` while the `F9` overlay is open without breaking Raw Input aim or ReShade overlays.
- **Render Stack & Platform Support:** Works alongside `re4_tweaks` (tested on `v1.9.1.0`), ReShade, DXVK (Vulkan), RE4 HD Project, 4GB Patch / LAA executables, Extra Modes (`Separate Ways`, `Assignment Ada`, `Mercenaries`), Windows 10/11 (plug-and-play), Windows 7/8/8.1 (with KB2999226 / VC++ Redistributable 2015–2022 `x86`), and Linux / Steam Deck via Proton (`WINEDLLOVERRIDES`).
- **Defensive Memory Validation:** Dynamic AoB scanning (`VirtualQuery`-coalesced page checks) and `IsValidRange` / `SafeRead` checks before every engine pointer dereference.

### Documentation
- Added bilingual READMEs (`README.md` in English, `README.pt-BR.md` in Portuguese-BR), `THIRD_PARTY_NOTICES.md`, GitHub Issue templates, media production guide, and Nexus Mods / GitHub publishing guides.
