#include "overlay.h"

#include <MinHook.h>
#include <imgui.h>
#include <imgui_impl_dx9.h>
#include <imgui_impl_win32.h>
#include <d3d9.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <mutex>

#ifdef _MSC_VER
#include <intrin.h>
#define GET_RETURN_ADDRESS() _ReturnAddress()
#else
#define GET_RETURN_ADDRESS() __builtin_return_address(0)
#endif

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

namespace {

using EndSceneFn      = HRESULT(WINAPI*)(IDirect3DDevice9*);
using ResetFn         = HRESULT(WINAPI*)(IDirect3DDevice9*, D3DPRESENT_PARAMETERS*);
using DIDevAcquireFn  = HRESULT(WINAPI*)(void*);
using DIDevUnacquireFn= HRESULT(WINAPI*)(void*);
using DIDevGetStateFn = HRESULT(WINAPI*)(void*, DWORD, LPVOID);
using DIDevGetDataFn  = HRESULT(WINAPI*)(void*, DWORD, void*, LPDWORD, DWORD);
using DIDevSetCoopFn  = HRESULT(WINAPI*)(void*, HWND, DWORD);
using XInputGetStateFn= DWORD(WINAPI*)(DWORD, void*);
using PadReadFn       = void(__cdecl*)();

struct RawXInputState {
    DWORD    dwPacketNumber;
    uint16_t wButtons;
    uint8_t  bLeftTrigger;
    uint8_t  bRightTrigger;
    int16_t  sThumbLX;
    int16_t  sThumbLY;
    int16_t  sThumbRX;
    int16_t  sThumbRY;
};
static_assert(sizeof(RawXInputState) == 16, "RawXInputState layout mismatch");

constexpr uintptr_t kGlobalRno0Offset        = 0x20;
constexpr uintptr_t kGlobalSys0Offset        = 0x54;
constexpr uintptr_t kGlobalStop0Offset       = 0x170;
constexpr uintptr_t kGlobalHpCurOffset       = 0x4FB4;
constexpr uintptr_t kGlobalSubHpCurOffset    = 0x4FB8;
constexpr uintptr_t kGlobalSubHpMaxOffset    = 0x4FBA;
constexpr uintptr_t kGlobalStatus0Offset     = 0x501C;
constexpr uintptr_t kGlobalStatus2Offset     = 0x5024;
constexpr uintptr_t kGlobalStatus3Offset     = 0x5028;

constexpr uintptr_t kSubScreenOpenFlagOffset = 0x2C;
constexpr uintptr_t kMgrMouseWrapperOffset   = 0x00;
constexpr uintptr_t kMgrKbdWrapperOffset     = 0x04;
constexpr uintptr_t kDiMouseDevOffset        = 0x60;
constexpr uintptr_t kDiMouseBtnBlockOffset   = 0x18;
constexpr size_t    kDiMouseBtnBlockSize     = 0x48; // +0x18..+0x5F (before pMouseDev at +0x60)
constexpr uintptr_t kDiMouseRawStateOffset   = 0x64;
constexpr size_t    kDiMouseRawStateSize     = 20;   // sizeof(DIMOUSESTATE2) before flags at +0x78
constexpr uintptr_t kDiKbdDevOffset          = 0x00;

constexpr size_t    kDiVtableAcquireIdx      = 7;
constexpr size_t    kDiVtableUnacquireIdx    = 8;
constexpr size_t    kDiVtableGetStateIdx     = 9;
constexpr size_t    kDiVtableGetDataIdx      = 10;
constexpr size_t    kDiVtableSetCoopIdx      = 13;

constexpr DWORD     kDisclExclusive          = 0x00000001u;
constexpr DWORD     kDisclNonExclusive       = 0x00000002u;
constexpr DWORD     kDisclForeground         = 0x00000004u;
constexpr HRESULT   kDiOk                    = 0;
constexpr ULONGLONG kCloseInputGraceMs       = 70;

// System / Status bitmasks where RE4's native world-pause flags must NOT be applied.
// Matches normal RE4 UHD 16:9 gameplay where SYS_ROOMJUMP (0x01000000) and STA_CINESCO (0x01000000) stay set.
constexpr uint32_t kSysTransMask     = 0x062C8300u; // SYS_SOFT_RESET|SYS_DATA_READ|SYS_DOORDEMO|SYS_CONTINUE|SYS_SET_BLACK|SYS_SSCRN_EXEC|SYS_CARD_ACCESS|SYS_LOAD_GAME
constexpr uint32_t kSta0NonPauseMask = 0x14141000u; // STA_MOVIE_ON|STA_MOVIE2_ON|STA_DIEDEMO|STA_SUB_SCRN|STA_EVENT
constexpr uint32_t kSta2NonPauseMask = 0x040C8800u; // STA_SSCRN_REQUEST|STA_EVENT_SYSYTEM|STA_INTO_SHOP|STA_TITLE|STA_TERMINAL
constexpr uint32_t kSta3NonPauseMask = 0x00002800u; // STA_NOW_LOADING|STA_TYPEWRITER

// RE4's native pause screen flags + SPF_CAMERA (0x40000000) so camera & mouse turn stay frozen too,
// while keeping SPF_DATAREAD_AT (0x80) and SPF_ID_SYSTEM (0x40) clear so the HUD / overlay keep rendering.
// re4_tweaks sets 0xBFFFFF3Fu (SPF_CAMERA clear), which lets us detect co-owned external pauses cleanly.
constexpr uint32_t kGameplayPauseStopMask = 0xFFFFFF3Fu;
constexpr uint32_t kRe4TweaksPauseMask    = 0xBFFFFF3Fu;

std::atomic<bool>      g_shuttingDown{false};
std::atomic<bool>      g_mhInitialized{false};
std::atomic<bool>      g_d3dHooksInstalled{false};
std::atomic<bool>      g_xinputHookInstalled{false};
std::atomic<bool>      g_padReadHookInstalled{false};
std::atomic<bool>      g_imguiInitialized{false};
std::atomic<bool>      g_menuOpen{false};
std::atomic<bool>      g_pauseActive{false};
std::atomic<uint32_t>  g_appliedStopBits{0};
std::atomic<ULONGLONG> g_menuClosedTick{0};
std::atomic<int>       g_discardMouseDiReads{0};
std::atomic<int>       g_discardPadFrames{0};

std::mutex      g_settingsMutex;
OverlaySettings g_settings{};
OverlayBindings g_bindings{};
std::string     g_iniPath;
int             g_toggleVk = VK_F9;

uintptr_t       g_selfBase = 0;
uintptr_t       g_selfEnd  = 0;

IDirect3DDevice9** g_gpD3DDevice   = nullptr;
IDirect3DDevice9*  g_hookedDevice  = nullptr;
IDirect3DDevice9*  g_dx9BoundDevice = nullptr;
HWND               g_hWnd          = nullptr;
WNDPROC            g_oWndProc      = nullptr;
ImGuiContext*      g_imguiCtx      = nullptr;
float              g_appliedDpiScale = 0.0f;

EndSceneFn         oEndScene         = nullptr;
ResetFn            oReset            = nullptr;
XInputGetStateFn   oXInputGetState   = nullptr;
PadReadFn          oPadRead          = nullptr;

std::atomic<uint8_t*> g_diMouseWrapper{nullptr};
std::atomic<void*>    g_diMouseDev{nullptr};
std::atomic<void*>    g_diKbdDev{nullptr};
std::atomic<HWND>     g_savedMouseCoopHwnd{nullptr};
std::atomic<DWORD>    g_savedMouseCoopFlags{kDisclExclusive | kDisclForeground};

void*           g_diAcquireTargets[2] = {nullptr, nullptr};
DIDevAcquireFn  oDIAcquire[2]         = {nullptr, nullptr};
void*           g_diGetStateTargets[2]= {nullptr, nullptr};
DIDevGetStateFn oDIDevGetState[2]     = {nullptr, nullptr};
void*           g_diGetDataTargets[2] = {nullptr, nullptr};
DIDevGetDataFn  oDIDevGetData[2]      = {nullptr, nullptr};
void*           g_diSetCoopTargets[2] = {nullptr, nullptr};
DIDevSetCoopFn  oDISetCoop[2]         = {nullptr, nullptr};

DIDevAcquireFn  g_mouseAcquireOrig    = nullptr;
DIDevGetStateFn g_mouseGetStateOrig   = nullptr;
DIDevGetDataFn  g_mouseGetDataOrig    = nullptr;
DIDevSetCoopFn  g_mouseSetCoopOrig    = nullptr;
DIDevGetDataFn  g_kbdGetDataOrig      = nullptr;

struct PauseCoordState {
    bool     active            = false;
    bool     externalOwnsPause = false;
    uint32_t baseGameFlags     = 0;
};

bool            g_prevToggleDown     = false;
bool            g_prevMouseDown[3]   = {false, false, false};
std::mutex      g_pauseMutex;
PauseCoordState g_pauseCoord{};
int             g_showCursorAdded    = 0;
RECT            g_savedClipRect{};
bool            g_hasSavedClipRect   = false;

ULONGLONG       g_saveNoticeUntilTick = 0;
ULONGLONG       g_lastSaveAttemptTick = 0;
bool            g_hasSavedOnce        = false;
OverlaySettings g_lastSavedSettings{};
int             g_saveStatus          = 0; // 0 = none, 1 = ok, -1 = error
DWORD           g_lastSaveError       = 0;

bool CheckMemoryRange(const void* ptr, size_t size, DWORD allowedProtectMask) {
    if (!ptr || size == 0 || reinterpret_cast<uintptr_t>(ptr) < 0x10000) return false;

    uintptr_t cur = reinterpret_cast<uintptr_t>(ptr);
    uintptr_t end = cur + size;
    if (end < cur) return false;

    while (cur < end) {
        MEMORY_BASIC_INFORMATION mbi{};
        if (VirtualQuery(reinterpret_cast<const void*>(cur), &mbi, sizeof(mbi)) == 0) return false;
        if (mbi.State != MEM_COMMIT) return false;
        if (mbi.Protect & (PAGE_NOACCESS | PAGE_GUARD)) return false;
        if ((mbi.Protect & allowedProtectMask) == 0) return false;

        uintptr_t regionEnd = reinterpret_cast<uintptr_t>(mbi.BaseAddress) + mbi.RegionSize;
        if (regionEnd <= cur) return false;
        cur = regionEnd;
    }
    return true;
}

bool IsReadablePtr(const void* ptr, size_t size = 4) {
    constexpr DWORD kReadMask =
        PAGE_READONLY | PAGE_READWRITE | PAGE_WRITECOPY |
        PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY;
    return CheckMemoryRange(ptr, size, kReadMask);
}

bool IsWritablePtr(void* ptr, size_t size = 4) {
    constexpr DWORD kWriteMask =
        PAGE_READWRITE | PAGE_WRITECOPY |
        PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY;
    return CheckMemoryRange(ptr, size, kWriteMask);
}

void ComputeSelfModuleBounds(HMODULE hSelf) {
    if (!hSelf) return;
    auto* base = reinterpret_cast<const uint8_t*>(hSelf);
    if (!IsReadablePtr(base, sizeof(IMAGE_DOS_HEADER))) return;

    auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
    if (dos->e_magic != IMAGE_DOS_SIGNATURE) return;

    const uint8_t* ntPtr = base + dos->e_lfanew;
    if (!IsReadablePtr(ntPtr, sizeof(IMAGE_NT_HEADERS))) return;

    auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS*>(ntPtr);
    if (nt->Signature != IMAGE_NT_SIGNATURE) return;

    g_selfBase = reinterpret_cast<uintptr_t>(base);
    g_selfEnd  = g_selfBase + nt->OptionalHeader.SizeOfImage;
}

bool IsCallerInsideSelf(const void* returnAddr) {
    if (g_selfBase == 0 || g_selfEnd <= g_selfBase) return false;
    uintptr_t addr = reinterpret_cast<uintptr_t>(returnAddr);
    return (addr >= g_selfBase && addr < g_selfEnd);
}

bool IsInCloseGracePeriod() {
    ULONGLONG closedTick = g_menuClosedTick.load(std::memory_order_acquire);
    if (closedTick == 0) return false;
    return (GetTickCount64() - closedTick) < kCloseInputGraceMs;
}

bool IsButtonOrKeyBlocked() {
    return g_menuOpen.load(std::memory_order_acquire) || IsInCloseGracePeriod();
}

void TryInstallDirectInputHooks();

void FormatIniFloat(char* out, size_t outSize, float val) {
    std::snprintf(out, outSize, "%.2f", static_cast<double>(val));
    for (size_t i = 0; i < outSize && out[i] != '\0'; ++i) {
        if (out[i] == ',') out[i] = '.';
    }
}

bool SettingsNearEqual(const OverlaySettings& a, const OverlaySettings& b) {
    return a.bEnabled == b.bEnabled &&
           a.bAlwaysOnCritical == b.bAlwaysOnCritical &&
           a.bShowOnEnemyAggro == b.bShowOnEnemyAggro &&
           std::fabs(a.hideDelaySec - b.hideDelaySec) < 0.0005f &&
           std::fabs(a.fadeInSec - b.fadeInSec) < 0.0005f &&
           std::fabs(a.fadeOutSec - b.fadeOutSec) < 0.0005f;
}

void SaveOverlaySettings(const OverlaySettings& rawSettings) {
    if (g_iniPath.empty()) {
        g_saveStatus = -1;
        g_lastSaveError = ERROR_INVALID_NAME;
        g_saveNoticeUntilTick = GetTickCount64() + 4000;
        return;
    }

    const ULONGLONG now = GetTickCount64();
    const OverlaySettings s = Overlay::SanitizeSettings(rawSettings);
    {
        std::lock_guard<std::mutex> lock(g_settingsMutex);
        g_settings = s;
    }

    const bool iniExists = (GetFileAttributesA(g_iniPath.c_str()) != INVALID_FILE_ATTRIBUTES);
    if ((now - g_lastSaveAttemptTick) < 300 ||
        (g_hasSavedOnce && SettingsNearEqual(s, g_lastSavedSettings) && iniExists)) {
        g_saveStatus = 1;
        g_saveNoticeUntilTick = now + 2500;
        return;
    }
    g_lastSaveAttemptTick = now;

    char delayBuf[32]{};
    char fadeInBuf[32]{};
    char fadeOutBuf[32]{};
    FormatIniFloat(delayBuf, sizeof(delayBuf), s.hideDelaySec);
    FormatIniFloat(fadeInBuf, sizeof(fadeInBuf), s.fadeInSec);
    FormatIniFloat(fadeOutBuf, sizeof(fadeOutBuf), s.fadeOutSec);

    SetLastError(0);
    BOOL ok = TRUE;
    ok = ok && WritePrivateProfileStringA("DynamicHUD", "EnableDynamicHUD", s.bEnabled ? "1" : "0", g_iniPath.c_str());
    ok = ok && WritePrivateProfileStringA("DynamicHUD", "AlwaysOnCritical", s.bAlwaysOnCritical ? "1" : "0", g_iniPath.c_str());
    ok = ok && WritePrivateProfileStringA("DynamicHUD", "ShowOnEnemyAggro", s.bShowOnEnemyAggro ? "1" : "0", g_iniPath.c_str());
    ok = ok && WritePrivateProfileStringA("DynamicHUD", "HideDelaySeconds", delayBuf, g_iniPath.c_str());
    ok = ok && WritePrivateProfileStringA("DynamicHUD", "FadeInSeconds", fadeInBuf, g_iniPath.c_str());
    ok = ok && WritePrivateProfileStringA("DynamicHUD", "FadeOutSeconds", fadeOutBuf, g_iniPath.c_str());

    if (!ok) {
        DWORD err = GetLastError();
        if (err == 0) err = ERROR_WRITE_FAULT;
        g_saveStatus = -1;
        g_lastSaveError = err;
        g_saveNoticeUntilTick = now + 4000;
        LogMsg("[DynamicHUD] ERROR: Failed to save DynamicHUD.ini (err=%lu)", static_cast<unsigned long>(err));
        return;
    }

    // Flush the Win32 INI cache so updates hit disk cleanly
    WritePrivateProfileStringA(nullptr, nullptr, nullptr, g_iniPath.c_str());

    g_saveStatus = 1;
    g_lastSaveError = 0;
    g_hasSavedOnce = true;
    g_lastSavedSettings = s;
    g_saveNoticeUntilTick = now + 2500;
    LogMsg("[DynamicHUD] Settings saved from overlay (enabled=%d, crit=%d, aggro=%d, delay=%.2f, fadeIn=%.2f, fadeOut=%.2f)",
           s.bEnabled ? 1 : 0,
           s.bAlwaysOnCritical ? 1 : 0,
           s.bShowOnEnemyAggro ? 1 : 0,
           s.hideDelaySec,
           s.fadeInSec,
           s.fadeOutSec);
}

void ClearGameButtonBuffers() {
    if (IsWritablePtr(g_bindings.ptrKeyBtnOn, sizeof(uint64_t))) {
        *reinterpret_cast<volatile uint64_t*>(g_bindings.ptrKeyBtnOn) = 0;
    }
    if (IsWritablePtr(g_bindings.ptrKeyBtnTrg, sizeof(uint64_t))) {
        *reinterpret_cast<volatile uint64_t*>(g_bindings.ptrKeyBtnTrg) = 0;
    }
}

void ZeroResidualMouseAndInputState(bool clearMouseAccumulators) {
    ClearGameButtonBuffers();
    if (!clearMouseAccumulators) return;

    if (IsWritablePtr(g_bindings.mouseDeltaPtr, 2 * sizeof(int32_t))) {
        g_bindings.mouseDeltaPtr[0] = 0;
        g_bindings.mouseDeltaPtr[1] = 0;
    }
    if (IsWritablePtr(g_bindings.padStickPtr, 2 * sizeof(int32_t))) {
        g_bindings.padStickPtr[0] = 0;
        g_bindings.padStickPtr[1] = 0;
    }
    if (IsWritablePtr(g_bindings.fMousePosPtr, 2 * sizeof(float))) {
        g_bindings.fMousePosPtr[0] = 0.0f;
        g_bindings.fMousePosPtr[1] = 0.0f;
    }

    uint8_t* mw = g_diMouseWrapper.load(std::memory_order_acquire);
    if (IsWritablePtr(mw, kDiMouseRawStateOffset + kDiMouseRawStateSize)) {
        auto* rel = reinterpret_cast<float*>(mw);
        rel[0] = 0.0f;
        rel[1] = 0.0f;
        rel[2] = 0.0f;
        std::memset(mw + kDiMouseBtnBlockOffset, 0, kDiMouseBtnBlockSize);
        std::memset(mw + kDiMouseRawStateOffset, 0, kDiMouseRawStateSize);
    }
}

void CallDiUnacquire(void* pDev) {
    if (!IsReadablePtr(pDev, sizeof(void*))) return;
    void** vtable = *reinterpret_cast<void***>(pDev);
    if (!IsReadablePtr(vtable, (kDiVtableUnacquireIdx + 1) * sizeof(void*))) return;
    auto fnUnacquire = reinterpret_cast<DIDevUnacquireFn>(vtable[kDiVtableUnacquireIdx]);
    if (fnUnacquire) {
        fnUnacquire(pDev);
    }
}

void ReleaseMouseForOverlay() {
    g_hasSavedClipRect = false;
    RECT clip{};
    if (GetClipCursor(&clip)) {
        const int vW = GetSystemMetrics(SM_CXVIRTUALSCREEN);
        const int vH = GetSystemMetrics(SM_CYVIRTUALSCREEN);
        if (clip.right > clip.left && clip.bottom > clip.top &&
            ((clip.right - clip.left) < vW || (clip.bottom - clip.top) < vH)) {
            g_savedClipRect    = clip;
            g_hasSavedClipRect = true;
        }
    }
    ClipCursor(nullptr);

    void* mouseDev = g_diMouseDev.load(std::memory_order_acquire);
    HWND  targetWnd = (g_hWnd && IsWindow(g_hWnd)) ? g_hWnd : g_savedMouseCoopHwnd.load(std::memory_order_acquire);
    if (mouseDev) {
        CallDiUnacquire(mouseDev);
        if (g_mouseSetCoopOrig && targetWnd) {
            const DWORD baseFlags = g_savedMouseCoopFlags.load(std::memory_order_acquire);
            const DWORD overlayFlags = (baseFlags & ~kDisclExclusive) | kDisclNonExclusive | kDisclForeground;
            g_mouseSetCoopOrig(mouseDev, targetWnd, overlayFlags);
        }
    }

    // Center the OS cursor inside the game window so the software pointer appears cleanly on open
    if (g_hWnd && IsWindow(g_hWnd)) {
        RECT rc{};
        if (GetClientRect(g_hWnd, &rc) && rc.right > rc.left && rc.bottom > rc.top) {
            POINT pt{(rc.right - rc.left) / 2, (rc.bottom - rc.top) / 2};
            if (ClientToScreen(g_hWnd, &pt)) {
                SetCursorPos(pt.x, pt.y);
            }
        }
    }

    while (g_showCursorAdded < 16) {
        int count = ShowCursor(TRUE);
        ++g_showCursorAdded;
        if (count >= 0) break;
    }
}

void RestoreMouseAfterOverlay() {
    while (g_showCursorAdded > 0) {
        ShowCursor(FALSE);
        --g_showCursorAdded;
    }

    if (g_hasSavedClipRect) {
        ClipCursor(&g_savedClipRect);
        g_hasSavedClipRect = false;
    }

    const bool isForeground = (g_hWnd && IsWindow(g_hWnd) && GetForegroundWindow() == g_hWnd);
    void* mouseDev = g_diMouseDev.load(std::memory_order_acquire);
    if (mouseDev && isForeground) {
        CallDiUnacquire(mouseDev);
        HWND coopWnd = g_hWnd ? g_hWnd : g_savedMouseCoopHwnd.load(std::memory_order_acquire);
        if (g_mouseSetCoopOrig && coopWnd) {
            g_mouseSetCoopOrig(mouseDev, coopWnd, g_savedMouseCoopFlags.load(std::memory_order_acquire));
        }
        if (g_mouseAcquireOrig) {
            g_mouseAcquireOrig(mouseDev);
        }
        if (g_mouseGetStateOrig) {
            uint8_t dummyState[kDiMouseRawStateSize]{};
            g_mouseGetStateOrig(mouseDev, static_cast<DWORD>(sizeof(dummyState)), dummyState);
        }
        if (g_mouseGetDataOrig) {
            DWORD flushCount = INFINITE;
            g_mouseGetDataOrig(mouseDev, 20, nullptr, &flushCount, 0);
        }
    }

    void* kbdDev = g_diKbdDev.load(std::memory_order_acquire);
    if (kbdDev && isForeground && g_kbdGetDataOrig) {
        DWORD flushCount = INFINITE;
        g_kbdGetDataOrig(kbdDev, 20, nullptr, &flushCount, 0);
    }
}

uint8_t* GetValidGlobalPtr() {
    if (!IsReadablePtr(g_bindings.pG_ptr, sizeof(uint8_t*))) return nullptr;
    uint8_t* pG = *g_bindings.pG_ptr;
    if (!IsWritablePtr(pG, kGlobalStatus3Offset + sizeof(uint32_t))) return nullptr;
    return pG;
}

bool IsSafeGameplayPauseActive(const uint8_t* pG) {
    if (!pG) return false;

    const uint8_t  rno0     = *reinterpret_cast<const uint8_t*>(pG + kGlobalRno0Offset);
    const uint32_t sys0     = *reinterpret_cast<const uint32_t*>(pG + kGlobalSys0Offset);
    const int16_t  curHp    = *reinterpret_cast<const int16_t*>(pG + kGlobalHpCurOffset);
    const int16_t  subHpCur = *reinterpret_cast<const int16_t*>(pG + kGlobalSubHpCurOffset);
    const int16_t  subHpMax = *reinterpret_cast<const int16_t*>(pG + kGlobalSubHpMaxOffset);
    const uint32_t sta0     = *reinterpret_cast<const uint32_t*>(pG + kGlobalStatus0Offset);
    const uint32_t sta2     = *reinterpret_cast<const uint32_t*>(pG + kGlobalStatus2Offset);
    const uint32_t sta3     = *reinterpret_cast<const uint32_t*>(pG + kGlobalStatus3Offset);

    if (rno0 != 3 || curHp <= 0) return false;
    if (subHpMax > 0 && subHpCur <= 0) return false;

    if ((sys0 & kSysTransMask) != 0) return false;
    if ((sta0 & kSta0NonPauseMask) != 0) return false;
    if ((sta2 & kSta2NonPauseMask) != 0) return false;
    if ((sta3 & kSta3NonPauseMask) != 0) return false;

    if (g_bindings.pPL_ptr) {
        if (!IsReadablePtr(g_bindings.pPL_ptr, sizeof(uint8_t*))) return false;
        uint8_t* pPL = *g_bindings.pPL_ptr;
        if (!IsReadablePtr(pPL, 0x100)) return false;
    }

    if (g_bindings.subScreenWkAddr) {
        const auto* openFlagPtr = reinterpret_cast<const uint32_t*>(
            reinterpret_cast<const uint8_t*>(g_bindings.subScreenWkAddr) + kSubScreenOpenFlagOffset);
        if (IsReadablePtr(openFlagPtr, sizeof(uint32_t)) && *openFlagPtr != 0) {
            return false;
        }
    }

    if (g_bindings.optionOpenFlagPtr && IsReadablePtr(g_bindings.optionOpenFlagPtr, sizeof(uint8_t))) {
        if (*g_bindings.optionOpenFlagPtr != 0) {
            return false;
        }
    }

    return true;
}

void ReconcileStopFlags(bool menuOpen) {
    std::lock_guard<std::mutex> lock(g_pauseMutex);
    uint8_t* pG = GetValidGlobalPtr();
    if (!pG) {
        if (!menuOpen) {
            g_appliedStopBits.store(0, std::memory_order_release);
            g_pauseCoord = {};
        }
        g_pauseActive.store(false, std::memory_order_release);
        return;
    }

    auto* pStopFlags = reinterpret_cast<uint32_t*>(pG + kGlobalStop0Offset);
    const uint32_t cur = *pStopFlags;
    const bool safeGameplayPause = menuOpen && IsSafeGameplayPauseActive(pG);

    if (safeGameplayPause) {
        if (!g_pauseCoord.active) {
            g_pauseCoord.active = true;
            if ((cur & kGameplayPauseStopMask) == kRe4TweaksPauseMask) {
                // External mod (e.g. re4_tweaks F1) already owns the pause flags; preserve its 0xBFFFFF3F signature.
                g_pauseCoord.externalOwnsPause = true;
                g_pauseCoord.baseGameFlags     = cur & ~kGameplayPauseStopMask;
                g_appliedStopBits.store(kRe4TweaksPauseMask & ~g_pauseCoord.baseGameFlags,
                                        std::memory_order_release);
            } else {
                g_pauseCoord.externalOwnsPause = false;
                g_pauseCoord.baseGameFlags     = cur;
                const uint32_t newApplied      = kGameplayPauseStopMask & ~cur;
                g_appliedStopBits.store(newApplied, std::memory_order_release);
                *pStopFlags = cur | kGameplayPauseStopMask;
            }
        } else if (!g_pauseCoord.externalOwnsPause) {
            if ((cur & kGameplayPauseStopMask) == kRe4TweaksPauseMask) {
                // An external mod just paused over us (backing up our 0xFFFFFF3F); yield ownership and track its 0xBFFFFF3F.
                g_pauseCoord.externalOwnsPause = true;
            } else if ((cur & kGameplayPauseStopMask) != kGameplayPauseStopMask) {
                const uint32_t newApplied = kGameplayPauseStopMask & ~g_pauseCoord.baseGameFlags;
                g_appliedStopBits.store(newApplied, std::memory_order_release);
                *pStopFlags = cur | kGameplayPauseStopMask;
            }
        } else {
            // External mod held pause while F9 stayed open; reclaim pause if the external mod closed first.
            if ((cur & kGameplayPauseStopMask) != kRe4TweaksPauseMask) {
                g_pauseCoord.externalOwnsPause = false;
                const uint32_t newApplied = kGameplayPauseStopMask & ~g_pauseCoord.baseGameFlags;
                g_appliedStopBits.store(newApplied, std::memory_order_release);
                *pStopFlags = g_pauseCoord.baseGameFlags | kGameplayPauseStopMask;
            }
        }
        g_pauseActive.store(true, std::memory_order_release);
        return;
    }

    if (g_pauseCoord.active) {
        if (g_pauseCoord.externalOwnsPause) {
            g_appliedStopBits.store(0, std::memory_order_release);
            g_pauseActive.store(false, std::memory_order_release);

            if ((cur & kGameplayPauseStopMask) == kRe4TweaksPauseMask) {
                // Keep paused while re4_tweaks (or similar) remains open; defer cleanup until it closes.
                return;
            }

            // External mod closed and may have restored our stale 0xFFFFFF3F snapshot; revert to baseGameFlags.
            if ((cur & kGameplayPauseStopMask) == kGameplayPauseStopMask) {
                *pStopFlags = (cur & ~kGameplayPauseStopMask) |
                              (g_pauseCoord.baseGameFlags & kGameplayPauseStopMask);
            }
            g_pauseCoord = {};
        } else {
            const uint32_t applied = g_appliedStopBits.load(std::memory_order_relaxed);
            *pStopFlags = (cur & ~applied) | (g_pauseCoord.baseGameFlags & applied);
            g_appliedStopBits.store(0, std::memory_order_release);
            g_pauseCoord = {};
            g_pauseActive.store(false, std::memory_order_release);
        }
    } else {
        g_pauseActive.store(false, std::memory_order_release);
    }
}

void ApplyMenuToggled(bool nowOpen) {
    if (nowOpen) {
        TryInstallDirectInputHooks();
        g_discardMouseDiReads.store(0, std::memory_order_release);
        g_discardPadFrames.store(0, std::memory_order_release);
        g_menuOpen.store(true, std::memory_order_release);
        ReconcileStopFlags(true);
        ReleaseMouseForOverlay();
        ZeroResidualMouseAndInputState(true);

        if (g_imguiCtx) {
            ImGui::SetCurrentContext(g_imguiCtx);
            ImGuiIO& io = ImGui::GetIO();
            io.MouseDrawCursor = true;
            if (io.DisplaySize.x > 0.0f && io.DisplaySize.y > 0.0f) {
                io.AddMousePosEvent(io.DisplaySize.x * 0.5f, io.DisplaySize.y * 0.5f);
            }
        }
    } else {
        g_menuClosedTick.store(GetTickCount64(), std::memory_order_release);
        g_discardMouseDiReads.store(4, std::memory_order_release);
        g_discardPadFrames.store(4, std::memory_order_release);
        g_menuOpen.store(false, std::memory_order_release);
        ReconcileStopFlags(false);

        if (g_imguiCtx) {
            ImGui::SetCurrentContext(g_imguiCtx);
            ImGuiIO& io = ImGui::GetIO();
            io.MouseDrawCursor = false;
            for (int i = 0; i < 3; ++i) {
                if (g_prevMouseDown[i]) {
                    io.AddMouseButtonEvent(i, false);
                    g_prevMouseDown[i] = false;
                }
            }
            io.ClearInputKeys();
        }

        RestoreMouseAfterOverlay();
        ZeroResidualMouseAndInputState(true);
    }

    LogMsg("[DynamicHUD] Overlay menu %s (nativePause=%d, diMouse=%p, diKbd=%p)",
           nowOpen ? "OPENED" : "CLOSED",
           g_pauseActive.load(std::memory_order_acquire) ? 1 : 0,
           g_diMouseDev.load(std::memory_order_acquire),
           g_diKbdDev.load(std::memory_order_acquire));
}

void ApplyOverlayStyle(float dpiScale) {
    ImGuiStyle& style = ImGui::GetStyle();
    style = ImGuiStyle{};
    ImGui::StyleColorsDark(&style);

    style.WindowRounding    = 6.0f;
    style.FrameRounding     = 4.0f;
    style.GrabRounding      = 4.0f;
    style.ScrollbarRounding = 4.0f;
    style.WindowBorderSize  = 1.0f;
    style.FrameBorderSize   = 0.0f;
    style.WindowPadding     = ImVec2(14.0f, 12.0f);
    style.FramePadding      = ImVec2(8.0f, 5.0f);
    style.ItemSpacing       = ImVec2(10.0f, 8.0f);
    style.WindowTitleAlign  = ImVec2(0.5f, 0.5f);

    ImVec4* c = style.Colors;
    c[ImGuiCol_Text]                 = ImVec4(0.92f, 0.92f, 0.94f, 1.00f);
    c[ImGuiCol_TextDisabled]         = ImVec4(0.50f, 0.50f, 0.54f, 1.00f);
    c[ImGuiCol_WindowBg]             = ImVec4(0.02f, 0.02f, 0.03f, 0.78f);
    c[ImGuiCol_Border]               = ImVec4(0.24f, 0.24f, 0.27f, 0.72f);
    c[ImGuiCol_TitleBg]              = ImVec4(0.06f, 0.13f, 0.24f, 1.00f);
    c[ImGuiCol_TitleBgActive]        = ImVec4(0.09f, 0.20f, 0.38f, 1.00f);
    c[ImGuiCol_FrameBg]              = ImVec4(0.10f, 0.10f, 0.12f, 0.90f);
    c[ImGuiCol_FrameBgHovered]       = ImVec4(0.16f, 0.16f, 0.19f, 0.95f);
    c[ImGuiCol_FrameBgActive]        = ImVec4(0.22f, 0.22f, 0.26f, 1.00f);
    c[ImGuiCol_CheckMark]            = ImVec4(0.86f, 0.86f, 0.90f, 1.00f);
    c[ImGuiCol_SliderGrab]           = ImVec4(0.20f, 0.46f, 0.78f, 1.00f);
    c[ImGuiCol_SliderGrabActive]     = ImVec4(0.32f, 0.62f, 0.94f, 1.00f);
    c[ImGuiCol_Button]               = ImVec4(0.14f, 0.14f, 0.17f, 0.95f);
    c[ImGuiCol_ButtonHovered]        = ImVec4(0.22f, 0.22f, 0.26f, 1.00f);
    c[ImGuiCol_ButtonActive]         = ImVec4(0.28f, 0.28f, 0.33f, 1.00f);
    c[ImGuiCol_Header]               = ImVec4(0.14f, 0.14f, 0.17f, 0.95f);
    c[ImGuiCol_HeaderHovered]        = ImVec4(0.22f, 0.22f, 0.26f, 1.00f);
    c[ImGuiCol_HeaderActive]         = ImVec4(0.28f, 0.28f, 0.33f, 1.00f);
    c[ImGuiCol_Separator]            = ImVec4(0.24f, 0.24f, 0.27f, 0.65f);

    if (dpiScale > 1.01f) {
        style.ScaleAllSizes(dpiScale);
    }
}

float ComputeTargetScale(HWND hWnd, float clientHeight) {
    float dpiScale = ImGui_ImplWin32_GetDpiScaleForHwnd(hWnd);
    if (dpiScale < 1.0f || dpiScale > 4.0f) dpiScale = 1.0f;

    if (clientHeight > 0.0f) {
        float resScale = clientHeight / 1080.0f;
        if (resScale > dpiScale) dpiScale = resScale;
    }

    return std::clamp(dpiScale, 1.0f, 3.5f);
}

void InitImGui(IDirect3DDevice9* pDevice) {
    D3DDEVICE_CREATION_PARAMETERS cp{};
    HWND targetWnd = nullptr;
    if (SUCCEEDED(pDevice->GetCreationParameters(&cp)) && cp.hFocusWindow && IsWindow(cp.hFocusWindow)) {
        targetWnd = cp.hFocusWindow;
    }
    if (!targetWnd) {
        LogMsg("[DynamicHUD] Overlay: Waiting for valid focus HWND...");
        return;
    }

    g_hWnd = targetWnd;

    IMGUI_CHECKVERSION();
    g_imguiCtx = ImGui::CreateContext();
    ImGui::SetCurrentContext(g_imguiCtx);

    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.LogFilename = nullptr;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

    RECT rc{};
    float clientHeight = 0.0f;
    if (GetClientRect(g_hWnd, &rc) && (rc.bottom - rc.top) > 0) {
        clientHeight = static_cast<float>(rc.bottom - rc.top);
    }
    const float dpiScale = ComputeTargetScale(g_hWnd, clientHeight);
    ApplyOverlayStyle(dpiScale);
    io.FontGlobalScale = dpiScale;
    g_appliedDpiScale = dpiScale;

    ImGui_ImplWin32_Init(g_hWnd);
    ImGui_ImplDX9_Init(pDevice);
    g_dx9BoundDevice = pDevice;

    extern LRESULT CALLBACK hkWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
    g_oWndProc = reinterpret_cast<WNDPROC>(
        SetWindowLongPtrA(g_hWnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(hkWndProc))
    );

    g_imguiInitialized.store(true, std::memory_order_release);
    LogMsg("[DynamicHUD] ImGui initialized (HWND=%p, Device=%p, oWndProc=%p, dpi=%.2f)",
           g_hWnd, pDevice, reinterpret_cast<void*>(g_oWndProc), dpiScale);
}

void UpdateDirectMouseInput(ImGuiIO& io, bool isForeground) {
    if (!isForeground) {
        for (int i = 0; i < 3; ++i) {
            if (g_prevMouseDown[i]) {
                io.AddMouseButtonEvent(i, false);
                g_prevMouseDown[i] = false;
            }
        }
        return;
    }

    POINT pt{};
    if (GetCursorPos(&pt) && ScreenToClient(g_hWnd, &pt)) {
        float mx = static_cast<float>(pt.x);
        float my = static_cast<float>(pt.y);

        RECT rc{};
        if (GetClientRect(g_hWnd, &rc)) {
            const float clientW = static_cast<float>(rc.right - rc.left);
            const float clientH = static_cast<float>(rc.bottom - rc.top);
            if (clientW > 0.0f && clientH > 0.0f && io.DisplaySize.x > 0.0f && io.DisplaySize.y > 0.0f) {
                mx *= io.DisplaySize.x / clientW;
                my *= io.DisplaySize.y / clientH;
            }
        }

        if (io.DisplaySize.x > 1.0f && io.DisplaySize.y > 1.0f) {
            mx = (std::max)(0.0f, (std::min)(mx, io.DisplaySize.x - 1.0f));
            my = (std::max)(0.0f, (std::min)(my, io.DisplaySize.y - 1.0f));
        }
        io.AddMousePosEvent(mx, my);
    }

    bool swapped = (GetSystemMetrics(SM_SWAPBUTTON) != 0);
    int vk0 = swapped ? VK_RBUTTON : VK_LBUTTON;
    int vk1 = swapped ? VK_LBUTTON : VK_RBUTTON;
    bool down[3] = {
        (GetAsyncKeyState(vk0) & 0x8000) != 0,
        (GetAsyncKeyState(vk1) & 0x8000) != 0,
        (GetAsyncKeyState(VK_MBUTTON) & 0x8000) != 0
    };
    for (int i = 0; i < 3; ++i) {
        if (down[i] != g_prevMouseDown[i]) {
            io.AddMouseButtonEvent(i, down[i]);
            g_prevMouseDown[i] = down[i];
        }
    }
}

void RenderMenu() {
    const float scale = ImGui::GetIO().FontGlobalScale;
    ImGui::SetNextWindowSize(ImVec2(390.0f * scale, 0.0f), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowPos(
        ImVec2(ImGui::GetIO().DisplaySize.x * 0.5f, ImGui::GetIO().DisplaySize.y * 0.5f),
        ImGuiCond_FirstUseEver,
        ImVec2(0.5f, 0.5f)
    );

    OverlaySettings localCopy{};
    {
        std::lock_guard<std::mutex> lock(g_settingsMutex);
        localCopy = g_settings;
    }

    bool windowOpen = true;
    const ImGuiWindowFlags flags = ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize;

    if (ImGui::Begin("Dynamic HUD", &windowOpen, flags)) {
        ImGui::Checkbox("Enable Dynamic HUD", &localCopy.bEnabled);
        ImGui::Checkbox("Always On on Critical Health", &localCopy.bAlwaysOnCritical);
        ImGui::Checkbox("Show HUD on Enemy Aggro", &localCopy.bShowOnEnemyAggro);

        ImGui::Separator();

        auto drawSliderInputRow = [scale](const char* sliderId, const char* inputId, const char* label,
                                          float* value, float minVal, float maxVal, const char* inputFmt) {
            ImGui::PushItemWidth(165.0f * scale);
            ImGui::SliderFloat(sliderId, value, minVal, maxVal, "");
            ImGui::PopItemWidth();
            ImGui::SameLine(0.0f, 6.0f * scale);
            ImGui::PushItemWidth(68.0f * scale);
            ImGui::InputFloat(inputId, value, 0.0f, 0.0f, inputFmt, ImGuiInputTextFlags_CharsDecimal);
            ImGui::PopItemWidth();
            ImGui::SameLine(0.0f, 8.0f * scale);
            ImGui::TextUnformatted(label);
        };

        drawSliderInputRow("##hide_delay_slider", "##hide_delay_input", "Hide Delay", &localCopy.hideDelaySec, 0.50f, 15.00f, "%.2f s");
        drawSliderInputRow("##fade_in_slider", "##fade_in_input", "Fade In", &localCopy.fadeInSec, 0.00f, 3.00f, "%.2f s");
        drawSliderInputRow("##fade_out_slider", "##fade_out_input", "Fade Out", &localCopy.fadeOutSec, 0.00f, 3.00f, "%.2f s");

        ImGui::Separator();

        if (ImGui::Button("Save Settings", ImVec2(-1.0f, 0.0f))) {
            SaveOverlaySettings(localCopy);
        }

        if (GetTickCount64() < g_saveNoticeUntilTick && g_saveStatus != 0) {
            if (g_saveStatus > 0) {
                ImGui::TextColored(ImVec4(0.35f, 0.95f, 0.45f, 1.0f), "Settings saved to DynamicHUD.ini");
            } else {
                ImGui::TextColored(ImVec4(0.95f, 0.35f, 0.35f, 1.0f),
                                   "Failed to write DynamicHUD.ini (err=%lu)",
                                   static_cast<unsigned long>(g_lastSaveError));
            }
        } else if (g_pauseActive.load(std::memory_order_acquire)) {
            ImGui::TextDisabled("Game paused - Press F9 to resume");
        } else {
            ImGui::TextDisabled("Press F9 to close this menu");
        }
    }
    ImGui::End();

    localCopy = Overlay::SanitizeSettings(localCopy);
    {
        std::lock_guard<std::mutex> lock(g_settingsMutex);
        g_settings = localCopy;
    }

    if (!windowOpen) {
        ApplyMenuToggled(false);
    }
}

template <int Slot>
HRESULT WINAPI hkDIDevAcquire(void* pThis) {
    if (pThis == g_diMouseDev.load(std::memory_order_acquire) &&
        g_menuOpen.load(std::memory_order_acquire)) {
        return kDiOk;
    }
    return oDIAcquire[Slot](pThis);
}

template <int Slot>
HRESULT WINAPI hkDIDevSetCoop(void* pThis, HWND hwnd, DWORD dwFlags) {
    if (pThis == g_diMouseDev.load(std::memory_order_acquire)) {
        if (g_menuOpen.load(std::memory_order_acquire)) {
            g_savedMouseCoopHwnd.store(hwnd, std::memory_order_release);
            if ((dwFlags & (kDisclExclusive | kDisclNonExclusive)) != 0) {
                g_savedMouseCoopFlags.store(dwFlags, std::memory_order_release);
            }
            dwFlags = (dwFlags & ~kDisclExclusive) | kDisclNonExclusive | kDisclForeground;
        } else {
            g_savedMouseCoopHwnd.store(hwnd, std::memory_order_release);
            g_savedMouseCoopFlags.store(dwFlags, std::memory_order_release);
        }
    }
    return oDISetCoop[Slot](pThis, hwnd, dwFlags);
}

template <int Slot>
HRESULT WINAPI hkDIDevGetDeviceState(void* pThis, DWORD cbData, LPVOID lpvData) {
    const HRESULT hr = oDIDevGetState[Slot](pThis, cbData, lpvData);
    void* mouseDev = g_diMouseDev.load(std::memory_order_acquire);
    void* kbdDev   = g_diKbdDev.load(std::memory_order_acquire);

    if (pThis == mouseDev) {
        const bool menuOpen = g_menuOpen.load(std::memory_order_acquire);
        int discardLeft = g_discardMouseDiReads.load(std::memory_order_acquire);
        if (menuOpen || discardLeft > 0) {
            if (lpvData && cbData > 0) {
                std::memset(lpvData, 0, cbData);
            }
            if (!menuOpen && discardLeft > 0) {
                g_discardMouseDiReads.compare_exchange_strong(discardLeft, discardLeft - 1, std::memory_order_acq_rel);
            }
            return kDiOk;
        }
    } else if (pThis == kbdDev) {
        if (SUCCEEDED(hr) && lpvData && cbData > 0 && IsButtonOrKeyBlocked()) {
            std::memset(lpvData, 0, cbData);
        }
    }
    return hr;
}

template <int Slot>
HRESULT WINAPI hkDIDevGetDeviceData(void* pThis, DWORD cbObjectData, void* rgdod, LPDWORD pdwInOut, DWORD dwFlags) {
    const HRESULT hr = oDIDevGetData[Slot](pThis, cbObjectData, rgdod, pdwInOut, dwFlags);
    void* mouseDev = g_diMouseDev.load(std::memory_order_acquire);
    void* kbdDev   = g_diKbdDev.load(std::memory_order_acquire);

    if (SUCCEEDED(hr) && pdwInOut) {
        if (pThis == mouseDev &&
            (g_menuOpen.load(std::memory_order_acquire) || g_discardMouseDiReads.load(std::memory_order_acquire) > 0)) {
            *pdwInOut = 0;
        } else if (pThis == kbdDev && IsButtonOrKeyBlocked()) {
            *pdwInOut = 0;
        }
    }
    return hr;
}

void __cdecl hkPadRead() {
    if (oPadRead) {
        oPadRead();
    }

    if (g_menuOpen.load(std::memory_order_acquire)) {
        ZeroResidualMouseAndInputState(true);
        return;
    }

    int discardFrames = g_discardPadFrames.load(std::memory_order_acquire);
    if (discardFrames > 0) {
        g_discardPadFrames.compare_exchange_strong(discardFrames, discardFrames - 1, std::memory_order_acq_rel);
        ZeroResidualMouseAndInputState(true);
        return;
    }

    if (IsInCloseGracePeriod()) {
        ClearGameButtonBuffers();
    }
}

DWORD WINAPI hkXInputGetState(DWORD dwUserIndex, void* pState) {
    const DWORD ret = oXInputGetState(dwUserIndex, pState);
    if (ret == ERROR_SUCCESS && pState && !IsCallerInsideSelf(GET_RETURN_ADDRESS()) && IsButtonOrKeyBlocked()) {
        auto* rawState = reinterpret_cast<RawXInputState*>(pState);
        std::memset(&rawState->wButtons, 0, sizeof(RawXInputState) - offsetof(RawXInputState, wButtons));
    }
    return ret;
}

LRESULT CALLBACK hkWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    const bool menuOpen   = g_menuOpen.load(std::memory_order_acquire);
    const bool imguiReady = g_imguiInitialized.load(std::memory_order_acquire);

    if (menuOpen && (msg == WM_ACTIVATE || msg == WM_ACTIVATEAPP || msg == WM_SETFOCUS || msg == WM_WINDOWPOSCHANGED)) {
        LRESULT res = g_oWndProc ? CallWindowProcA(g_oWndProc, hWnd, msg, wParam, lParam)
                                 : DefWindowProcA(hWnd, msg, wParam, lParam);
        ClipCursor(nullptr);
        return res;
    }

    if (menuOpen && imguiReady) {
        ImGui::SetCurrentContext(g_imguiCtx);

        // Mouse positions/clicks are fed in hkEndScene via Win32 polling so RIDEV_NOLEGACY never blocks clicks,
        // and filtering them here prevents duplicate events while still keeping them out of the game.
        const bool isMousePosOrBtn =
            (msg == WM_MOUSEMOVE || msg == WM_MOUSELEAVE ||
             msg == WM_LBUTTONDOWN || msg == WM_LBUTTONUP || msg == WM_LBUTTONDBLCLK ||
             msg == WM_RBUTTONDOWN || msg == WM_RBUTTONUP || msg == WM_RBUTTONDBLCLK ||
             msg == WM_MBUTTONDOWN || msg == WM_MBUTTONUP || msg == WM_MBUTTONDBLCLK);

        if (!isMousePosOrBtn) {
            ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam);
        }

        if (msg == WM_SETCURSOR && LOWORD(lParam) == HTCLIENT) {
            return TRUE;
        }
        if (msg == WM_INPUT ||
            (msg >= WM_MOUSEFIRST && msg <= WM_MOUSELAST) ||
            (msg >= WM_KEYFIRST && msg <= WM_KEYLAST) ||
            msg == WM_SETCURSOR) {
            return DefWindowProcA(hWnd, msg, wParam, lParam);
        }
    } else if (!menuOpen && IsInCloseGracePeriod()) {
        // Only filter stray button-up / key-up messages during the close grace window; never delay mouse move or WM_INPUT
        const bool isReleaseUp =
            msg == WM_LBUTTONUP || msg == WM_RBUTTONUP || msg == WM_MBUTTONUP || msg == WM_XBUTTONUP ||
            msg == WM_KEYUP || msg == WM_SYSKEYUP;
        if (isReleaseUp) {
            return DefWindowProcA(hWnd, msg, wParam, lParam);
        }
    }

