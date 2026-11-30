<div align="center">

<!-- Optional Hero Banner: replace or remove this line if you prefer text-only header -->
<img src="docs/media/banner.png" alt="RE4 UHD Dynamic HUD Banner" width="100%" />

# RE4 UHD — Dynamic HUD

**Smart context-aware HUD visibility, Enemy Aggro detection, smooth fades, OLED burn-in protection, and live <kbd>F9</kbd> Dear ImGui overlay for Resident Evil 4 (UHD v1.1.0).**

[![English](https://img.shields.io/badge/lang-English-blue?style=for-the-badge)](README.md)
[![Português (Brasil)](https://img.shields.io/badge/lang-Portugu%C3%AAs%20(BR)-green?style=for-the-badge)](README.pt-BR.md)
[![YouTube Showcase](https://img.shields.io/badge/YouTube-4K60%20Showcase-FF0000?style=for-the-badge&logo=youtube&logoColor=white)](https://www.youtube.com/watch?v=12MZDJBxhgI)
<!-- Uncomment after publishing your Nexus Mods page:
[![Nexus Mods](https://img.shields.io/badge/Nexus%20Mods-Resident%20Evil%204-da8e35?style=for-the-badge&logo=nexusmods)](https://www.nexusmods.com/residentevil4/mods/YOUR_MOD_ID)
-->

![Game Version](https://img.shields.io/badge/RE4%20UHD-v1.1.0%20(Steam)-darkred?style=flat-square)
![Architecture](https://img.shields.io/badge/Arch-x86%20Native%20ASI-lightgrey?style=flat-square)
![OLED Friendly](https://img.shields.io/badge/OLED%20Monitor-Burn--In%20Safe-00b894?style=flat-square)
![Compatibility](https://img.shields.io/badge/Works%20With-re4__tweaks%20%7C%20ReShade%20%7C%20DXVK-purple?style=flat-square)
![Platform](https://img.shields.io/badge/OS-Windows%207--11%20%7C%20Steam%20Deck-0984e3?style=flat-square)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow?style=flat-square)](LICENSE)

[Features](#smart-triggers--features) •
[OLED & Immersion](#why-use-dynamic-hud) •
[Examples](#when-does-the-hud-appear-vs-stay-hidden) •
[Showcase](#visual-showcase) •
[Presets](#ways-to-use--presets) •
[Installation](#installation) •
[Compatibility](#compatibility--troubleshooting) •
[Overlay & INI](#in-game-overlay-f9--configuration) •
[Changelog](CHANGELOG.md)

</div>

---

**RE4 UHD — Dynamic HUD** hides the bottom-right health/ammo HUD automatically during calm exploration and brings it back smoothly with linear fade animations whenever combat, enemy aggro, aiming, reloading, damage, or companion events happen — inspired directly by **Resident Evil 4 Remake**.

> [!IMPORTANT]
> **Only the status HUD fades out:** Leon/Ashley's Health Ring, Bullet Icon/Ammo Counter, and the PRL 412 Charge Gauge. **All interaction prompts** (`Open`, `Pick up`, `Examine`, `Kick`, `Jump`, `Catch`), **Sniper Scopes**, **Binoculars**, **The Mercenaries Timer & Score/Kill Counter**, **Inventory**, **Merchant**, **Map**, **Save Typewriter**, and **Cutscenes** remain **100% visible and untouched**.

---

## Visual Showcase

<div align="center">

![RE4 Dynamic HUD Hero Gameplay Demo](docs/media/demo-hero.gif)

*Exploration → Enemy spots Leon (Aggro HUD wakeup) → Combat → Smooth fade-out once area is safe.*

<br/>

<a href="https://www.youtube.com/watch?v=12MZDJBxhgI">
  <img src="docs/media/youtube-showcase.jpg" alt="Watch the Full 4K60 Showcase on YouTube" width="82%" />
</a>

*Click the thumbnail above to watch the full **4K60 Showcase on YouTube** (All Modes, Live F9 Auto-Pause, RE4 HD Project 1.1, `re4_tweaks` & ReShade).*

</div>

<br/>

| Vanilla RE4 UHD (Always Static HUD) | Dynamic HUD (Clean Exploration View) |
| :---: | :---: |
| ![Vanilla Static HUD](docs/media/compare-vanilla.png) | ![Dynamic HUD Clean Exploration](docs/media/compare-dynamic.png) |
| *Bright static green/blue/white elements locked on screen 100% of the time.* | *Pure unobstructed horror atmosphere — interaction prompts stay visible.* |

<details>
<summary><b>🎞️ More Showcase Clips (Enemy Aggro, Ashley Danger / Wait-to-Catch, Overlay F9 + Auto-Pause, Prompts Preserved)</b></summary>
<br/>

| Feature in Action | Preview |
| :--- | :---: |
| **Enemy Aggro Trigger (RE4 Remake-style)**<br/>HUD wakes up automatically as soon as Ganados, Zealots, Dogs, or Regenerators enter combat alert targeting Leon — even before aiming. | ![Enemy Aggro Demo](docs/media/demo-aggro.gif) |
| **Ashley Danger & Yellow Wait-to-Catch Icon**<br/>HUD stays visible continuously when Ashley shows the red DANGER icon or the yellow blocked/prohibition icon waiting on a ladder/ledge for Leon to catch her, then fades out cleanly once caught. | ![Ashley Danger & Yellow Blocked Demo](docs/media/demo-ashley-danger.gif) |
| **In-Game <kbd>F9</kbd> Overlay + Native World Pause**<br/>Adjust delays and toggles mid-battle. The world pauses natively (cooperating seamlessly with `re4_tweaks` <kbd>F1</kbd>) while isolating mouse & controls. | ![Overlay F9 Demo](docs/media/demo-overlay.gif) |
| **Interaction Prompts Always Preserved**<br/>Prompts like `Open`, `Jump`, `Examine`, and `Kick` still appear even when the health/ammo ring is completely hidden. | ![Interaction Prompt Preserved](docs/media/prompts-preserved.png) |

</details>

---

## Why Use Dynamic HUD?

### 1. 🛡️ Essential Protection for OLED / QD-OLED / WOLED Displays (Burn-In Prevention)
Modern OLED gaming monitors and TVs offer incredible contrast for dark survival horror games like RE4, **but fixed HUD pixels are the #1 cause of cumulative uneven wear and image retention**.

- **Why vanilla RE4 HUD is high-risk for OLEDs:** The bottom-right circle stays locked in the exact same pixels for 15–30+ hours — featuring a bright neon green/yellow/red health ring, a glowing cyan/blue pulsing center orb, and crisp high-luminance white ammo digits.
- **How Dynamic HUD protects your panel:**
  - During backtracking, puzzle solving, looting crates, and atmospheric walks (~70–85% of a playthrough), **HUD pixel uptime drops to 0%**.
  - Smooth fade transitions avoid harsh on/off flashes.
  - Want **zero static pixels at all times** (even on critical HP)? Just uncheck `Always On on Critical Health` in the <kbd>F9</kbd> menu so even low-HP warnings fade away smoothly outside combat.

### 2. 🎥 Cinematic Survival Horror Immersion (For Every Monitor)
Even on IPS, VA, or TN monitors, removing permanent HUD clutter transforms the atmosphere of Resident Evil 4:

- **Modern RE4 Remake Feel:** No permanent arcades/numbers glued to the corner while exploring the rainy Village, eerie Castle halls, or dark Island labs.
- **Smart Situational Awareness:** Unlike toggling HUD off completely via shader mods (which breaks reload tracking, HP awareness, or interaction prompts), Dynamic HUD knows *when* you need information and restores it cleanly in milliseconds.
- **Better Recordings & Screenshots:** Capture cinematic gameplay without missing vital combat feedback.

### 3. 🛡️ Built for Stability, Zero Dependencies & 100% Save Safety
- **Truly Standalone:** Requires **no external ASI loaders, trainers, script runtimes, or other mods** — statically compiled (`-static`) with only standard Windows system/UCRT imports.
- **Crash-Safe Memory Engineering:** Uses dynamic AoB pattern scanning (`VirtualQuery`-coalesced page checks, compatible with or without the **4GB Patch / LAA**) and bounds-checked memory validation before every engine pointer read — never touches game archives or `.sav` files.
- **100% Save-Safe & Non-Destructive:** Uninstalling takes 5 seconds (delete 3 files) and leaves zero trace on your installation or save files.

---

## When Does the HUD Appear vs. Stay Hidden?

You never play "blind" — you simply see the HUD **only when combat or status changes actually matter**:

| 👁️ HUD Appears / Stays Visible (`Fade In`) | 🌫️ HUD Fades Out / Stays Hidden (`Fade Out`) |
| :--- | :--- |
| **Aiming, firing, or reloading** any firearm, bowgun, or boat harpoon *(including `re4_tweaks` Reload Without Aiming)* | **Calm exploration, walking, and backtracking** through empty rooms, Village paths, Castle halls, or Island corridors |
| **Enemies spot Leon & enter Aggro** — Ganados, Zealots, Soldiers, Garradors, Verdugo, Novistadors, Regenerators, awakened Dogs, Bosses | **Ambient wildlife nearby** — crows, chickens, cows, fish, bats, snakes, and the Merchant never trigger false wakeups |
| **Switching weapons or changing ammo count** (shooting, loading shells, picking up ammo auto-loading) | **Smashing crates & barrels with the knife** — Smart Knife Suppression ignores quick-knife / slash swings unless you aim a gun |
| **Taking damage, healing, or red Critical HP** *(permanent hold optional via `Always On Critical`)* | **Solving puzzles, opening doors, and reading prompts** — `Open`, `Pick up`, `Examine`, and `Kick` stay 100% readable |
| **Ashley events & Danger states** — HP changes, issuing *Wait / Follow Me*, red `DANGER` carried-away icon, or **yellow blocked / wait-to-catch icon** on ladders & ledges *(until Leon catches her)* | **Ashley safe idle states** — normal flat-ground *Wait* fades out after your delay, and hiding safely inside a dumpster never locks the HUD open |

---

## Smart Triggers & Features

Dynamic HUD reads the engine's native game state synchronously inside `IDSystem::move` — meaning **zero flickering**, **zero polling race conditions**, and **frame-accurate linear fading**.

<details open>
<summary><b>Click to explore all 9 automatic HUD triggers & engine features</b></summary>

| Trigger / Feature | How It Works |
| :--- | :--- |
| **🎯 Aiming, Firing & Reloading** | Shows HUD immediately when aiming (`Kamae`), firing, aiming boat harpoons, or reloading (including `re4_tweaks` *Reload Without Aiming* and automatic reloads). |
| **🔢 Ammo & Weapon Switching** | Any change in current weapon or magazine bullet count wakes the HUD and resets the hide timer. |
| **🚨 Enemy Aggro Detection** *(Toggleable)* | RE4 Remake-style alert detector (`cEmMgr`): wakes the HUD whenever Ganados, Zealots, Soldiers, Garradors, Verdugo, Novistadors, Regenerators, Iron Maidens, awakened Dogs/Colmillos, Plagas, Spiders, Armaduras, or Bosses actively engage Leon — while **ignoring crows, chickens, cows, fish, bats, snakes, and the Merchant**. |
| **🩸 Damage, Healing & Critical HP** | Any player HP change triggers the HUD. With `Always On on Critical Health` enabled, the HUD stays permanently visible while HP is in the red critical zone (otherwise it only appears briefly on hit/heal and hides again!). |
| **👧 Ashley Status & Commands** | Wakes HUD if Ashley takes damage/heals, when issuing **Wait / Follow Me**, while hiding, or stays visible during danger states (red carried-away icon or yellow blocked/wait-to-catch icon). |
| **🗡️ Smart Knife-Slash Suppression** | Smashing crates/barrels with quick-knife or knife slash won't annoyingly pop the HUD during calm exploration (aiming a gun immediately overrides suppression). |
| **🔭 Scope, Binoculars & Menus** | Never fights Sniper Scopes, Binoculars, Briefcase Inventory, Merchant Shop, Typewriter, Map, Cutscenes, or Room Loads — automatically hands full control back to the game. |
| **🎛️ Live <kbd>F9</kbd> Overlay & Auto-Pause** | Built-in Dear ImGui window (<kbd>F9</kbd>) freezes gameplay safely via RE4's native pause flags while isolating mouse/keyboard/controller input, scaling automatically for 720p up to 5K DSR displays. |
| **⚙️ Standalone & Self-Contained** | Works completely alone without `re4_tweaks`, external ASI Loaders, or third-party injectors. Compiled statically (`-static`) into one clean `.asi` + optional `winmm.dll` proxy. |

</details>

---

## Ways to Use & Presets

Press <kbd>F9</kbd> anytime in-game to customize behavior live, test immediately, and click **Save Settings**.

| Playstyle Preset | Enable | Always On Critical | Enemy Aggro | Hide Delay | Fade In / Out | Best For |
| :--- | :---: | :---: | :---: | :---: | :---: | :--- |
| **RE4 Remake Balanced *(Default)*** | ✅ | ✅ | ✅ | `2.0–3.5 s` | `0.15 s` / `0.40 s` | Everyday playthroughs combining modern QoL with classic HUD safety. |
| **OLED Zero Burn-In** | ✅ | ❌ | ✅ | `1.5 s` | `0.15 s` / `0.30 s` | OLED/QD-OLED owners who want zero locked pixels even if staying in yellow/red HP between fights. |
| **Hardcore Survival Horror** | ✅ | ❌ | ❌ | `1.0–1.5 s` | `0.20 s` / `0.50 s` | Pure tension — no enemy alert spoiler; HUD only flashes briefly when you aim, reload, or take damage. |
| **Mercenaries / Action** | ✅ | ✅ | ✅ | `5.0–8.0 s` | `0.10 s` / `0.30 s` | Keeps info up longer between waves while still clearing the screen in quiet moments. |
| **Vanilla Mode (Instant Bypass)** | ❌ | — | — | — | — | Instantly restores 100% vanilla always-on HUD without uninstalling any files. |

> [!TIP]
> **Using a Controller / Living Room Couch Setup?**  
> Everything works seamlessly with Xbox/PlayStation controllers via `XInput` and `PadRead` hooks. Once you save your favorite settings with <kbd>F9</kbd>, you can even set `ToggleKeyVK=0` in `DynamicHUD.ini` if you never want the <kbd>F9</kbd> hotkey active.

---

## Installation

### Method A — Standard / Standalone (Works with or without `re4_tweaks`)
1. Download the latest archive from **[Releases](https://github.com/ThiagoLopes589/re4-dynamic-hud/releases/latest)** *(includes `winmm.dll` and the `scripts/` folder)*.
2. Locate your RE4 Ultimate HD Edition executable folder:
   ```text
   ...\Steam\steamapps\common\Resident Evil 4\Bin32\
   ```
3. Extract the contents directly into `Bin32\` so the folder layout looks like this:
   ```text
   Bin32\
   ├── bio4.exe
   ├── winmm.dll                  <-- Included lightweight ASI loader proxy
   └── scripts\
       ├── DynamicHUD.asi         <-- The mod plugin
       └── DynamicHUD.ini         <-- Configuration file
   ```
4. Launch the game normally and press <kbd>F9</kbd> whenever you want to adjust settings.

> [!NOTE]
> **Already using `re4_tweaks` (`dinput8.dll`)?**  
> Keep our `winmm.dll` right alongside `dinput8.dll`! `re4_tweaks` does **not** load `.asi` files from `scripts/`, so `winmm.dll` loads `DynamicHUD.asi` cleanly with zero conflict.

---

<details>
<summary><b>🔀 Method B — Already using Ultimate ASI Loader or another mod occupying <code>winmm.dll</code>?</b></summary>
<br/>

- **If you already have an ASI Loader** (such as *Ultimate ASI Loader* named as `winmm.dll`, `dinput8.dll`, etc.):
  You **do not** need our `winmm.dll`. Copy **only** `DynamicHUD.asi` and `DynamicHUD.ini` into your `Bin32\scripts\` folder.
- **If another non-loader mod already uses `winmm.dll`:**
  Do **not** simply rename `winmm.dll` — Windows requires a DLL proxy to export the exact functions of the DLL it replaces.
  Instead, install an official ASI Loader under a different free proxy name from `bio4.exe`'s import table (and drop `DynamicHUD.asi` + `DynamicHUD.ini` into `scripts\`):

| DLL Proxy Name | Compatibility with RE4 UHD Mods | Notes |
| :--- | :--- | :--- |
| **`xinput1_3.dll`** | ⭐ **Best alternative** | Very few exports, almost never conflicts with graphical/gameplay mods. |
| **`X3DAudio1_7.dll`** | ⭐ **Excellent** | Tiny export surface (~2 exports), rarely used by other RE4 mods. |
| **`dinput8.dll`** | ⚠️ Good *(conflicts with `re4_tweaks`)* | Use only if you do **not** run `re4_tweaks`. |
| **`d3d9.dll`** | ❌ Avoid if using ReShade / DXVK | Heavily contested by ReShade and Vulkan wrappers. |

</details>

<details>
<summary><b>🐧 Method C — Linux / Steam Deck (Proton + DXVK)</b></summary>
<br/>

If running RE4 UHD through Steam Proton, open **Properties → General → Launch Options** in Steam and add:

- **Dynamic HUD Standalone:**
  ```bash
  WINEDLLOVERRIDES="winmm=n,b" %command%
  ```
- **Dynamic HUD + `re4_tweaks` (`dinput8.dll`) + `ReShade`/DXVK (`d3d9.dll`):**
  ```bash
  WINEDLLOVERRIDES="winmm,dinput8=n,b" %command%
  ```
Without `WINEDLLOVERRIDES`, Wine/Proton uses its built-in `winmm` and skips the local `winmm.dll` in `Bin32\`.

</details>

### Uninstallation (Instant & Clean)
Dynamic HUD modifies zero game files or save files. To remove it completely:
1. Delete `Bin32\winmm.dll` *(only if you installed our proxy; keep it if another mod uses `winmm.dll`)*.
2. Delete `Bin32\scripts\DynamicHUD.asi`, `Bin32\scripts\DynamicHUD.ini`, and optionally `Bin32\scripts\DynamicHUD.log`.

---

## Compatibility & Troubleshooting

### Compatibility Matrix

| Software / Mod / Version | Status | Technical Details |
| :--- | :---: | :--- |
| **RE4 Ultimate HD Edition v1.1.0 (Steam)** | ✅ **Fully Supported** | Built around v1.1.0 AoB signatures & memory structures (with or without **4GB Patch / LAA**). |
| **`re4_tweaks`** | ✅ **Fully Compatible** | Tested together (`v1.9.1.0`). Dynamic HUD detects <kbd>F1</kbd> vs <kbd>F9</kbd> pause flags bidirectionally — opening/closing both menus in **any order** never breaks camera mouse aim or leaves the game stuck paused. Also supports *Reload Without Aiming*. |
| **ReShade** | ✅ **Compatible** | Renders via `IDirect3DDevice9` interface cleanly alongside ReShade. *(Tip: Do **not** use a separate ReShade shader to hide the HUD — Dynamic HUD handles it natively without hiding interaction prompts or breaking reload states.)* |
| **DXVK (Vulkan Renderer)** | ✅ **Compatible** | Game logic hooks run before rendering, and the <kbd>F9</kbd> overlay hooks the live `IDirect3DDevice9` COM vtable rather than hardcoding Windows `d3d9.dll` internals, working cleanly under DXVK Vulkan translation. |
| **RE4 HD Project (v1.1) / Texture Packs** | ✅ **Compatible** | 100% compatible (tested live with RE4 HD Project 1.1). |
| **Playable Ashley / Separate Ways / Assignment Ada / Mercenaries** | ✅ **Compatible** | Automatically adapts critical HP thresholds and enemy detection across all playable characters and extra modes, keeping The Mercenaries Timer & Score counter 100% intact. |
| **Windows 10 & Windows 11** | ✅ **Plug-and-Play** | Native UCRT included in OS; no extra runtimes needed. |
| **Windows 7 / 8 / 8.1** | ⚠️ **Requires UCRT** | `winmm.dll` depends only on `KERNEL32.dll`, while `DynamicHUD.asi` uses Windows UCRT (`api-ms-win-crt-*`). Requires **Windows Update KB2999226** or **Microsoft Visual C++ Redistributable 2015–2022 (x86)**. |
| **RE4 2007 (Ubisoft / Sourcenext)** | ❌ **Not Supported** | Different executable architecture & memory layout. |
| **Resident Evil 4 Remake (2023)** | ❌ **Not Needed** | Remake already includes a native dynamic HUD mode. |

### Known Quirks & Quick Fixes

<details>
<summary><b>Click to expand Troubleshooting FAQ</b></summary>

1. **"Save Settings" shows a write error (`DynamicHUD.ini`)**
   - If the game is installed inside `C:\Program Files (x86)\...`, Windows UAC can block write access inside `Bin32\scripts\`. Either grant write permissions to the `Resident Evil 4` folder, run Steam as Admin, or edit `DynamicHUD.ini` manually.
2. **Error missing `api-ms-win-crt-runtime-l1-1-0.dll` on Windows 7 / 8 / 8.1**
   - Install the **32-bit (`x86`)** version of [Microsoft Visual C++ Redistributable 2015–2022](https://learn.microsoft.com/en-us/cpp/windows/latest-supported-vc-redist) (note: even on 64-bit Windows, `bio4.exe` is 32-bit so it needs **`vc_redist.x86.exe`**).
3. **ReShade shaders tint or blur the <kbd>F9</kbd> menu**
   - Because Dynamic HUD renders inside `EndScene` and ReShade applies effects in `Present`, any active screen-space shaders (like DOF, Film Grain, or LUTs) may also affect the <kbd>F9</kbd> window while it is open. Simply close <kbd>F9</kbd> or toggle ReShade shaders (<kbd>Home</kbd> / <kbd>F10</kbd>).
4. **The game launches, but <kbd>F9</kbd> does nothing & `DynamicHUD.log` is not created**
   - Make sure `winmm.dll` is directly in `Bin32\` (next to `bio4.exe`), **not** inside `scripts\`, and verify `DynamicHUD.asi` is inside `Bin32\scripts\`. On Linux/Steam Deck, check `WINEDLLOVERRIDES`.
5. **Windows Defender / Antivirus flags `winmm.dll` or `DynamicHUD.asi`**
   - Because game mods load into another process's memory and install engine/DirectX hooks without an expensive EV code-signing certificate, some heuristic scanners trigger false positives. This repository is **100% open-source** — you can inspect every line in `src/` and `proxy/`, compile it yourself, or verify your download's **SHA-256 checksum** against the official release notes and [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

</details>

---

## In-Game Overlay (F9) & Configuration

### Live Controls
- **Enable Dynamic HUD** — Master switch (restores vanilla HUD immediately when unchecked).
- **Always On on Critical Health** — Keeps HUD visible continuously while Leon or Ashley is in red critical HP.
- **Show HUD on Enemy Aggro** — Automatically wakes the HUD when nearby enemies spot and attack Leon.
- **Hide Delay (`0.50 s` – `15.00 s`)** — Seconds the HUD stays visible after the last trigger.
- **Fade In (`0.00 s` – `3.00 s`)** — Smooth fade-in duration (`0.00` = instant).
- **Fade Out (`0.00 s` – `3.00 s`)** — Smooth fade-out duration (`0.00` = instant).
- **Save Settings** — Writes your current overlay configuration directly to `Bin32\scripts\DynamicHUD.ini`.

### Manual `DynamicHUD.ini` Reference

```ini
[DynamicHUD]
; 1 = Enabled, 0 = Disabled (vanilla HUD always visible)
EnableDynamicHUD=1

; 1 = Keep HUD visible permanently when HP is in critical red state, 0 = Hide normally
AlwaysOnCritical=1

; 1 = Wake HUD automatically when enemies aggro on Leon, 0 = Disable aggro trigger
ShowOnEnemyAggro=1

; Idle time (seconds) before HUD starts fading out (0.50 to 15.00)
HideDelaySeconds=3.5

; Fade animation duration in seconds (0.00 to 3.00)
FadeInSeconds=0.20
FadeOutSeconds=0.50

; Virtual Key code to toggle the in-game overlay (120 = F9, 0 = Disabled)
ToggleKeyVK=120

; 1 = Write diagnostic log to scripts/DynamicHUD.log, 0 = Disable logging
EnableLog=1
```

---

## 🛠️ Architecture, Engineering Journey & Building from Source

This section documents how **RE4 UHD — Dynamic HUD** works under the hood and how each engine challenge in Resident Evil 4's 2014 DirectX 9 port (`bio4.exe`) was reverse-engineered and solved.

### Execution Pipeline (Per Frame)

```text
bio4.exe MainLoop
  ├── LifeMeter::setLife()          -> Updates Ashley status icons (markNo 0x1A..0x1E visibility bits)
  ├── [HOOK] Pre-IDSystem::move()   -> Restores native col_A_100 so RE4's Hermite alpha curves run untouched
  ├── [ORIG] IDSystem::move()       -> Engine computes native pulsing animations & parent/child opacity
  ├── [HOOK] StepDynamicHUD()       -> Evaluates inputs, cEmMgr aggro, Ashley icons & linear fade state machine
  │                                    then scales col_A_100 post-move (or toggles m_disp_off at alpha == 0)
  ├── IDSystem::draw()              -> Renders HUD cleanly with zero popping/flickering
  └── [HOOK] IDirect3DDevice9::EndScene()
        ├── Renders Dear ImGui F9 overlay (DPI-scaled 720p–5K DSR) when open
        └── Runs bidirectional pause reconciliation (flags_STOP[0]) & COM input isolation
```

<details open>
<summary><b>Click to expand Technical Deep-Dive & Key Engineering Solutions</b></summary>

### 1. Solving the Blue Ammo Orb Popping Bug (Synchronous Post-`IDSystem::move` Hook)
Early polling-thread prototypes modified `IDUnit::col_A_100` asynchronously, which fought RE4's internal Hermite alpha curve evaluator (`IDUnit::pAlphaCurve_13C`) and parent/child opacity hierarchy — causing the pulsing cyan/blue background behind the ammo counter to briefly "pop" back in opacity near the end of fade-outs.
- **Solution:** We hook `IDSystem::move` synchronously via MinHook (`__fastcall`). Immediately before calling `oIDSystemMove`, we restore the saved pre-scale native `col_A_100` for every modified `IDC_LIFE_METER` (`0x21`), `IDC_BLLT_ICON` (`0x32`), and `IDC_LASER_GAUGE` (`0x34`) unit. RE4 evaluates all native pulsing curves cleanly, and right after `oIDSystemMove` returns — before `IDSystem::draw` — we apply our linear `fadeAlpha` multiplier (`0.0..1.0`) and only toggle `m_disp_off_2C` once opacity reaches `0.0`.

### 2. Reverse-Engineering `bio4.exe` for Context-Aware Triggers
- **Zero-Sleep Dynamic AoB Pattern Scanner:** All 17 engine pointers/functions (`pG`, `pPL`, `pAS`, `Cockpit`, `IDSystem`, `cEmMgr`, `KeyBtn`, `PadRead`, `IDSystem::move`, `gpD3DDevice`, etc.) are resolved dynamically via `VirtualQuery`-coalesced page scanning, surviving ASLR and **4GB Patch / LAA** rebases without hardcoded addresses.
- **RE4 Remake-Style Enemy Aggro (`cEmMgr`):** Iterates active enemy blocks (`beFlag & 0x601 == 0x01`, `hp > 0`, `statusFlag & 0x20`, `rno0` active) with per-archetype combat checks (`Ganados`/`Zealots`/`Soldiers`, `Verdugo`/`Novistador`/`Regenerator`, awakened `Colmillos` where `rno1 != 3`, `Plagas`/`Spiders`/`Armaduras`/`Bosses`), explicitly filtering out crows, chickens, cows, fish, bats, snakes, vehicles, and the Merchant (`emId == 0x18`, `emType == 6`).
- **Ashley Danger & Yellow Blocked/Wait-to-Catch Icon (`LifeMeter::setLife`):** Disassembling `bio4.exe` (`0x5a2a50..0x5a2b43` & `0x75d040..0x75d0da`) revealed that RE4 refreshes `IDC_LIFE_METER` (`0x21`) unit visibility (`be_flag_0 & 0x08`) every frame for Ashley (`*(uint8_t*)(pAS + 0x100) == 0x03`, excluding Luis Sera):
  - `markNo_3 == 0x1C`: Red `DANGER` / carried-away icon (`STA_TAKEAWAY`) → sustained trigger.
  - `markNo_3 == 0x1B`: Yellow prohibition circle with diagonal slash (waiting on a ladder/ledge for Leon to catch her, blocked, or bulldozer) → sustained trigger guarded by `!STA_ASHLEY_HIDE`.
  - `markNo_3 == 0x1A` (flat-ground *Wait*) and `0x1E` (*Follow*) → intentionally ignored so calm idle states fade out cleanly.

### 3. Bidirectional Pause Reconciliation (`F9` ↔ `re4_tweaks` `F1`) & Input Isolation
- **Pause State Machine:** Opening `F9` freezes gameplay cleanly using RE4's native `GLOBAL_WK::flags_STOP[0]` mask (`0xFFFFFF3F`, keeping `SPF_ID_SYSTEM` & `SPF_DATAREAD_AT` clear so UI/HUD still render). Because `re4_tweaks` uses `0xBFFFFF3F` (`SPF_CAMERA` clear), `ReconcileStopFlags()` detects external pause ownership bidirectionally — opening and closing `F9` and `F1` in **any order** never leaves the world stuck paused or unpaused with a menu still open.
- **Solving DirectInput Camera Spin:** Early tests that blindly blocked DirectInput left RE4's mouse delta accumulators spinning Leon continuously to the left. The final implementation unacquires the `IDirectInputDevice8A` mouse instance, switches its cooperative level temporarily to `DISCL_NONEXCLUSIVE | DISCL_FOREGROUND`, intercepts per-instance COM vtable methods (`Acquire`, `SetCooperativeLevel`, `GetDeviceState`, `GetDeviceData`), `PadRead`, `XInputGetState`, and `WndProc`, and flushes buffered mouse/pad deltas over a 4-frame / 70 ms close grace window.

### 4. Standalone 192-Export `winmm.dll` Proxy & Memory Safety
- `proxy/winmm_proxy.cpp` + `proxy/winmm.def` forwards all 192 system exports of `SysWOW64\winmm.dll` via lazy thread-safe thunks importing **only `KERNEL32.dll`** (zero CRT dependency, zero Loader-Lock risk) and loads `scripts\*.asi` on a worker thread supporting optional `InitializeASI()`.
- `DynamicHUD.asi` is statically linked (`-static`) against MinGW-Clang UCRT (`GDI32.dll`, `USER32.dll`, `KERNEL32.dll`, `api-ms-win-crt-*`), with `IsValidRange`/`SafeRead` (`VirtualQuery`) guards before pointer dereferences.

### 5. Building from Source (`llvm-mingw` / 32-bit UCRT Clang)
1. Compile MinHook (`external/minhook/src/**`), Dear ImGui v1.88 (`external/imgui/*.cpp`), and `src/main.cpp` + `src/overlay.cpp` targeting `i686-w64-mingw32`:
   ```powershell
   i686-w64-mingw32-clang++ -std=c++17 -O2 -Wall -Wextra -Isrc -Iexternal/minhook/include -Iexternal/imgui -c src/main.cpp -o build/obj/main.o
   i686-w64-mingw32-clang++ -std=c++17 -O2 -Wall -Wextra -Isrc -Iexternal/minhook/include -Iexternal/imgui -c src/overlay.cpp -o build/obj/overlay.o
   ```
2. Link `DynamicHUD.asi` statically:
   ```powershell
   i686-w64-mingw32-clang++ -shared -static "-Wl,--kill-at" -s -o build\DynamicHUD.asi build\obj\*.o -lgdi32
   ```
3. Compile the zero-CRT `winmm.dll` proxy (`proxy/winmm_proxy.cpp` + `proxy/winmm.def`) as a 32-bit DLL linking only against `kernel32`.

</details>

---

## 🤖 Development Methodology & Credits

### How This Project Was Built (AI-Orchestrated Transparency)
This mod was built through a transparent **Human-Orchestrated, AI-Engineered** workflow:
- **Project Orchestrator, Product Direction, Requirements & In-Game QA:** **Thiago Lopes** ([@ThiagoLopes589](https://github.com/ThiagoLopes589) • [YouTube (*Bobms-NwT)](https://www.youtube.com/@MyThiagogamer) • [Nexus Mods (BobmsNwT)](https://www.nexusmods.com/profile/BobmsNwT)) — conceived the mod, defined every gameplay/OLED/compatibility requirement, discovered subtle real-world edge cases during playtesting (pulsing orb fade popping, DirectInput mouse spin, `re4_tweaks` `F1`/`F9` pause inversion, Ashley's yellow ladder-wait icon), and validated every build live in-game.
- **Code Implementation, Reverse Engineering & Documentation:** **Antigravity (Google Gemini)** — performed `bio4.exe` disassembly analysis, authored the C++17 codebase (`src/`, `proxy/`), compiled and verified the x86 PE32 binaries, and produced the technical documentation under Thiago's direction.

### Open-Source Libraries & Community Research
- **[Dear ImGui (v1.88)](https://github.com/ocornut/imgui)** by Omar Cornut — In-game configuration UI.
- **[MinHook](https://github.com/TsudaKageyu/minhook)** by Tsuda Kageyu — Lightweight x86 API & engine hooking.
- **[re4_tweaks](https://github.com/nipkownix/re4_tweaks)** by nipkownix & contributors — Community RE4 UHD v1.1.0 SDK research (`IDSystem`, `GLOBAL_WK`, `Cockpit`, `cEmMgr`, and status flags).

---

## 📄 License & Notices

Released under the **[MIT License](LICENSE)** (Copyright © 2026 Thiago Lopes). Third-party copyrights and binary redistribution notices (Dear ImGui, MinHook, HDE32/HDE64) are detailed in **[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md)** and **[CHANGELOG.md](CHANGELOG.md)**.
