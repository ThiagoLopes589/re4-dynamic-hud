#include <windows.h>
#include <MinHook.h>

#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdarg>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <string>
#include <vector>

#include "overlay.h"

// ============================================================================
// Minimal RE4 (UHD 1.1.0 / AoB-based) structures extracted from re4_tweaks SDK
// ============================================================================

struct BulletInfo {
    uint8_t m_full_0;
    uint8_t m_num_1;
    uint8_t m_num_old_2;
    uint8_t pad_3;
    void* pDigit0_4;
    void* pDigit1_8;
    void* pIcon_C;
    int m_mark_old_10;
};

struct Cockpit {
    uint8_t m_LifeMeter_0[0x6C];
    BulletInfo m_BlltInfo_6C;
    // remaining fields not needed
};

struct IDUnit {
    uint8_t be_flag_0;       // 0x00
    uint8_t unitNo_1;        // 0x01
    uint8_t classNo_2;       // 0x02
    uint8_t markNo_3;        // 0x03 (unit sub-id / markNo for IDC_LIFE_METER)
    uint8_t pad_4[0x74];     // 0x04..0x77
    uint8_t texId_78;        // 0x78
    uint8_t pad_79[0x76];    // 0x79..0xEE
    uint8_t col0_A_EF;       // 0xEF
    uint8_t pad_F0[3];       // 0xF0..0xF2
    uint8_t col1_A_F3;       // 0xF3
    uint8_t pad_F4[0xC];     // 0xF4..0xFF
    float col_A_100;         // 0x100
    uint8_t pad_104[0x38];   // 0x104..0x13B
    void* pAlphaCurve_13C;   // 0x13C
    uint8_t pad_140[4];      // 0x140..0x143
};
static_assert(sizeof(IDUnit) == 0x144, "IDUnit size mismatch");

struct IDSystem {
    int m_maxId_0;
    int m_nId_4;
    int m_levelMax_8;
    uint32_t m_set_flag_C[8];
    uint32_t m_disp_off_2C[8];
    void* m_pRoot_4C;
    IDUnit* m_IdUnit_50;
    void* ptr_54;

    bool setCk(uint8_t classNo) const {
        return ((0x80000000u >> (classNo & 0x1Fu)) & m_set_flag_C[classNo >> 5]) != 0;
    }

    bool getDispOff(uint8_t classNo) const {
        return ((0x80000000u >> (classNo & 0x1Fu)) & m_disp_off_2C[classNo >> 5]) != 0;
    }

    void setDispOff(uint8_t classNo, bool hide) {
        uint32_t mask = 0x80000000u >> (classNo & 0x1Fu);
        uint8_t idx = classNo >> 5;
        if (hide) {
            m_disp_off_2C[idx] |= mask;
        } else {
            m_disp_off_2C[idx] &= ~mask;
        }
    }
};

// Offsets inside GLOBAL_WK from re4_tweaks SDK/global.h
namespace GlobalOffsets {
    constexpr uintptr_t RNO0_20        = 0x20;   // uint8_t (3 == MainLoop)
    constexpr uintptr_t FLAGS_SYSTEM_0 = 0x54;   // uint32_t Flags_SYSTEM_0_54
    constexpr uintptr_t FLAGS_STOP_0   = 0x170;  // uint32_t flags_STOP_0_170
    constexpr uintptr_t CUR_ROOM_ID    = 0x4FAC; // uint16_t curRoomId_4FAC
    constexpr uintptr_t CUR_PART       = 0x4FAE; // uint8_t Part_4FAE
    constexpr uintptr_t PLAYER_HP_CUR  = 0x4FB4; // int16_t playerHpCur_4FB4
    constexpr uintptr_t PLAYER_HP_MAX  = 0x4FB6; // int16_t playerHpMax_4FB6
    constexpr uintptr_t SUB_HP_CUR     = 0x4FB8; // int16_t subHpCur_4FB8
    constexpr uintptr_t SUB_HP_MAX     = 0x4FBA; // int16_t subHpMax_4FBA
    constexpr uintptr_t WEAPON_NO      = 0x4FC0; // uint8_t weapon_no_4FC0
    constexpr uintptr_t PL_TYPE        = 0x4FC8; // uint8_t pl_type_4FC8 (PlayerCharacter)
    constexpr uintptr_t FLAGS_STATUS_0 = 0x501C; // uint32_t flags_STATUS_0_501C
    constexpr uintptr_t FLAGS_STATUS_1 = 0x5020; // uint32_t flags_STATUS_1_5020
    constexpr uintptr_t FLAGS_STATUS_2 = 0x5024; // uint32_t flags_STATUS_2_5024
    constexpr uintptr_t FLAGS_STATUS_3 = 0x5028; // uint32_t flags_STATUS_3_5028
}

// Offsets inside cUnit / cModel / cPlayer / cPlWep / cObjWep from SDK/cUnit.h, model.h, player.h, pl_wep.h, objWep.h
namespace PlayerOffsets {
    constexpr uintptr_t BE_FLAG_4     = 0x04;  // uint32_t (valid mask 0x601u)
    constexpr uintptr_t R_NO_0_FC     = 0xFC;  // uint8_t (0 = Normal Move, != 0 = Damage/Die/Event)
    constexpr uintptr_t BINO_RNO_56F  = 0x56F; // uint8_t m_BinoRno_56F (!= 0 when binoculars active)
    constexpr uintptr_t WEP_7D8       = 0x7D8; // cPlWep*
    constexpr uintptr_t PLWEP_M_PWEP  = 0x34;  // cObjWep*
    constexpr uintptr_t OBJWEP_R_NO_0 = 0x352; // uint8_t (3 = moveFire, 5 = moveReload)
}

// ID_CLASS values from SDK/ID.h
constexpr uint8_t IDC_LIFE_METER  = 0x21; // target HUD
constexpr uint8_t IDC_BINOCULAR   = 0x24; // state check only (never hidden)
constexpr uint8_t IDC_SCOPE       = 0x25; // state check only (never hidden)
constexpr uint8_t IDC_TITLE       = 0x28; // state check only
constexpr uint8_t IDC_DEAD        = 0x2D; // state check only
constexpr uint8_t IDC_CONTINUE    = 0x2E; // state check only
constexpr uint8_t IDC_BLLT_ICON   = 0x32; // target HUD
constexpr uint8_t IDC_LASER_GAUGE = 0x34; // target HUD (PRL gauge)

// IDUnit::be_flag_0 and IDC_LIFE_METER::markNo_3 constants (from bio4.exe LifeMeter::setLife)
constexpr uint8_t ID_BE_FLAG_ACTIVE       = 0x01;
constexpr uint8_t ID_BE_FLAG_VISIBLE      = 0x08;
constexpr uint8_t MARK_ASHLEY_BLOCKED_ICON = 0x1B; // yellow prohibition circle with slash
constexpr uint8_t MARK_ASHLEY_DANGER_ICON  = 0x1C; // red Danger / carried-away icon

// KEY_BTN flags from SDK/pad.h
constexpr uint64_t KEY_KAMAE       = 0x10ULL;            // Aim
constexpr uint64_t KEY_RELOCKON    = 0x20ULL;            // Reload / relockon
constexpr uint64_t KEY_FIRE        = 0x80ULL;            // Fire
constexpr uint64_t KEY_ASHLEY      = 0x200ULL;           // Wait / Follow Me
constexpr uint64_t KEY_KAMAE_KNIFE = 0x800ULL;           // Knife aim
constexpr uint64_t KEY_KNIFE       = 0x1000000000000ULL; // Quick knife
constexpr uint64_t KEY_KNIFE2      = 0x2000000000000ULL; // Quick knife alt

// Flags_SYSTEM from GameFlags.h (@ +0x54)
namespace FlagsSystem {
    constexpr uint32_t SYS_SOFT_RESET     = 0x04000000u; // idx 5
    constexpr uint32_t SYS_DATA_READ      = 0x02000000u; // idx 6
    constexpr uint32_t SYS_ROOMJUMP       = 0x01000000u; // idx 7
    constexpr uint32_t SYS_DOORDEMO       = 0x00200000u; // idx 10
    constexpr uint32_t SYS_CONTINUE       = 0x00080000u; // idx 12
    constexpr uint32_t SYS_SET_BLACK      = 0x00040000u; // idx 13
    constexpr uint32_t SYS_SSCRN_EXEC     = 0x00008000u; // idx 16
    constexpr uint32_t SYS_CARD_ACCESS    = 0x00000200u; // idx 22
    constexpr uint32_t SYS_LOAD_GAME      = 0x00000100u; // idx 23

    constexpr uint32_t TRANSITION_MASK =
        SYS_SOFT_RESET | SYS_DATA_READ | SYS_ROOMJUMP | SYS_DOORDEMO |
        SYS_CONTINUE | SYS_SET_BLACK | SYS_CARD_ACCESS | SYS_LOAD_GAME;
}

// Flags_STATUS from GameFlags.h (@ +0x501C..+0x5028)
namespace FlagsStatus0 {
    constexpr uint32_t STA_MOVIE_ON     = 0x10000000u; // idx 3
    constexpr uint32_t STA_MOVIE2_ON    = 0x04000000u; // idx 5
    constexpr uint32_t STA_CINESCO      = 0x01000000u; // idx 7
    constexpr uint32_t STA_PL_FIRE      = 0x00800000u; // idx 8
    constexpr uint32_t STA_09           = 0x00400000u; // idx 9
    constexpr uint32_t STA_DIEDEMO      = 0x00100000u; // idx 11
    constexpr uint32_t STA_SUB_SCRN     = 0x00040000u; // idx 13
    constexpr uint32_t STA_EVENT        = 0x00001000u; // idx 19
    constexpr uint32_t STA_ASHLEY_HIDE  = 0x00000800u; // idx 20
    constexpr uint32_t STA_SCOPE_CAMERA = 0x00000040u; // idx 25

