#pragma once

#include <windows.h>
#include <cstdint>
#include <string>

struct OverlaySettings {
    bool bEnabled = true;
    bool bAlwaysOnCritical = true;
    bool bShowOnEnemyAggro = true;
    float hideDelaySec = 3.5f;
    float fadeInSec = 0.20f;
    float fadeOutSec = 0.50f;
};

void LogMsg(const char* fmt, ...);

struct OverlayBindings {
    HMODULE hSelf = nullptr;
    void* gpD3DDeviceAddr = nullptr;
    uint8_t** pG_ptr = nullptr;
    uint8_t** pPL_ptr = nullptr;
    void* subScreenWkAddr = nullptr;
    uint8_t* optionOpenFlagPtr = nullptr;
    uint32_t* ptrKeyBtnOn = nullptr;
    uint32_t* ptrKeyBtnTrg = nullptr;
    uintptr_t mouseKbdMgrPtrAddr = 0;
    int32_t*  mouseDeltaPtr      = nullptr;
    float*    fMousePosPtr       = nullptr;
    int32_t*  padStickPtr        = nullptr;
    uintptr_t padReadAddr        = 0;
    OverlaySettings initialSettings{};
};

namespace Overlay {
    bool Init(const std::string& iniPath,
              int toggleVk,
              const OverlayBindings& bindings);

    void PollDeferredHooks();
    void Shutdown(bool processTerminating = false);

    bool IsHooksInstalled();
    bool IsMenuOpen();
    OverlaySettings GetSettings();
    OverlaySettings SanitizeSettings(const OverlaySettings& s);
    void SyncPauseState();
    uint32_t GetEffectiveStopFlags(uint32_t rawStopFlags);
}