    return g_oWndProc ? CallWindowProcA(g_oWndProc, hWnd, msg, wParam, lParam)
                      : DefWindowProcA(hWnd, msg, wParam, lParam);
}

bool IsActiveHookDevice(IDirect3DDevice9* pDevice) {
    if (pDevice == g_hookedDevice) return true;
    if (IsReadablePtr(g_gpD3DDevice, sizeof(IDirect3DDevice9*)) && *g_gpD3DDevice == pDevice) {
        g_hookedDevice = pDevice;
        return true;
    }
    return false;
}

HRESULT WINAPI hkEndScene(IDirect3DDevice9* pDevice) {
    static thread_local bool s_inEndScene = false;
    if (g_shuttingDown.load(std::memory_order_acquire) || s_inEndScene || !IsActiveHookDevice(pDevice)) {
        return oEndScene(pDevice);
    }
    s_inEndScene = true;

    if (pDevice->TestCooperativeLevel() == D3D_OK) {
        if (!g_imguiInitialized.load(std::memory_order_acquire)) {
            InitImGui(pDevice);
        } else if (g_dx9BoundDevice != pDevice && g_imguiCtx != nullptr) {
            ImGui::SetCurrentContext(g_imguiCtx);
            ImGui_ImplDX9_Shutdown();
            ImGui_ImplDX9_Init(pDevice);
            g_dx9BoundDevice = pDevice;
            LogMsg("[DynamicHUD] Rebound ImGui DX9 backend to recreated device %p", pDevice);
        }

        if (g_imguiInitialized.load(std::memory_order_acquire)) {
            const bool isForeground = (GetForegroundWindow() == g_hWnd);

            if (g_toggleVk > 0 && isForeground) {
                bool down = (GetAsyncKeyState(g_toggleVk) & 0x8000) != 0;
                if (down && !g_prevToggleDown) {
                    ApplyMenuToggled(!g_menuOpen.load(std::memory_order_acquire));
                }
                g_prevToggleDown = down;
            } else {
                g_prevToggleDown = false;
            }

            const bool menuOpenNow = g_menuOpen.load(std::memory_order_acquire);
            ReconcileStopFlags(menuOpenNow);

            if (menuOpenNow) {
                ZeroResidualMouseAndInputState(true);
                if (isForeground) {
                    ClipCursor(nullptr);
                }

                ImGui::SetCurrentContext(g_imguiCtx);
                ImGuiIO& io = ImGui::GetIO();
                io.MouseDrawCursor = true;

                ImGui_ImplDX9_NewFrame();
                ImGui_ImplWin32_NewFrame();

                if (io.DisplaySize.y > 0.0f) {
                    const float targetScale = ComputeTargetScale(g_hWnd, io.DisplaySize.y);
                    if (std::fabs(targetScale - g_appliedDpiScale) > 0.05f) {
                        ApplyOverlayStyle(targetScale);
                        io.FontGlobalScale = targetScale;
                        g_appliedDpiScale = targetScale;
                    }
                }

                UpdateDirectMouseInput(io, isForeground);
                io.MouseDrawCursor = true;
                ImGui::NewFrame();

                RenderMenu();

                ImGui::EndFrame();
                ImGui::Render();
                ImGui_ImplDX9_RenderDrawData(ImGui::GetDrawData());
            } else if (g_discardPadFrames.load(std::memory_order_acquire) > 0) {
                ZeroResidualMouseAndInputState(true);
            } else if (IsInCloseGracePeriod()) {
                ClearGameButtonBuffers();
            }
        }
    }

    HRESULT hr = oEndScene(pDevice);
    s_inEndScene = false;
    return hr;
}