    constexpr uint32_t MENU_OR_CUTSCENE_MASK =
        STA_MOVIE_ON | STA_MOVIE2_ON | STA_CINESCO | STA_SUB_SCRN | STA_EVENT;
}

namespace FlagsStatus1 {
    constexpr uint32_t STA_SUSPEND      = 0x10000000u; // idx 35
    constexpr uint32_t STA_PL_SPEAR_SET = 0x00800000u; // idx 40 (Boat harpoon aim)
    constexpr uint32_t STA_PL_SWIM      = 0x00400000u; // idx 41 (Lake swimming)
    constexpr uint32_t STA_CRITICAL     = 0x00020000u; // idx 46
    constexpr uint32_t STA_TAKEAWAY     = 0x00010000u; // idx 47 (Ashley carried away)
    constexpr uint32_t STA_PL_CATCHED   = 0x00008000u; // idx 48 (Player caught)
    constexpr uint32_t STA_PL_CATCHHOLD = 0x00002000u; // idx 50 (Player held)
}

namespace FlagsStatus2 {
    constexpr uint32_t STA_PL_EM_ACTION  = 0x40000000u; // idx 65 (Enemy grapple/QTE)
    constexpr uint32_t STA_SUB_CATCHED   = 0x20000000u; // idx 66 (Ashley caught)
    constexpr uint32_t STA_SSCRN_REQUEST = 0x04000000u; // idx 69 (SubScreen requested)
    constexpr uint32_t STA_EVENT_SYSYTEM = 0x00080000u; // idx 76
    constexpr uint32_t STA_INTO_SHOP     = 0x00040000u; // idx 77 (Merchant shop)
    constexpr uint32_t STA_TITLE         = 0x00008000u; // idx 80 (Title screen)
    constexpr uint32_t STA_RIFLE_READY   = 0x00002000u; // idx 82 (Rifle aim ready)
    constexpr uint32_t STA_TERMINAL      = 0x00000800u; // idx 84 (Radio/Terminal)

    constexpr uint32_t MENU_OR_CUTSCENE_MASK =
        STA_SSCRN_REQUEST | STA_EVENT_SYSYTEM | STA_INTO_SHOP | STA_TERMINAL;
}

namespace FlagsStatus3 {
    constexpr uint32_t STA_KLAUSER_TRANSFORM = 0x00800000u; // idx 104 (Krauser mutant arm)
    constexpr uint32_t STA_KLAUSER_OUGI_USE  = 0x00200000u; // idx 106 (Krauser arm special / STA_6A)
    constexpr uint32_t STA_DIV_EVENT_SET     = 0x00008000u; // idx 112 (QTE set)
    constexpr uint32_t STA_DIV_EVENT_ING     = 0x00004000u; // idx 113 (QTE active)
    constexpr uint32_t STA_NOW_LOADING       = 0x00002000u; // idx 114 (Loading screen)
    constexpr uint32_t STA_TYPEWRITER        = 0x00000800u; // idx 116 (Typewriter save)

    constexpr uint32_t MENU_OR_CUTSCENE_MASK = STA_NOW_LOADING | STA_TYPEWRITER;
}

// ============================================================================
// Memory Safety & Pattern Scanner
// ============================================================================

static bool IsValidRange(const void* ptr, size_t size) {
    if (!ptr || size == 0 || reinterpret_cast<uintptr_t>(ptr) < 0x10000) return false;

    constexpr DWORD kReadMask =
        PAGE_READONLY | PAGE_READWRITE | PAGE_WRITECOPY |
        PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY;

    uintptr_t cur = reinterpret_cast<uintptr_t>(ptr);
    uintptr_t end = cur + size;
    if (end < cur) return false;

    while (cur < end) {
        MEMORY_BASIC_INFORMATION mbi{};
        if (VirtualQuery(reinterpret_cast<const void*>(cur), &mbi, sizeof(mbi)) == 0) return false;
        if (mbi.State != MEM_COMMIT) return false;
        if (mbi.Protect & (PAGE_NOACCESS | PAGE_GUARD)) return false;
        if ((mbi.Protect & kReadMask) == 0) return false;

        uintptr_t regionEnd = reinterpret_cast<uintptr_t>(mbi.BaseAddress) + mbi.RegionSize;
        if (regionEnd <= cur) return false;
        cur = regionEnd;
    }
    return true;
}

static bool IsValidPtr(const void* ptr, size_t size = sizeof(void*)) {
    return IsValidRange(ptr, size);
}

template <typename T>
static T SafeRead(uintptr_t addr, T fallback = T{}) {
    if (!IsValidRange(reinterpret_cast<const void*>(addr), sizeof(T))) return fallback;
    return *reinterpret_cast<const T*>(addr);
}

static uintptr_t FindPattern(const char* patternStr) {
    if (!patternStr) return 0;

    HMODULE hMod = GetModuleHandleA(nullptr);
    if (!hMod || !IsValidRange(hMod, sizeof(IMAGE_DOS_HEADER))) return 0;

    auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(hMod);
    if (dos->e_magic != IMAGE_DOS_SIGNATURE) return 0;

    const uint8_t* base = reinterpret_cast<const uint8_t*>(hMod);
    if (!IsValidRange(base + dos->e_lfanew, sizeof(IMAGE_NT_HEADERS))) return 0;

    auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS*>(base + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE) return 0;

    const size_t size = nt->OptionalHeader.SizeOfImage;

    std::vector<int> bytes;
    const char* p = patternStr;
    while (*p) {
        while (*p == ' ' || *p == '\t') ++p;
        if (!*p) break;
        if (*p == '?') {
            bytes.push_back(-1);
            ++p;
            if (*p == '?') ++p;
        } else {
            char* end = nullptr;
            unsigned long val = std::strtoul(p, &end, 16);
            if (end == p || (*end != '\0' && *end != ' ' && *end != '\t') || val > 0xFFul) {
                return 0;
            }
            bytes.push_back(static_cast<int>(val));
            p = end;
        }
    }

    const size_t patLen = bytes.size();
    if (patLen == 0 || size < patLen) return 0;

    constexpr DWORD kReadMask =
        PAGE_READONLY | PAGE_READWRITE | PAGE_WRITECOPY |
        PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY;

    const uintptr_t imgStart = reinterpret_cast<uintptr_t>(base);
    const uintptr_t imgEnd   = imgStart + size;

    uintptr_t cur = imgStart;
    while (cur < imgEnd) {
        MEMORY_BASIC_INFORMATION mbi{};
        if (VirtualQuery(reinterpret_cast<const void*>(cur), &mbi, sizeof(mbi)) == 0) break;

        uintptr_t regEnd = reinterpret_cast<uintptr_t>(mbi.BaseAddress) + mbi.RegionSize;
        if (regEnd <= cur) break;

        const bool firstReadable =
            (mbi.State == MEM_COMMIT) &&
            ((mbi.Protect & (PAGE_NOACCESS | PAGE_GUARD)) == 0) &&
            ((mbi.Protect & kReadMask) != 0);

        if (!firstReadable) {
            cur = (regEnd < imgEnd) ? regEnd : imgEnd;
            continue;
        }

        // Coalesce adjacent readable regions so patterns crossing VirtualProtect page boundaries never split
        uintptr_t spanStart = cur;
        uintptr_t spanEnd   = (regEnd < imgEnd) ? regEnd : imgEnd;
        while (spanEnd < imgEnd) {
            MEMORY_BASIC_INFORMATION nextMbi{};
            if (VirtualQuery(reinterpret_cast<const void*>(spanEnd), &nextMbi, sizeof(nextMbi)) == 0) break;
            uintptr_t nextEnd = reinterpret_cast<uintptr_t>(nextMbi.BaseAddress) + nextMbi.RegionSize;
            if (nextEnd <= spanEnd) break;

            const bool nextReadable =
                (nextMbi.State == MEM_COMMIT) &&
                ((nextMbi.Protect & (PAGE_NOACCESS | PAGE_GUARD)) == 0) &&
                ((nextMbi.Protect & kReadMask) != 0);
            if (!nextReadable) break;

            spanEnd = (nextEnd < imgEnd) ? nextEnd : imgEnd;
        }

        if ((spanEnd - spanStart) >= patLen) {
            const uint8_t* regPtr = reinterpret_cast<const uint8_t*>(spanStart);
            const size_t   regLen = spanEnd - spanStart;
            for (size_t i = 0; i <= regLen - patLen; ++i) {
                bool found = true;
                for (size_t j = 0; j < patLen; ++j) {
                    if (bytes[j] != -1 && regPtr[i + j] != static_cast<uint8_t>(bytes[j])) {
                        found = false;
                        break;
                    }
                }
                if (found) {
                    return reinterpret_cast<uintptr_t>(regPtr + i);
                }
            }
        }
        cur = spanEnd;
    }

    return 0;
}

// ============================================================================
// Globals, Logging & Config
// ============================================================================

static FILE*      g_logFile = nullptr;
static std::mutex g_logMutex;

void LogMsg(const char* fmt, ...) {
    std::lock_guard<std::mutex> lock(g_logMutex);
    if (!g_logFile) return;
    va_list args;
    va_start(args, fmt);
    std::vfprintf(g_logFile, fmt, args);
    std::fprintf(g_logFile, "\n");
    std::fflush(g_logFile);
    va_end(args);
}