HRESULT WINAPI hkReset(IDirect3DDevice9* pDevice, D3DPRESENT_PARAMETERS* pPresentationParameters) {
    static thread_local bool s_inReset = false;
    if (g_shuttingDown.load(std::memory_order_acquire) || s_inReset || !IsActiveHookDevice(pDevice)) {
        return oReset(pDevice, pPresentationParameters);
    }
    s_inReset = true;

    LogMsg("[DynamicHUD] IDirect3DDevice9::Reset called (menuOpen=%d)",
           g_menuOpen.load(std::memory_order_acquire) ? 1 : 0);

    if (g_imguiInitialized.load(std::memory_order_acquire)) {
        ImGui::SetCurrentContext(g_imguiCtx);
        ImGui_ImplDX9_InvalidateDeviceObjects();
    }

    HRESULT hr = oReset(pDevice, pPresentationParameters);

    if (SUCCEEDED(hr) && g_imguiInitialized.load(std::memory_order_acquire) &&
        g_menuOpen.load(std::memory_order_acquire)) {
        ImGui::SetCurrentContext(g_imguiCtx);
        ImGui_ImplDX9_CreateDeviceObjects();
    }

    LogMsg("[DynamicHUD] IDirect3DDevice9::Reset finished (hr=0x%08X)", static_cast<unsigned int>(hr));
    s_inReset = false;
    return hr;
}

bool EnsureMinHookInitialized() {
    if (g_mhInitialized.load(std::memory_order_acquire)) return true;
    MH_STATUS st = MH_Initialize();
    if (st == MH_OK || st == MH_ERROR_ALREADY_INITIALIZED) {
        g_mhInitialized.store(true, std::memory_order_release);
        return true;
    }
    LogMsg("[DynamicHUD] ERROR: MH_Initialize failed (%d)", static_cast<int>(st));
    return false;
}

bool CreateAndEnableHook(void* target, void* detour, void** original, const char* name) {
    if (!target || !IsReadablePtr(target, 4)) return false;

    MH_STATUS cs = MH_CreateHook(target, detour, original);
    if (cs == MH_ERROR_ALREADY_CREATED) return true;
    if (cs != MH_OK) {
        LogMsg("[DynamicHUD] WARNING: MH_CreateHook(%s) failed (%d)", name, static_cast<int>(cs));
        return false;
    }

    MH_STATUS es = MH_EnableHook(target);
    if (es != MH_OK && es != MH_ERROR_ENABLED) {
        LogMsg("[DynamicHUD] WARNING: MH_EnableHook(%s) failed (%d)", name, static_cast<int>(es));
        return false;
    }
    return true;
}

void TryInstallPadReadHook() {
    if (g_padReadHookInstalled.load(std::memory_order_acquire)) return;
    if (!g_bindings.padReadAddr) return;

    void* fnPadRead = reinterpret_cast<void*>(g_bindings.padReadAddr);
    if (CreateAndEnableHook(fnPadRead, reinterpret_cast<void*>(&hkPadRead),
                            reinterpret_cast<void**>(&oPadRead), "bio4::PadRead")) {
        g_padReadHookInstalled.store(true, std::memory_order_release);
        LogMsg("[DynamicHUD] PadRead hook installed (%p)", fnPadRead);
    }
}