static void CloseLog() {
    std::lock_guard<std::mutex> lock(g_logMutex);
    if (g_logFile) {
        std::fclose(g_logFile);
        g_logFile = nullptr;
    }
}

struct Config {
    bool enabled = true;
    bool alwaysOnCritical = true;
    bool showOnEnemyAggro = true;
    float hideDelaySec = 3.5f;
    float fadeInSec = 0.20f;
    float fadeOutSec = 0.50f;
    int toggleVk = VK_F9;
    bool enableLog = true;
};

static Config LoadConfig(const std::string& iniPath) {
    Config cfg;
    cfg.enabled          = GetPrivateProfileIntA("DynamicHUD", "EnableDynamicHUD", 1, iniPath.c_str()) != 0;
    cfg.alwaysOnCritical = GetPrivateProfileIntA("DynamicHUD", "AlwaysOnCritical", 1, iniPath.c_str()) != 0;
    cfg.showOnEnemyAggro = GetPrivateProfileIntA("DynamicHUD", "ShowOnEnemyAggro", 1, iniPath.c_str()) != 0;

    char buf[64]{};
    GetPrivateProfileStringA("DynamicHUD", "HideDelaySeconds", "3.5", buf, sizeof(buf), iniPath.c_str());
    float delay = static_cast<float>(std::atof(buf));
    if (std::isfinite(delay) && delay >= 0.5f && delay <= 15.0f) cfg.hideDelaySec = delay;

    GetPrivateProfileStringA("DynamicHUD", "FadeInSeconds", "0.20", buf, sizeof(buf), iniPath.c_str());
    float fin = static_cast<float>(std::atof(buf));
    if (std::isfinite(fin) && fin >= 0.0f && fin <= 3.0f) cfg.fadeInSec = fin;

    GetPrivateProfileStringA("DynamicHUD", "FadeOutSeconds", "0.50", buf, sizeof(buf), iniPath.c_str());
    float fout = static_cast<float>(std::atof(buf));
    if (std::isfinite(fout) && fout >= 0.0f && fout <= 3.0f) cfg.fadeOutSec = fout;

    cfg.toggleVk  = GetPrivateProfileIntA("DynamicHUD", "ToggleKeyVK", VK_F9, iniPath.c_str());
    cfg.enableLog = GetPrivateProfileIntA("DynamicHUD", "EnableLog", 1, iniPath.c_str()) != 0;
    return cfg;
}

// ============================================================================
// HUD Alpha & Visibility Control
// ============================================================================

// Stores pre-scale native alpha per IDUnit slot so IDSystem::move computes animations/pulses/parent
// multiplication untouched, and fade scaling is applied cleanly post-move without altering pAlphaCurve_13C.
struct FadedUnitState {
    bool    modified         = false;
    uint8_t classNo          = 0;
    float   lastNativeAlpha  = 0.0f;
    float   lastWrittenAlpha = 0.0f;
};

static bool IsTargetHudClass(uint8_t classNo) {
    return classNo == IDC_LIFE_METER || classNo == IDC_BLLT_ICON || classNo == IDC_LASER_GAUGE;
}

static void RestorePreMoveUnitAlphas(IDSystem* idSys, std::vector<FadedUnitState>& faded) {
    if (faded.empty() || !IsValidRange(idSys, sizeof(IDSystem)) || !IsValidPtr(idSys->m_IdUnit_50)) {
        return;
    }
    int maxId = idSys->m_maxId_0;
    if (maxId <= 0 || maxId > 4096 || maxId != static_cast<int>(faded.size())) {
        faded.clear();
        return;
    }

    IDUnit* units = idSys->m_IdUnit_50;
    if (!IsValidRange(units, static_cast<size_t>(maxId) * sizeof(IDUnit))) {
        faded.clear();
        return;
    }

    for (int i = 0; i < maxId; ++i) {
        if (!faded[i].modified) continue;
        if (units[i].be_flag_0 != 0xFF &&
            units[i].classNo_2 == faded[i].classNo &&
            units[i].col_A_100 == faded[i].lastWrittenAlpha) {
            units[i].col_A_100 = faded[i].lastNativeAlpha;
        }
        faded[i].modified = false;
    }
}

static void ApplyPostMoveUnitFade(IDSystem* idSys, std::vector<FadedUnitState>& faded, float alpha) {
    if (!IsValidRange(idSys, sizeof(IDSystem)) || !IsValidPtr(idSys->m_IdUnit_50)) return;
    int maxId = idSys->m_maxId_0;
    if (maxId <= 0 || maxId > 4096) return;

    IDUnit* units = idSys->m_IdUnit_50;
    if (!IsValidRange(units, static_cast<size_t>(maxId) * sizeof(IDUnit))) return;

    if (static_cast<int>(faded.size()) != maxId) {
        faded.assign(maxId, FadedUnitState{});
    }

    for (int i = 0; i < maxId; ++i) {
        if (units[i].be_flag_0 != 0xFF &&
            (units[i].be_flag_0 & 0x01u) != 0 &&
            IsTargetHudClass(units[i].classNo_2)) {
            float nativeAlpha = units[i].col_A_100;
            if (faded[i].modified &&
                faded[i].classNo == units[i].classNo_2 &&
                units[i].col_A_100 == faded[i].lastWrittenAlpha) {
                nativeAlpha = faded[i].lastNativeAlpha;
            }
            float scaledAlpha = nativeAlpha * alpha;
            units[i].col_A_100         = scaledAlpha;
            faded[i].modified          = true;
            faded[i].classNo           = units[i].classNo_2;
            faded[i].lastNativeAlpha   = nativeAlpha;
            faded[i].lastWrittenAlpha  = scaledAlpha;
        } else {
            faded[i].modified = false;
        }
    }
}

// Tracks which target HUD classes bio4.exe itself has hidden via IDSystem::disp(..., 0)
// so ForceRestoreHudNow / fade-in never re-show the HUD during cutscenes, puzzles, or events.
static std::atomic<uint8_t> g_gameDispOffMask{0};
static std::atomic<bool>    g_modHidingHud{false};

static uint8_t GetTargetHudBit(uint8_t classNo) {
    if (classNo == IDC_LIFE_METER)  return 0x01u;
    if (classNo == IDC_BLLT_ICON)   return 0x02u;
    if (classNo == IDC_LASER_GAUGE) return 0x04u;
    return 0;
}

static void SyncTargetDispOff(IDSystem* idSys, bool modWantsHidden) {
    g_modHidingHud.store(modWantsHidden, std::memory_order_release);
    if (!IsValidRange(idSys, sizeof(IDSystem))) return;
    const uint8_t gameMask = g_gameDispOffMask.load(std::memory_order_acquire);
    idSys->setDispOff(IDC_LIFE_METER,  modWantsHidden || ((gameMask & 0x01u) != 0));
    idSys->setDispOff(IDC_BLLT_ICON,   modWantsHidden || ((gameMask & 0x02u) != 0));
    idSys->setDispOff(IDC_LASER_GAUGE, modWantsHidden || ((gameMask & 0x04u) != 0));
}

static void ForceRestoreHudNow(IDSystem* idSys,
                               std::vector<FadedUnitState>& faded,
                               float& fadeAlpha,
                               bool& currentlyHidden) {
    RestorePreMoveUnitAlphas(idSys, faded);
    faded.clear();
    if (currentlyHidden || g_modHidingHud.load(std::memory_order_acquire)) {
        SyncTargetDispOff(idSys, false);
    } else {
        g_modHidingHud.store(false, std::memory_order_release);
    }
    fadeAlpha = 1.0f;
    currentlyHidden = false;
}

static bool IsAshleyDangerIconVisible(const IDSystem* idSys, bool ashleyHiding) {
    if (!IsValidRange(idSys, sizeof(IDSystem)) || !IsValidPtr(idSys->m_IdUnit_50)) {
        return false;
    }
    const int maxId = idSys->m_maxId_0;
    if (maxId <= 0 || maxId > 4096) {
        return false;
    }

    const IDUnit* units = idSys->m_IdUnit_50;
    if (!IsValidRange(units, static_cast<size_t>(maxId) * sizeof(IDUnit))) {
        return false;
    }

    constexpr uint8_t kVisibleMask = ID_BE_FLAG_ACTIVE | ID_BE_FLAG_VISIBLE;
    for (int i = 0; i < maxId; ++i) {
        const IDUnit& unit = units[i];
        if (unit.be_flag_0 == 0xFF ||
            (unit.be_flag_0 & kVisibleMask) != kVisibleMask ||
            unit.classNo_2 != IDC_LIFE_METER) {
            continue;
        }
        if (unit.markNo_3 == MARK_ASHLEY_DANGER_ICON) {
            return true;
        }
        if (!ashleyHiding && unit.markNo_3 == MARK_ASHLEY_BLOCKED_ICON) {
            return true;
        }
    }
    return false;
}

// ============================================================================
// Enemy Aggro Detection (cEmMgr)
// ============================================================================