void TryInstallD3DHooks() {
    if (g_d3dHooksInstalled.load(std::memory_order_acquire)) return;
    if (!IsReadablePtr(g_gpD3DDevice, sizeof(IDirect3DDevice9*))) return;

    IDirect3DDevice9* pDevice = *g_gpD3DDevice;
    if (!IsReadablePtr(pDevice, sizeof(void*))) return;

    void** vtable = *reinterpret_cast<void***>(pDevice);
    if (!IsReadablePtr(vtable, 43 * sizeof(void*))) return;
    if (!IsReadablePtr(vtable[16], 4) || !IsReadablePtr(vtable[42], 4)) return;

    g_hookedDevice = pDevice;

    bool resetOk = CreateAndEnableHook(vtable[16], reinterpret_cast<void*>(&hkReset),
                                       reinterpret_cast<void**>(&oReset), "IDirect3DDevice9::Reset");
    bool endOk   = CreateAndEnableHook(vtable[42], reinterpret_cast<void*>(&hkEndScene),
                                       reinterpret_cast<void**>(&oEndScene), "IDirect3DDevice9::EndScene");
    if (!resetOk || !endOk) return;

    g_d3dHooksInstalled.store(true, std::memory_order_release);
    LogMsg("[DynamicHUD] D3D9 hooks installed successfully (pDevice=%p, Reset=%p, EndScene=%p)",
           pDevice, vtable[16], vtable[42]);
}

template <typename FnPtr, typename Detour0, typename Detour1>
FnPtr InstallDiSlotHook(void* fnAddr, void* targets[2], FnPtr origs[2],
                        Detour0 d0, Detour1 d1, const char* label) {
    if (!fnAddr) return nullptr;
    for (int i = 0; i < 2; ++i) {
        if (targets[i] == fnAddr && origs[i] != nullptr) {
            return origs[i];
        }
    }
    for (int i = 0; i < 2; ++i) {
        if (targets[i] == nullptr) {
            void* detour = (i == 0) ? reinterpret_cast<void*>(d0) : reinterpret_cast<void*>(d1);
            if (CreateAndEnableHook(fnAddr, detour, reinterpret_cast<void**>(&origs[i]), label)) {
                targets[i] = fnAddr;
                return origs[i];
            }
            return nullptr;
        }
    }
    return nullptr;
}

void TryInstallDirectInputDeviceHooks(void* pDev, bool isMouse, const char* label) {
    if (!IsReadablePtr(pDev, sizeof(void*))) return;
    void** vtable = *reinterpret_cast<void***>(pDev);
    if (!IsReadablePtr(vtable, (kDiVtableSetCoopIdx + 1) * sizeof(void*))) return;

    DIDevAcquireFn fnAcquire = InstallDiSlotHook(
        vtable[kDiVtableAcquireIdx], g_diAcquireTargets, oDIAcquire,
        &hkDIDevAcquire<0>, &hkDIDevAcquire<1>, label);
    DIDevGetStateFn fnState = InstallDiSlotHook(
        vtable[kDiVtableGetStateIdx], g_diGetStateTargets, oDIDevGetState,
        &hkDIDevGetDeviceState<0>, &hkDIDevGetDeviceState<1>, label);
    DIDevGetDataFn fnData = InstallDiSlotHook(
        vtable[kDiVtableGetDataIdx], g_diGetDataTargets, oDIDevGetData,
        &hkDIDevGetDeviceData<0>, &hkDIDevGetDeviceData<1>, label);
    DIDevSetCoopFn fnCoop = InstallDiSlotHook(
        vtable[kDiVtableSetCoopIdx], g_diSetCoopTargets, oDISetCoop,
        &hkDIDevSetCoop<0>, &hkDIDevSetCoop<1>, label);

    if (isMouse) {
        if (fnAcquire) g_mouseAcquireOrig  = fnAcquire;
        if (fnState)   g_mouseGetStateOrig = fnState;
        if (fnData)    g_mouseGetDataOrig  = fnData;
        if (fnCoop)    g_mouseSetCoopOrig  = fnCoop;
    } else {
        if (fnData)    g_kbdGetDataOrig    = fnData;
    }
}