// Checks cEmMgr for any alive enemy currently in aggro/attack state against Leon.
static bool IsAnyEnemyAggroed(uintptr_t emMgrAddr) {
    if (!emMgrAddr || !IsValidRange(reinterpret_cast<const void*>(emMgrAddr), 0x10)) return false;

    const uintptr_t arrayBase  = SafeRead<uintptr_t>(emMgrAddr + 0x04);
    const uint32_t  arrayCount = SafeRead<uint32_t>(emMgrAddr + 0x08);
    const uint32_t  blockSize  = SafeRead<uint32_t>(emMgrAddr + 0x0C);

    if (!arrayBase || arrayCount == 0 || arrayCount > 256 || blockSize < 0x800 || blockSize > 0x2000) {
        return false;
    }

    const size_t totalBytes = static_cast<size_t>(arrayCount) * blockSize;
    if (!IsValidRange(reinterpret_cast<const void*>(arrayBase), totalBytes)) {
        return false;
    }

    for (uint32_t i = 0; i < arrayCount; ++i) {
        const uintptr_t em = arrayBase + (i * blockSize);

        // Must be ALIVE (0x1), and not DEAD (0x200) or DESTRUCT (0x400).
        const uint32_t beFlag = *reinterpret_cast<const uint32_t*>(em + 0x04);
        if ((beFlag & 0x601u) != 0x01u) continue;

        // Must have positive HP and active combat status bit 5 (0x20)
        const int16_t hp = *reinterpret_cast<const int16_t*>(em + 0x324);
        if (hp <= 0) continue;

        const uint32_t statusFlag = *reinterpret_cast<const uint32_t*>(em + 0x3CC);
        if ((statusFlag & 0x20u) == 0) continue;

        // Routine0 must be active (not 0=Init and not 3=Die)
        const uint8_t rno0 = *reinterpret_cast<const uint8_t*>(em + 0xFC);
        if (rno0 == 0 || rno0 == 3) continue;

        const uint8_t emId   = *reinterpret_cast<const uint8_t*>(em + 0x100);
        const uint8_t emType = *reinterpret_cast<const uint8_t*>(em + 0x101);

        // Filter out non-enemies (Player/Ashley/Luis < 0x10, Merchant 0x18, animals/traps 0x23..0x2A except 0x25 Plaga,
        // Truck 0x3B, Helicopter 0x3D, Cannon 0x4B/0x4E, Objects >= 0x4F, and scripted/Merchant type 6)
        if (emId < 0x10 || emId >= 0x4F) continue;
        if (emId == 0x18 || emId == 0x3B || emId == 0x3D || emId == 0x4B || emId == 0x4E) continue;
        if (emId >= 0x23 && emId <= 0x2A && emId != 0x25) continue;
        if (emType == 6) continue;

        // 1. Ganados, Zealots, Soldiers (and Garrador slots 0x1B/0x1C)
        const bool isGanadoRange = (emId >= 0x10 && emId <= 0x20) || (emId >= 0x40 && emId <= 0x4E);
        if (isGanadoRange) {
            const uint32_t beFlg4B0 = *reinterpret_cast<const uint32_t*>(em + 0x4B0);
            const uint8_t  plInCk   = *reinterpret_cast<const uint8_t*>(em + 0x7F6);
            if ((beFlg4B0 & 0x100u) != 0 || plInCk != 0 || (statusFlag & 0x01u) != 0) {
                return true;
            }
            continue;
        }

        // 2. Verdugo (0x2C), Novistador (0x2D), Regenerator / Iron Maiden (0x36)
        if (emId == 0x2C || emId == 0x2D || emId == 0x36) {
            const uint32_t flags408 = *reinterpret_cast<const uint32_t*>(em + 0x408);
            if ((flags408 & 0x200u) != 0 || (statusFlag & 0x01u) != 0) {
                return true;
            }
            continue;
        }

        // 3. Dogs / Colmillos (0x21, 0x22): r_no_1 == 3 is hidden/sleeping in bushes
        if (emId == 0x21 || emId == 0x22) {
            const uint8_t rno1 = *reinterpret_cast<const uint8_t*>(em + 0xFD);
            if (rno1 != 3 || (statusFlag & 0x01u) != 0) {
                return true;
            }
            continue;
        }

        // 4. Parasites (0x25), Spiders (0x2E), Knights (0x3C), and Bosses
        const float distToPl = *reinterpret_cast<const float*>(em + 0x378);
        if ((statusFlag & 0x01u) != 0 || (std::isfinite(distToPl) && distToPl > 0.0f && distToPl < 25000.0f)) {
            return true;
        }
    }

    return false;
}

// Primary pattern wildcards the D3DCreate behavior flag byte (0x44 -> 0x40 when re4_tweaks MultithreadFix is enabled).
static void* ResolveD3DDevicePtr(int& outSource) {
    uintptr_t patD3D = FindPattern("8B 35 ? ? ? ? 8B 0D ? ? ? ? 8B 11 68 ? ? ? ? 68 ? ? ? ? 6A ? 56 8B 35");
    if (patD3D) {
        outSource = 1;
        return *reinterpret_cast<void**>(patD3D + 15);
    }

    uintptr_t patFb1 = FindPattern("56 8B F1 C7 06 00 00 00 00 A1 ? ? ? ? 8B 08 8B 91 5C 01 00 00");
    if (patFb1) {
        outSource = 2;
        return *reinterpret_cast<void**>(patFb1 + 10);
    }

    uintptr_t patFb2 = FindPattern("5F 32 C0 5E 5D C2 0C 00 8B 0D ? ? ? ? 53 8B 19 57 52 50");
    if (patFb2) {
        outSource = 3;
        return *reinterpret_cast<void**>(patFb2 + 10);
    }

    outSource = 0;
    return nullptr;
}

// ============================================================================
// Runtime HUD State & MainLoop Hook (with Polling Fallback)
// ============================================================================

struct DynamicHudRuntime {
    uint8_t** pG_ptr       = nullptr;
    void**    pPL_ptr      = nullptr;
    void**    pAS_ptr      = nullptr;
    Cockpit*  cckpt        = nullptr;
    IDSystem* idSys        = nullptr;
    uintptr_t emMgrAddr    = 0;
    uint32_t* ptrKeyBtnOn  = nullptr;
    uint32_t* ptrKeyBtnTrg = nullptr;

    bool            prevModEnabled = true;
    OverlaySettings prevLiveCfg{};

    int16_t  prevLeonHp      = -1;
    int16_t  prevLeonMaxHp   = -1;
    int16_t  prevAshleyHp    = -1;
    int16_t  prevAshleyMaxHp = -1;
    uint8_t  prevAmmo        = 0xFF;
    uint8_t  prevWeaponNo    = 0xFF;
    uint16_t prevRoomId      = 0xFFFF;
    uint8_t  prevPart        = 0xFF;
    bool     hasRoomBaseline = false;

    bool     prevAshleyCommand = false;
    bool     wasInGameplay     = false;
    uint32_t prevDiag          = 0xFFFFFFFFu;
    uint32_t prevEdgeMask      = 0;

    uint8_t   prevPlRno0            = 0xFF;
    uint8_t   prevWepState          = 0xFF;
    bool      reloadingActive       = false;
    ULONGLONG reloadEnterTick       = 0;
    ULONGLONG grabEnterTick         = 0;
    ULONGLONG knifeSuppressUntilTick = 0;
    ULONGLONG aggroHoldUntilTick    = 0;

    ULONGLONG     lastTriggerTick = 0;
    LARGE_INTEGER qpcFreq{};
    LARGE_INTEGER lastQpc{};
    bool          hasQpc = false;

    float                       fadeAlpha       = 1.0f;
    bool                        currentlyHidden = false;
    std::vector<FadedUnitState> fadedUnits;

    void resetBaselines() {
        prevLeonHp             = -1;
        prevLeonMaxHp          = -1;
        prevAshleyHp           = -1;
        prevAshleyMaxHp        = -1;
        prevAmmo               = 0xFF;
        prevWeaponNo           = 0xFF;
        prevPlRno0             = 0xFF;
        prevWepState           = 0xFF;
        reloadingActive        = false;
        reloadEnterTick        = 0;
        grabEnterTick          = 0;
        knifeSuppressUntilTick = 0;
        aggroHoldUntilTick     = 0;
        prevAshleyCommand      = false;
    }
};

using IDSystemMoveFn = void(__thiscall*)(IDSystem*);

static std::atomic<bool> g_shuttingDown{false};
static std::atomic<bool> g_idSysMoveHookActive{false};
static HANDLE            g_modThread = nullptr;
static IDSystemMoveFn    oIDSystemMove = nullptr;

static std::mutex        g_hudMutex;
static DynamicHudRuntime g_hud;

static float ComputeDeltaSeconds(DynamicHudRuntime& hud) {
    LARGE_INTEGER nowQpc{};
    if (hud.qpcFreq.QuadPart > 0 && QueryPerformanceCounter(&nowQpc)) {
        if (!hud.hasQpc) {
            hud.lastQpc = nowQpc;
            hud.hasQpc = true;
            return 0.0f;
        }
        double raw = static_cast<double>(nowQpc.QuadPart - hud.lastQpc.QuadPart) /
                     static_cast<double>(hud.qpcFreq.QuadPart);
        hud.lastQpc = nowQpc;
        if (!std::isfinite(raw) || raw < 0.0) raw = 0.0;
        if (raw > 0.1) raw = 0.1;
        return static_cast<float>(raw);
    }
    return 0.016f;
}