void TryInstallDirectInputHooks() {
    if (!g_bindings.mouseKbdMgrPtrAddr) return;
    uint8_t* const* pMgrPtr = reinterpret_cast<uint8_t* const*>(g_bindings.mouseKbdMgrPtrAddr);
    if (!IsReadablePtr(pMgrPtr, sizeof(uint8_t*))) return;

    uint8_t* mgr = *pMgrPtr;
    if (!IsReadablePtr(mgr, kMgrKbdWrapperOffset + sizeof(void*))) return;

    // Mgr+0x00: MouseWrapper* (+0x60 -> IDirectInputDevice8A*)
    auto* mouseWrapper = *reinterpret_cast<uint8_t* const*>(mgr + kMgrMouseWrapperOffset);
    if (IsReadablePtr(mouseWrapper, kDiMouseRawStateOffset + kDiMouseRawStateSize)) {
        g_diMouseWrapper.store(mouseWrapper, std::memory_order_release);
        void* pMouseDev = *reinterpret_cast<void* const*>(mouseWrapper + kDiMouseDevOffset);
        if (pMouseDev && pMouseDev != g_diMouseDev.load(std::memory_order_acquire)) {
            g_diMouseDev.store(pMouseDev, std::memory_order_release);
            TryInstallDirectInputDeviceHooks(pMouseDev, true, "DI8Mouse");
            LogMsg("[DynamicHUD] Bound DI8Mouse device (%p, wrapper=%p)", pMouseDev, mouseWrapper);
        } else if (pMouseDev) {
            TryInstallDirectInputDeviceHooks(pMouseDev, true, "DI8Mouse");
        }
    }

    // Mgr+0x04: KeyboardWrapper* (+0x00 -> IDirectInputDevice8A*)
    auto* kbdWrapper = *reinterpret_cast<uint8_t* const*>(mgr + kMgrKbdWrapperOffset);
    if (IsReadablePtr(kbdWrapper, kDiKbdDevOffset + sizeof(void*))) {
        void* pKbdDev = *reinterpret_cast<void* const*>(kbdWrapper + kDiKbdDevOffset);
        if (pKbdDev && pKbdDev != g_diKbdDev.load(std::memory_order_acquire)) {
            g_diKbdDev.store(pKbdDev, std::memory_order_release);
            TryInstallDirectInputDeviceHooks(pKbdDev, false, "DI8Keyboard");
            LogMsg("[DynamicHUD] Bound DI8Keyboard device (%p, wrapper=%p)", pKbdDev, kbdWrapper);
        } else if (pKbdDev) {
            TryInstallDirectInputDeviceHooks(pKbdDev, false, "DI8Keyboard");
        }
    }
}