static void StepDynamicHUD() {
    std::lock_guard<std::mutex> lock(g_hudMutex);
    DynamicHudRuntime& h = g_hud;

    const ULONGLONG frameNow = GetTickCount64();
    const float dt = ComputeDeltaSeconds(h);

    const OverlaySettings liveCfg = Overlay::SanitizeSettings(Overlay::GetSettings());
    const bool modEnabled = liveCfg.bEnabled;
    const bool cfgTimingChanged =
        (liveCfg.bAlwaysOnCritical != h.prevLiveCfg.bAlwaysOnCritical) ||
        (liveCfg.bShowOnEnemyAggro != h.prevLiveCfg.bShowOnEnemyAggro) ||
        (std::fabs(liveCfg.hideDelaySec - h.prevLiveCfg.hideDelaySec) > 0.0005f) ||
        (std::fabs(liveCfg.fadeInSec    - h.prevLiveCfg.fadeInSec)    > 0.0005f) ||
        (std::fabs(liveCfg.fadeOutSec   - h.prevLiveCfg.fadeOutSec)   > 0.0005f);
    h.prevLiveCfg = liveCfg;

    // P0: Disabled via overlay or INI -> restore HUD immediately
    if (!modEnabled) {
        if (h.prevModEnabled || h.wasInGameplay ||
            h.currentlyHidden || h.fadeAlpha < 0.999f) {
            if (IsValidRange(h.idSys, sizeof(IDSystem))) {
                ForceRestoreHudNow(h.idSys, h.fadedUnits, h.fadeAlpha, h.currentlyHidden);
            } else {
                g_modHidingHud.store(false, std::memory_order_release);
                h.fadeAlpha = 1.0f;
                h.currentlyHidden = false;
                h.fadedUnits.clear();
            }
            h.wasInGameplay = false;
            h.resetBaselines();
            if (h.prevModEnabled) {
                LogMsg("[DynamicHUD] Disabled via overlay - HUD restored");
            }
        }
        h.prevModEnabled = false;
        return;
    }

    if (!h.prevModEnabled) {
        h.lastTriggerTick = frameNow;
        h.wasInGameplay = false;
        LogMsg("[DynamicHUD] Enabled via overlay");
    }
    h.prevModEnabled = true;

    if (!IsValidPtr(h.pG_ptr) || !IsValidRange(h.idSys, sizeof(IDSystem)) ||
        !IsValidRange(h.cckpt, sizeof(Cockpit)) || !IsValidRange(h.ptrKeyBtnOn, sizeof(uint64_t))) {
        return;
    }

    Overlay::SyncPauseState();

    uint8_t* pG = *h.pG_ptr;
    if (!IsValidRange(pG, GlobalOffsets::FLAGS_STATUS_3 + sizeof(uint32_t))) return;
    const uintptr_t pGAddr = reinterpret_cast<uintptr_t>(pG);

    const uint8_t  rno0           = SafeRead<uint8_t>(pGAddr + GlobalOffsets::RNO0_20);
    const uint32_t sys0           = SafeRead<uint32_t>(pGAddr + GlobalOffsets::FLAGS_SYSTEM_0);
    const uint32_t rawStop0       = SafeRead<uint32_t>(pGAddr + GlobalOffsets::FLAGS_STOP_0);
    const uint32_t effectiveStop0 = Overlay::GetEffectiveStopFlags(rawStop0);
    const uint16_t curRoomId      = SafeRead<uint16_t>(pGAddr + GlobalOffsets::CUR_ROOM_ID);
    const uint8_t  curPart        = SafeRead<uint8_t>(pGAddr + GlobalOffsets::CUR_PART);
    const int16_t  leonHp         = SafeRead<int16_t>(pGAddr + GlobalOffsets::PLAYER_HP_CUR);
    const int16_t  leonMaxHp      = SafeRead<int16_t>(pGAddr + GlobalOffsets::PLAYER_HP_MAX);
    const int16_t  ashleyHp       = SafeRead<int16_t>(pGAddr + GlobalOffsets::SUB_HP_CUR);
    const int16_t  ashleyMaxHp    = SafeRead<int16_t>(pGAddr + GlobalOffsets::SUB_HP_MAX);
    const uint8_t  weaponNo       = SafeRead<uint8_t>(pGAddr + GlobalOffsets::WEAPON_NO);
    const uint8_t  plType         = SafeRead<uint8_t>(pGAddr + GlobalOffsets::PL_TYPE);
    const uint32_t sta0           = SafeRead<uint32_t>(pGAddr + GlobalOffsets::FLAGS_STATUS_0);
    const uint32_t sta1           = SafeRead<uint32_t>(pGAddr + GlobalOffsets::FLAGS_STATUS_1);
    const uint32_t sta2           = SafeRead<uint32_t>(pGAddr + GlobalOffsets::FLAGS_STATUS_2);
    const uint32_t sta3           = SafeRead<uint32_t>(pGAddr + GlobalOffsets::FLAGS_STATUS_3);

    const bool roomChanged = h.hasRoomBaseline && (curRoomId != h.prevRoomId || curPart != h.prevPart);
    h.prevRoomId = curRoomId;
    h.prevPart = curPart;
    h.hasRoomBaseline = true;

    void* pPL = IsValidPtr(h.pPL_ptr) ? *h.pPL_ptr : nullptr;
    const uintptr_t pPLAddr = reinterpret_cast<uintptr_t>(pPL);
    const bool pPLValid = IsValidRange(pPL, PlayerOffsets::WEP_7D8 + sizeof(uintptr_t));
    const uint32_t plBeFlag = pPLValid ? SafeRead<uint32_t>(pPLAddr + PlayerOffsets::BE_FLAG_4) : 0;
    const uint8_t  plRno0   = pPLValid ? SafeRead<uint8_t>(pPLAddr + PlayerOffsets::R_NO_0_FC) : 0;
    const uint8_t  binoRno  = pPLValid ? SafeRead<uint8_t>(pPLAddr + PlayerOffsets::BINO_RNO_56F) : 0;

    // Diagnostic-only state mask (logged on change, never blocks)
    uint32_t diag = 0;
    if (rno0 != 3)                                         diag |= 0x00001;
    if ((plBeFlag & 0x601u) == 0)                          diag |= 0x00002;
    if (plRno0 == 3)                                       diag |= 0x00004;
    if ((sys0 & FlagsSystem::TRANSITION_MASK) != 0)        diag |= 0x00008;
    if ((sta0 & FlagsStatus0::STA_DIEDEMO) != 0)           diag |= 0x00010;
    if ((sta2 & FlagsStatus2::STA_TITLE) != 0)             diag |= 0x00020;
    if ((sta3 & FlagsStatus3::STA_NOW_LOADING) != 0)       diag |= 0x00040;
    if (h.idSys->setCk(IDC_DEAD))                          diag |= 0x00080;
    if (h.idSys->setCk(IDC_CONTINUE))                      diag |= 0x00100;
    if (h.idSys->setCk(IDC_TITLE))                         diag |= 0x00200;
    if ((sys0 & FlagsSystem::SYS_SSCRN_EXEC) != 0)         diag |= 0x00400;
    if ((sta0 & FlagsStatus0::MENU_OR_CUTSCENE_MASK) != 0) diag |= 0x00800;
    if ((sta1 & FlagsStatus1::STA_SUSPEND) != 0)           diag |= 0x01000;
    if ((sta2 & FlagsStatus2::MENU_OR_CUTSCENE_MASK) != 0) diag |= 0x02000;
    if ((sta3 & FlagsStatus3::MENU_OR_CUTSCENE_MASK) != 0) diag |= 0x04000;
    if (binoRno != 0)                                      diag |= 0x08000;
    if (h.idSys->setCk(IDC_BINOCULAR))                     diag |= 0x10000;
    if (h.idSys->setCk(IDC_SCOPE))                         diag |= 0x20000;
    if ((sta0 & FlagsStatus0::STA_SCOPE_CAMERA) != 0)      diag |= 0x40000;
    const uint8_t gameDispOffMask = g_gameDispOffMask.load(std::memory_order_acquire);
    const bool gameHidHud = (gameDispOffMask & 0x01u) != 0;
    if (effectiveStop0 != 0)                               diag |= 0x80000;
    if (gameHidHud)                                        diag |= 0x100000;
    if (diag != h.prevDiag) {
        LogMsg("[DynamicHUD][diag] mask=0x%06X gdo=%u rno0=%u plRno0=%u bino=%u room=%04X stop=%08X sys=%08X sta=%08X %08X %08X %08X",
               diag, static_cast<unsigned>(gameDispOffMask), rno0, plRno0, binoRno, curRoomId, effectiveStop0, sys0, sta0, sta1, sta2, sta3);
        h.prevDiag = diag;
    }

    const bool inGameplay =
        pPLValid &&
        (effectiveStop0 == 0) &&
        h.idSys->setCk(IDC_LIFE_METER) &&
        !gameHidHud &&
        (leonHp > 0) &&
        !roomChanged;

    if (!inGameplay) {
        if (h.wasInGameplay || h.currentlyHidden || h.fadeAlpha < 0.999f) {
            ForceRestoreHudNow(h.idSys, h.fadedUnits, h.fadeAlpha, h.currentlyHidden);
        }
        h.wasInGameplay = false;
        h.resetBaselines();
        h.prevEdgeMask = 0;
        return;
    }

    // Read gameplay input and weapon/companion state
    const uint64_t keysOn  = *reinterpret_cast<const uint64_t*>(h.ptrKeyBtnOn);
    const uint64_t keysTrg = IsValidRange(h.ptrKeyBtnTrg, sizeof(uint64_t))
                                 ? *reinterpret_cast<const uint64_t*>(h.ptrKeyBtnTrg)
                                 : 0ULL;
    const uint64_t keys    = keysOn | keysTrg;
    const uint8_t  ammo    = h.cckpt->m_BlltInfo_6C.m_num_1;

    void* pAS = IsValidPtr(h.pAS_ptr) ? *h.pAS_ptr : nullptr;
    const bool ashleyPresent = IsValidPtr(pAS) && (ashleyMaxHp > 0);

    // Read weapon model state (cPlayer -> Wep_7D8 -> m_pWep_34 -> r_no_0_352)
    uint8_t wepState = 0;
    uintptr_t pPlWep = SafeRead<uintptr_t>(pPLAddr + PlayerOffsets::WEP_7D8);
    if (IsValidRange(reinterpret_cast<const void*>(pPlWep), PlayerOffsets::PLWEP_M_PWEP + sizeof(uintptr_t))) {
        uintptr_t pObjWep = SafeRead<uintptr_t>(pPlWep + PlayerOffsets::PLWEP_M_PWEP);
        if (IsValidRange(reinterpret_cast<const void*>(pObjWep), PlayerOffsets::OBJWEP_R_NO_0 + sizeof(uint8_t))) {
            wepState = SafeRead<uint8_t>(pObjWep + PlayerOffsets::OBJWEP_R_NO_0);
        }
    }

    const bool holdingKnife = (keys & (KEY_KAMAE_KNIFE | KEY_KNIFE | KEY_KNIFE2)) != 0;
    if (holdingKnife) {
        h.knifeSuppressUntilTick = frameNow + 1000;
    } else if ((keys & KEY_KAMAE) != 0) {
        h.knifeSuppressUntilTick = 0;
    }
    const bool inKnifeAction = holdingKnife || (frameNow < h.knifeSuppressUntilTick);

    // Edge-triggered status flags
    uint32_t edgeMask = 0;
    if ((sta2 & FlagsStatus2::STA_PL_EM_ACTION) != 0)                      edgeMask |= 0x00001u;
    if ((sta3 & FlagsStatus3::STA_DIV_EVENT_SET) != 0)                     edgeMask |= 0x00002u;
    if ((sta3 & FlagsStatus3::STA_DIV_EVENT_ING) != 0)                     edgeMask |= 0x00004u;
    if ((sta1 & FlagsStatus1::STA_CRITICAL) != 0)                          edgeMask |= 0x00008u;
    if ((sta2 & FlagsStatus2::STA_RIFLE_READY) != 0)                       edgeMask |= 0x00010u;
    if ((sta1 & FlagsStatus1::STA_PL_SPEAR_SET) != 0)                      edgeMask |= 0x00020u;
    if ((sta1 & FlagsStatus1::STA_PL_SWIM) != 0)                           edgeMask |= 0x00040u;
    if ((sta3 & FlagsStatus3::STA_KLAUSER_TRANSFORM) != 0)                 edgeMask |= 0x00080u;
    if (plType == 4 && (sta3 & FlagsStatus3::STA_KLAUSER_OUGI_USE) != 0)   edgeMask |= 0x00100u;
    if (plRno0 != 0)                                                       edgeMask |= 0x00200u;
    if ((sta0 & FlagsStatus0::STA_SCOPE_CAMERA) != 0)                      edgeMask |= 0x00400u;
    if (binoRno != 0)                                                      edgeMask |= 0x00800u;
    if (ashleyPresent && (sta2 & FlagsStatus2::STA_SUB_CATCHED) != 0)      edgeMask |= 0x01000u;
    if (ashleyPresent && (sta1 & FlagsStatus1::STA_TAKEAWAY) != 0)         edgeMask |= 0x02000u;
    if (ashleyPresent && (sta0 & FlagsStatus0::STA_09) != 0)               edgeMask |= 0x04000u;
    if (ashleyPresent && (sta0 & FlagsStatus0::STA_ASHLEY_HIDE) != 0)      edgeMask |= 0x08000u;
    if (!inKnifeAction && (sta0 & FlagsStatus0::STA_PL_FIRE) != 0)         edgeMask |= 0x10000u;
    if ((sta1 & (FlagsStatus1::STA_PL_CATCHED | FlagsStatus1::STA_PL_CATCHHOLD)) != 0) edgeMask |= 0x20000u;

    if (!h.wasInGameplay) {
        h.prevLeonHp             = leonHp;
        h.prevLeonMaxHp          = leonMaxHp;
        h.prevAshleyHp           = ashleyHp;
        h.prevAshleyMaxHp        = ashleyMaxHp;
        h.prevAmmo               = ammo;
        h.prevWeaponNo           = weaponNo;
        h.prevPlRno0             = plRno0;
        h.prevWepState           = wepState;
        h.reloadingActive        = false;
        h.reloadEnterTick        = 0;
        h.grabEnterTick          = 0;
        h.knifeSuppressUntilTick = holdingKnife ? (frameNow + 1000) : 0;
        h.prevAshleyCommand      = false;
        h.prevEdgeMask           = edgeMask;
        h.wasInGameplay          = true;
        h.lastTriggerTick        = frameNow;
    }

    const uint32_t edgeChanged = edgeMask ^ h.prevEdgeMask;
    h.prevEdgeMask = edgeMask;

    bool trigger = cfgTimingChanged || (edgeChanged != 0);

    // 1. Aiming / Firing / Reloading input
    if ((keys & (KEY_KAMAE | KEY_RELOCKON)) != 0 || (!inKnifeAction && (keys & KEY_FIRE) != 0)) {
        trigger = true;
    }

    // 2. Player HP / max HP changed
    if (leonHp != h.prevLeonHp || leonMaxHp != h.prevLeonMaxHp) {
        trigger = true;
        h.prevLeonHp = leonHp;
        h.prevLeonMaxHp = leonMaxHp;
    }

    // 2b. Player main routine entered non-zero state
    if (plRno0 != h.prevPlRno0) {
        if (plRno0 != 0) {
            trigger = true;
        }
        h.prevPlRno0 = plRno0;
    }

    // 3. Weapon model state edge + bounded reload sustain
    if (wepState != h.prevWepState) {
        if ((!inKnifeAction && wepState == 3) || wepState == 5) {
            trigger = true;
        }
        if (wepState == 5) {
            h.reloadingActive = true;
            h.reloadEnterTick = frameNow;
        }
        h.prevWepState = wepState;
    }

    // 3b. Ammo changed or Weapon switch
    if (ammo != h.prevAmmo || weaponNo != h.prevWeaponNo) {
        trigger = true;
        h.prevAmmo = ammo;
        h.prevWeaponNo = weaponNo;
        h.reloadingActive = false;
    }

    if (h.reloadingActive) {
        if (wepState != 5 || (frameNow - h.reloadEnterTick) >= 2500) {
            h.reloadingActive = false;
        } else {
            trigger = true;
        }
    }

    // 3c. Player or Ashley grabbed / carried away (bounded 6s sustain)
    const bool grabActive =
        ((sta1 & (FlagsStatus1::STA_PL_CATCHED | FlagsStatus1::STA_PL_CATCHHOLD)) != 0) ||
        (ashleyPresent && ((sta1 & FlagsStatus1::STA_TAKEAWAY) != 0 ||
                           (sta2 & FlagsStatus2::STA_SUB_CATCHED) != 0));
    if (grabActive) {
        if (h.grabEnterTick == 0) {
            h.grabEnterTick = frameNow;
        }
        if ((frameNow - h.grabEnterTick) < 6000) {
            trigger = true;
        }
    } else {
        h.grabEnterTick = 0;
    }

    // 4. Ashley triggers (HP change, command edge, danger/blocked icon)
    if (ashleyPresent) {
        if (ashleyHp != h.prevAshleyHp || ashleyMaxHp != h.prevAshleyMaxHp) {
            trigger = true;
            h.prevAshleyHp = ashleyHp;
            h.prevAshleyMaxHp = ashleyMaxHp;
        }
        const bool ashleyCmd = (keys & KEY_ASHLEY) != 0;
        if (ashleyCmd && !h.prevAshleyCommand) {
            trigger = true;
        }
        h.prevAshleyCommand = ashleyCmd;

        const bool isAshleyEntity = SafeRead<uint8_t>(reinterpret_cast<uintptr_t>(pAS) + 0x100) == 0x03u;
        const bool ashleyHiding   = (sta0 & FlagsStatus0::STA_ASHLEY_HIDE) != 0;
        if (isAshleyEntity && IsAshleyDangerIconVisible(h.idSys, ashleyHiding)) {
            trigger = true;
        }
    } else {
        h.prevAshleyHp = ashleyHp;
        h.prevAshleyMaxHp = ashleyMaxHp;
        h.prevAshleyCommand = false;
    }

    // 5. Critical health Always-On
    const int16_t playerRedHpThreshold = (plType == 1) ? 200 : 400;
    const bool playerCritical = (leonHp > 0) && (leonHp < playerRedHpThreshold);
    const bool ashleyCritical = ashleyPresent && (ashleyHp > 0) && (ashleyHp < 200);
    if (liveCfg.bAlwaysOnCritical && (playerCritical || ashleyCritical)) {
        trigger = true;
    }

    // 6. Enemy Aggro
    if (liveCfg.bShowOnEnemyAggro) {
        if (IsAnyEnemyAggroed(h.emMgrAddr)) {
            h.aggroHoldUntilTick = frameNow + 600;
        }
        if (frameNow < h.aggroHoldUntilTick) {
            trigger = true;
        }
    } else {
        h.aggroHoldUntilTick = 0;
    }

    // P5: Fade state machine (applied post-IDSystem::move on col_A_100 only)
    if (trigger) {
        h.lastTriggerTick = frameNow;
    }

    const ULONGLONG hideDelayMs = static_cast<ULONGLONG>(liveCfg.hideDelaySec * 1000.0f);
    const bool wantHide = (frameNow - h.lastTriggerTick) >= hideDelayMs;

    if (wantHide) {
        if (liveCfg.fadeOutSec > 0.01f) {
            h.fadeAlpha -= dt / liveCfg.fadeOutSec;
            if (h.fadeAlpha < 0.0f) h.fadeAlpha = 0.0f;
        } else {
            h.fadeAlpha = 0.0f;
        }

        if (h.fadeAlpha <= 0.001f) {
            h.fadeAlpha = 0.0f;
            ApplyPostMoveUnitFade(h.idSys, h.fadedUnits, 0.0f);
            if (!h.currentlyHidden) {
                SyncTargetDispOff(h.idSys, true);
                h.currentlyHidden = true;
                LogMsg("[DynamicHUD] HUD HIDDEN");
            }
        } else {
            ApplyPostMoveUnitFade(h.idSys, h.fadedUnits, h.fadeAlpha);
        }
    } else {
        if (liveCfg.fadeInSec > 0.01f) {
            h.fadeAlpha += dt / liveCfg.fadeInSec;
            if (h.fadeAlpha > 1.0f) h.fadeAlpha = 1.0f;
        } else {
            h.fadeAlpha = 1.0f;
        }

        if (h.fadeAlpha >= 0.999f) {
            h.fadeAlpha = 1.0f;
            RestorePreMoveUnitAlphas(h.idSys, h.fadedUnits);
            if (h.currentlyHidden) {
                SyncTargetDispOff(h.idSys, false);
                h.currentlyHidden = false;
                LogMsg("[DynamicHUD] HUD FADE IN");
            }
        } else {
            ApplyPostMoveUnitFade(h.idSys, h.fadedUnits, h.fadeAlpha);
            if (h.currentlyHidden) {
                SyncTargetDispOff(h.idSys, false);
                h.currentlyHidden = false;
                LogMsg("[DynamicHUD] HUD FADE IN");
            }
        }
    }
}