void TryInstallXInputHook() {
    if (g_xinputHookInstalled.load(std::memory_order_acquire)) return;

    const char* dllNames[] = {"xinput1_3.dll", "xinput1_4.dll", "xinput9_1_0.dll"};
    for (const char* dll : dllNames) {
        HMODULE hMod = GetModuleHandleA(dll);
        if (!hMod) continue;

        void* fnGetState = reinterpret_cast<void*>(GetProcAddress(hMod, "XInputGetState"));
        if (fnGetState && CreateAndEnableHook(fnGetState, reinterpret_cast<void*>(&hkXInputGetState),
                                              reinterpret_cast<void**>(&oXInputGetState), "XInputGetState")) {
            g_xinputHookInstalled.store(true, std::memory_order_release);
            LogMsg("[DynamicHUD] XInputGetState hooked (%s, addr=%p)", dll, fnGetState);
            return;
        }
    }
}

} // namespace

namespace Overlay {

bool Init(const std::string& iniPath,
          int toggleVk,
          const OverlayBindings& bindings) {
    g_shuttingDown.store(false, std::memory_order_release);
    g_bindings = bindings;
    ComputeSelfModuleBounds(bindings.hSelf);

    {
        std::lock_guard<std::mutex> lock(g_settingsMutex);
        g_settings = SanitizeSettings(bindings.initialSettings);
    }

    g_iniPath     = iniPath;
    g_toggleVk    = (toggleVk > 0) ? toggleVk : VK_F9;
    g_gpD3DDevice = reinterpret_cast<IDirect3DDevice9**>(bindings.gpD3DDeviceAddr);

    if (!g_gpD3DDevice) {
        LogMsg("[DynamicHUD] WARNING: Overlay gpD3DDevice pointer not resolved - overlay disabled");
    } else {
        LogMsg("[DynamicHUD] Overlay initialized (gpD3DDevice=%p, subScreenWk=%p, optOpen=%p, mgrPtr=%p, padRead=%p)",
               reinterpret_cast<void*>(g_gpD3DDevice),
               bindings.subScreenWkAddr,
               bindings.optionOpenFlagPtr,
               reinterpret_cast<void*>(bindings.mouseKbdMgrPtrAddr),
               reinterpret_cast<void*>(bindings.padReadAddr));
    }

    if (!EnsureMinHookInitialized()) return false;

    PollDeferredHooks();
    return g_d3dHooksInstalled.load(std::memory_order_acquire);
}

void PollDeferredHooks() {
    if (g_shuttingDown.load(std::memory_order_acquire)) return;
    if (!EnsureMinHookInitialized()) return;

    TryInstallPadReadHook();
    if (g_gpD3DDevice) {
        TryInstallD3DHooks();
    }
    TryInstallDirectInputHooks();
    TryInstallXInputHook();
}

void Shutdown(bool processTerminating) {
    g_shuttingDown.store(true, std::memory_order_release);

    if (g_menuOpen.load(std::memory_order_acquire)) {
        g_menuOpen.store(false, std::memory_order_release);
        ReconcileStopFlags(false);
        if (!processTerminating) {
            RestoreMouseAfterOverlay();
            ZeroResidualMouseAndInputState(true);
        } else {
            while (g_showCursorAdded > 0) {
                ShowCursor(FALSE);
                --g_showCursorAdded;
            }
            ClipCursor(nullptr);
        }
    } else {
        ReconcileStopFlags(false);
    }

    if (g_hWnd && g_oWndProc && IsWindow(g_hWnd)) {
        SetWindowLongPtrA(g_hWnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(g_oWndProc));
        g_oWndProc = nullptr;
    }

    if (!processTerminating) {
        if (g_mhInitialized.load(std::memory_order_acquire)) {
            MH_DisableHook(MH_ALL_HOOKS);
            MH_Uninitialize();
            g_mhInitialized.store(false, std::memory_order_release);
        }

        if (g_imguiInitialized.load(std::memory_order_acquire) && g_imguiCtx) {
            ImGui::SetCurrentContext(g_imguiCtx);
            ImGui_ImplDX9_Shutdown();
            ImGui_ImplWin32_Shutdown();
            ImGui::DestroyContext(g_imguiCtx);
            g_imguiCtx = nullptr;
            g_dx9BoundDevice = nullptr;
            g_imguiInitialized.store(false, std::memory_order_release);
        }
    }
}

bool IsHooksInstalled() {
    return g_d3dHooksInstalled.load(std::memory_order_acquire);
}

bool IsMenuOpen() {
    return g_menuOpen.load(std::memory_order_acquire);
}

OverlaySettings GetSettings() {
    std::lock_guard<std::mutex> lock(g_settingsMutex);
    return g_settings;
}

OverlaySettings SanitizeSettings(const OverlaySettings& s) {
    OverlaySettings out = s;
    if (!std::isfinite(out.hideDelaySec)) out.hideDelaySec = 3.50f;
    if (out.hideDelaySec < 0.50f) out.hideDelaySec = 0.50f;
    if (out.hideDelaySec > 15.00f) out.hideDelaySec = 15.00f;

    if (!std::isfinite(out.fadeInSec)) out.fadeInSec = 0.20f;
    if (out.fadeInSec < 0.00f) out.fadeInSec = 0.00f;
    if (out.fadeInSec > 3.00f) out.fadeInSec = 3.00f;

    if (!std::isfinite(out.fadeOutSec)) out.fadeOutSec = 0.50f;
    if (out.fadeOutSec < 0.00f) out.fadeOutSec = 0.00f;
    if (out.fadeOutSec > 3.00f) out.fadeOutSec = 3.00f;
    return out;
}

void SyncPauseState() {
    ReconcileStopFlags(g_menuOpen.load(std::memory_order_acquire));
}

uint32_t GetEffectiveStopFlags(uint32_t rawStopFlags) {
    return rawStopFlags & ~g_appliedStopBits.load(std::memory_order_acquire);
}

} // namespace Overlay