using IDSystemDispFn  = void(__thiscall*)(IDSystem*, uint32_t, uint32_t);
using IDSystemClearFn = void(__thiscall*)(IDSystem*);

static IDSystemDispFn  oIDSystemDisp  = nullptr;
static IDSystemClearFn oIDSystemClear = nullptr;

static void __fastcall hkIDSystemDisp(IDSystem* thisPtr, void* /*edx*/, uint32_t classNoRaw, uint32_t showRaw) {
    const uint8_t classNo = static_cast<uint8_t>(classNoRaw & 0xFFu);
    const uint8_t show    = static_cast<uint8_t>(showRaw & 0xFFu);
    const uint8_t bit     = GetTargetHudBit(classNo);

    if (!g_shuttingDown.load(std::memory_order_acquire) &&
        thisPtr != nullptr &&
        thisPtr == g_hud.idSys &&
        bit != 0) {
        if (show == 0) {
            g_gameDispOffMask.fetch_or(bit, std::memory_order_acq_rel);
        } else if (show == 1) {
            g_gameDispOffMask.fetch_and(static_cast<uint8_t>(~bit), std::memory_order_acq_rel);
        }
    }

    if (oIDSystemDisp) {
        oIDSystemDisp(thisPtr, classNoRaw, showRaw);
    }

    if (!g_shuttingDown.load(std::memory_order_acquire) &&
        thisPtr != nullptr &&
        thisPtr == g_hud.idSys &&
        bit != 0 &&
        g_modHidingHud.load(std::memory_order_acquire)) {
        thisPtr->setDispOff(classNo, true);
    }
}

static void __fastcall hkIDSystemClear(IDSystem* thisPtr, void* /*edx*/) {
    if (!g_shuttingDown.load(std::memory_order_acquire) &&
        thisPtr != nullptr &&
        thisPtr == g_hud.idSys) {
        g_gameDispOffMask.store(0, std::memory_order_release);
    }
    if (oIDSystemClear) {
        oIDSystemClear(thisPtr);
    }
}

static void __fastcall hkIDSystemMove(IDSystem* thisPtr, void* /*edx*/) {
    const bool isTargetSys =
        !g_shuttingDown.load(std::memory_order_acquire) &&
        thisPtr != nullptr &&
        thisPtr == g_hud.idSys;

    if (isTargetSys) {
        std::lock_guard<std::mutex> lock(g_hudMutex);
        RestorePreMoveUnitAlphas(g_hud.idSys, g_hud.fadedUnits);
    }
    if (oIDSystemMove) {
        oIDSystemMove(thisPtr);
    }
    if (isTargetSys) {
        StepDynamicHUD();
    }
}

static bool InstallIdSysMoveHook(uintptr_t patIdSysMove) {
    if (!patIdSysMove) {
        LogMsg("[DynamicHUD] IDSystem::move AoB not found; using polling fallback");
        return false;
    }

    MH_STATUS mhInit = MH_Initialize();
    if (mhInit != MH_OK && mhInit != MH_ERROR_ALREADY_INITIALIZED) {
        LogMsg("[DynamicHUD] WARNING: MH_Initialize for IDSystem::move failed (%d); using polling fallback",
               static_cast<int>(mhInit));
        return false;
    }

    void* target = reinterpret_cast<void*>(patIdSysMove);
    MH_STATUS cs = MH_CreateHook(target, reinterpret_cast<void*>(&hkIDSystemMove), reinterpret_cast<void**>(&oIDSystemMove));
    if (cs != MH_OK) {
        LogMsg("[DynamicHUD] WARNING: MH_CreateHook(IDSystem::move) failed (%d); using polling fallback",
               static_cast<int>(cs));
        return false;
    }

    MH_STATUS es = MH_EnableHook(target);
    if (es != MH_OK) {
        LogMsg("[DynamicHUD] WARNING: MH_EnableHook(IDSystem::move) failed (%d); using polling fallback",
               static_cast<int>(es));
        return false;
    }

    g_idSysMoveHookActive.store(true, std::memory_order_release);
    LogMsg("[DynamicHUD] Synchronous MainLoop hook active (IDSystem::move=%p)", target);
    return true;
}

static void InstallIdSysDispHooks(IDSystem* idSys, uintptr_t patIdSysDisp, uintptr_t patIdSysClear) {
    uint8_t initialMask = 0;
    if (IsValidRange(idSys, sizeof(IDSystem))) {
        if (idSys->getDispOff(IDC_LIFE_METER))  initialMask |= 0x01u;
        if (idSys->getDispOff(IDC_BLLT_ICON))   initialMask |= 0x02u;
        if (idSys->getDispOff(IDC_LASER_GAUGE)) initialMask |= 0x04u;
    }
    g_gameDispOffMask.store(initialMask, std::memory_order_release);

    if (!patIdSysDisp && !patIdSysClear) {
        LogMsg("[DynamicHUD] WARNING: IDSystem::disp/clear AoB not found; game hide-state tracking disabled");
        return;
    }

    MH_STATUS mhInit = MH_Initialize();
    if (mhInit != MH_OK && mhInit != MH_ERROR_ALREADY_INITIALIZED) {
        LogMsg("[DynamicHUD] WARNING: MH_Initialize for IDSystem::disp/clear failed (%d)", static_cast<int>(mhInit));
        return;
    }

    if (patIdSysDisp) {
        void* target = reinterpret_cast<void*>(patIdSysDisp);
        MH_STATUS cs = MH_CreateHook(target, reinterpret_cast<void*>(&hkIDSystemDisp), reinterpret_cast<void**>(&oIDSystemDisp));
        if (cs == MH_OK && MH_EnableHook(target) == MH_OK) {
            LogMsg("[DynamicHUD] IDSystem::disp hook active (%p, initialMask=0x%X)", target, static_cast<unsigned>(initialMask));
        } else {
            LogMsg("[DynamicHUD] WARNING: Failed to hook IDSystem::disp (%p, create=%d)", target, static_cast<int>(cs));
        }
    } else {
        LogMsg("[DynamicHUD] WARNING: IDSystem::disp AoB not found");
    }

    if (patIdSysClear) {
        void* target = reinterpret_cast<void*>(patIdSysClear);
        MH_STATUS cs = MH_CreateHook(target, reinterpret_cast<void*>(&hkIDSystemClear), reinterpret_cast<void**>(&oIDSystemClear));
        if (cs == MH_OK && MH_EnableHook(target) == MH_OK) {
            LogMsg("[DynamicHUD] IDSystem::clear hook active (%p)", target);
        } else {
            LogMsg("[DynamicHUD] WARNING: Failed to hook IDSystem::clear (%p, create=%d)", target, static_cast<int>(cs));
        }
    } else {
        LogMsg("[DynamicHUD] WARNING: IDSystem::clear AoB not found");
    }
}

// ============================================================================
// Main Mod Thread
// ============================================================================

static DWORD WINAPI ModThread(LPVOID lpParam) {
    HMODULE hSelf = static_cast<HMODULE>(lpParam);

    char dllPath[MAX_PATH]{};
    GetModuleFileNameA(hSelf, dllPath, MAX_PATH);
    std::string baseDir(dllPath);
    size_t slash = baseDir.find_last_of("\\/");
    if (slash != std::string::npos) baseDir.resize(slash + 1);

    Config cfg = LoadConfig(baseDir + "DynamicHUD.ini");
    if (cfg.enableLog) {
        g_logFile = std::fopen((baseDir + "DynamicHUD.log").c_str(), "w");
    }

    LogMsg("[DynamicHUD] Starting up (no blind sleep; scanning bio4.exe patterns immediately)...");

    // Resolve game pointers using AoB patterns
    uintptr_t patKey       = FindPattern("A1 ? ? ? ? 33 C9 83 E0 ? 83 3D");
    uintptr_t patPG        = FindPattern("A1 ? ? ? ? B9 FF FF FF 7F 21 48 ? A1");
    uintptr_t patPPL       = FindPattern("A1 ? ? ? ? D8 CC D8 C9 D8 CA D9 5D ? D9 45 ?");
    uintptr_t patPAS       = FindPattern("A8 02 74 16 8B 15");
    uintptr_t patCckpt     = FindPattern("FF FE FF FF B9");
    uintptr_t patIdSys     = FindPattern("B9 ? ? ? ? E8 ? ? ? ? 8B ? ? ? ? ? 8B C8 D9");

    if (!patKey || !patPG || !patPPL || !patPAS || !patCckpt || !patIdSys) {
        LogMsg("[DynamicHUD] ERROR: Pattern scan failed! key=%p pG=%p pPL=%p pAS=%p cckpt=%p idSys=%p",
               (void*)patKey, (void*)patPG, (void*)patPPL, (void*)patPAS, (void*)patCckpt, (void*)patIdSys);
        return 0;
    }

    auto* ptrKeyBtnOn = *reinterpret_cast<uint32_t**>(patKey + 1);
    auto** pG_ptr     = *reinterpret_cast<uint8_t***>(patPG + 1);
    auto** pPL_ptr    = *reinterpret_cast<void***>(patPPL + 1);
    auto** pAS_ptr    = *reinterpret_cast<void***>(patPAS + 6);
    auto* cckpt       = *reinterpret_cast<Cockpit**>(patCckpt + 5);
    auto* idSys       = *reinterpret_cast<IDSystem**>(patIdSys + 1);

    uintptr_t patKeyTrg = FindPattern("A1 ? ? ? ? 25 ? ? ? ? 0B C1 74 ? 88 0D");
    uint32_t* ptrKeyBtnTrg = patKeyTrg ? *reinterpret_cast<uint32_t**>(patKeyTrg + 1) : nullptr;

    // Prioritize unique 1-hit EmMgr pattern before 21-hit fallback
    uintptr_t emMgrAddr = 0;
    uintptr_t patEmMgrFb = FindPattern("B9 ? ? ? ? E8 ? ? ? ? 85 C0 74 ? C6 86 17 07 00 00 02");
    if (patEmMgrFb) {
        emMgrAddr = *reinterpret_cast<uintptr_t*>(patEmMgrFb + 1);
    } else {
        uintptr_t patEmMgr = FindPattern("8B 35 ? ? ? ? 0F AF F7 03 35 ? ? ? ? 8B 46 04 25 01 02 00 00");
        if (patEmMgr) {
            emMgrAddr = *reinterpret_cast<uintptr_t*>(patEmMgr + 11) - 4;
        }
    }

    uintptr_t patSubScreen = FindPattern("68 ? ? ? ? E8 ? ? ? ? 68 00 00 00 F0 E8");
    void*     subScreenWk  = patSubScreen ? *reinterpret_cast<void**>(patSubScreen + 1) : nullptr;

    uintptr_t patOptOpen   = FindPattern("A2 ? ? ? ? A2 ? ? ? ? A1 ? ? ? ? 81 48 ? ? ? ? ? E9");
    uint8_t*  optOpenFlag  = patOptOpen ? *reinterpret_cast<uint8_t**>(patOptOpen + 1) : nullptr;

    uintptr_t patMouseKbd  = FindPattern("A1 ? ? ? ? 85 C0 75 49 56 68 14 21 00 00 E8");
    uintptr_t mouseKbdPtr  = patMouseKbd ? *reinterpret_cast<uintptr_t*>(patMouseKbd + 1) : 0;

    uintptr_t patMouseDelta = FindPattern("D9 86 A4 00 00 00 DB 05 ? ? ? ? D9 45");
    int32_t*  mouseDeltaPtr = patMouseDelta ? *reinterpret_cast<int32_t**>(patMouseDelta + 8) : nullptr;

    uintptr_t patMousePos  = FindPattern("83 F8 20 74 0D 85 DB 75 48 83 BD EC FA FF FF 10 75 3F D9 05");
    float*    fMousePosPtr = patMousePos ? *reinterpret_cast<float**>(patMousePos + 20) : nullptr;

    uintptr_t patPadStick  = FindPattern("8B 0D ? ? ? ? 8B 15 ? ? ? ? 89 0D ? ? ? ? 0F B6 0D");
    int32_t*  padStickPtr  = patPadStick ? *reinterpret_cast<int32_t**>(patPadStick + 14) : nullptr;

    uintptr_t patPadRead   = FindPattern("55 8B EC 81 EC 7C 05 00 00 A1 ? ? ? ? 33 C5");

    uintptr_t patIdSysMove  = FindPattern("55 8B EC 83 EC 18 A1 ? ? ? ? 33 C5 89 45 FC A1 ? ? ? ? F6 80 70 01 00 00 40 57 8B F9");
    uintptr_t patIdSysDisp  = FindPattern("55 8B EC 0F B6 45 0C 83 E8 00 74 24 48 75 3C 0F B6 45 08 8B D0 C1 EA 05 8D 54 91 2C");
    uintptr_t patIdSysClear = FindPattern("53 56 8B F1 33 DB 89 5E 04 39 1E 7E 29 57 33 FF");

    int d3dSource = 0;
    void* gpD3DDevice = ResolveD3DDevicePtr(d3dSource);

    LogMsg("[DynamicHUD] Patterns resolved: pG_ptr=%p pPL_ptr=%p pAS_ptr=%p cckpt=%p idSys=%p emMgr=%p key=%p keyTrg=%p subScrn=%p optOpen=%p mgrPtr=%p mDelta=%p mPos=%p pStick=%p padRead=%p gpD3DDevice=%p (src=%d)",
           pG_ptr, pPL_ptr, pAS_ptr, cckpt, idSys,
           reinterpret_cast<void*>(emMgrAddr), ptrKeyBtnOn, ptrKeyBtnTrg,
           subScreenWk, optOpenFlag, reinterpret_cast<void*>(mouseKbdPtr),
           mouseDeltaPtr, fMousePosPtr, padStickPtr, reinterpret_cast<void*>(patPadRead),
           gpD3DDevice, d3dSource);

    OverlaySettings initSettings{};
    initSettings.bEnabled          = cfg.enabled;
    initSettings.bAlwaysOnCritical = cfg.alwaysOnCritical;
    initSettings.bShowOnEnemyAggro = cfg.showOnEnemyAggro;
    initSettings.hideDelaySec      = cfg.hideDelaySec;
    initSettings.fadeInSec         = cfg.fadeInSec;
    initSettings.fadeOutSec        = cfg.fadeOutSec;
    initSettings = Overlay::SanitizeSettings(initSettings);

    {
        std::lock_guard<std::mutex> lock(g_hudMutex);
        g_hud.pG_ptr          = pG_ptr;
        g_hud.pPL_ptr         = pPL_ptr;
        g_hud.pAS_ptr         = pAS_ptr;
        g_hud.cckpt           = cckpt;
        g_hud.idSys           = idSys;
        g_hud.emMgrAddr       = emMgrAddr;
        g_hud.ptrKeyBtnOn     = ptrKeyBtnOn;
        g_hud.ptrKeyBtnTrg    = ptrKeyBtnTrg;
        g_hud.prevModEnabled  = initSettings.bEnabled;
        g_hud.prevLiveCfg     = initSettings;
        g_hud.lastTriggerTick = GetTickCount64();
        QueryPerformanceFrequency(&g_hud.qpcFreq);
    }

    OverlayBindings bindings{};
    bindings.hSelf             = hSelf;
    bindings.gpD3DDeviceAddr   = gpD3DDevice;
    bindings.pG_ptr            = pG_ptr;
    bindings.pPL_ptr           = reinterpret_cast<uint8_t**>(pPL_ptr);
    bindings.subScreenWkAddr   = subScreenWk;
    bindings.optionOpenFlagPtr = optOpenFlag;
    bindings.ptrKeyBtnOn        = ptrKeyBtnOn;
    bindings.ptrKeyBtnTrg       = ptrKeyBtnTrg;
    bindings.mouseKbdMgrPtrAddr = mouseKbdPtr;
    bindings.mouseDeltaPtr      = mouseDeltaPtr;
    bindings.fMousePosPtr       = fMousePosPtr;
    bindings.padStickPtr        = padStickPtr;
    bindings.padReadAddr        = patPadRead;
    bindings.initialSettings    = initSettings;

    Overlay::Init(baseDir + "DynamicHUD.ini", cfg.toggleVk, bindings);
    InstallIdSysDispHooks(idSys, patIdSysDisp, patIdSysClear);
    InstallIdSysMoveHook(patIdSysMove);

    ULONGLONG lastHookPollTick = 0;
    while (!g_shuttingDown.load(std::memory_order_acquire)) {
        const ULONGLONG now = GetTickCount64();
        if ((now - lastHookPollTick) >= 100) {
            Overlay::PollDeferredHooks();
            lastHookPollTick = now;
        }

        if (g_idSysMoveHookActive.load(std::memory_order_acquire)) {
            Sleep(100);
        } else {
            bool fastFade = false;
            {
                std::lock_guard<std::mutex> lock(g_hudMutex);
                fastFade = (g_hud.fadeAlpha > 0.001f && g_hud.fadeAlpha < 0.999f);
            }
            Sleep(fastFade ? 1 : 4);
            StepDynamicHUD();
        }
    }

    return 0;
}

BOOL APIENTRY DllMain(HMODULE hModule, DWORD ul_reason_for_call, LPVOID lpReserved) {
    if (ul_reason_for_call == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(hModule);
        g_modThread = CreateThread(nullptr, 0, ModThread, hModule, 0, nullptr);
    } else if (ul_reason_for_call == DLL_PROCESS_DETACH) {
        g_shuttingDown.store(true, std::memory_order_release);
        const bool processTerminating = (lpReserved != nullptr);
        Overlay::Shutdown(processTerminating);

        if (!processTerminating && g_modThread != nullptr) {
            WaitForSingleObject(g_modThread, 1000);
        }
        if (g_modThread != nullptr) {
            CloseHandle(g_modThread);
            g_modThread = nullptr;
        }
        CloseLog();
    }
    return TRUE;
}
