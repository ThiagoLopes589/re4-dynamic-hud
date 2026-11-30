#include <windows.h>

extern "C" void* __cdecl memset(void* dst, int val, size_t n) {
    volatile unsigned char* p = static_cast<volatile unsigned char*>(dst);
    unsigned char b = static_cast<unsigned char>(val);
    for (size_t i = 0; i < n; ++i) {
        p[i] = b;
    }
    return dst;
}

static HMODULE g_realWinmm = nullptr;
static volatile LONG g_winmmInitState = 0; // 0 = uninit, 1 = initializing, 2 = ready

static bool AppendAnsi(char* dst, size_t dstCap, const char* src) {
    if (!dst || !src || dstCap == 0) return false;
    size_t len = 0;
    while (len < dstCap && dst[len] != '\0') ++len;
    size_t i = 0;
    while (src[i] != '\0') {
        if (len + 1 >= dstCap) {
            dst[dstCap - 1] = '\0';
            return false;
        }
        dst[len++] = src[i++];
    }
    dst[len] = '\0';
    return true;
}

static void InitRealWinmm();

// Thread-safe lazy resolver invoked only when a thunk target is still null.
// Preserves caller arguments and falls back gracefully instead of jumping to 0.
extern "C" FARPROC __stdcall ResolveRealWinmmProc(const char* name, FARPROC* slot) {
    InitRealWinmm();
    if (*slot) return *slot;
    HMODULE hMod = g_realWinmm;
    if (hMod) {
        FARPROC fn = GetProcAddress(hMod, name);
        if (fn) {
            InterlockedExchangePointer(reinterpret_cast<PVOID*>(slot), reinterpret_cast<PVOID>(fn));
            return fn;
        }
    }
    return nullptr;
}

#define FOR_EACH_WINMM_EXPORT(X) \
    X(CloseDriver) \
    X(DefDriverProc) \
    X(DriverCallback) \
    X(DrvGetModuleHandle) \
    X(GetDriverModuleHandle) \
    X(NotifyCallbackData) \
    X(OpenDriver) \
    X(PlaySound) \
    X(PlaySoundA) \
    X(PlaySoundW) \
    X(SendDriverMessage) \
    X(WOW32DriverCallback) \
    X(WOW32ResolveMultiMediaHandle) \
    X(WOWAppExit) \
    X(aux32Message) \
    X(auxGetDevCapsA) \
    X(auxGetDevCapsW) \
    X(auxGetNumDevs) \
    X(auxGetVolume) \
    X(auxOutMessage) \
    X(auxSetVolume) \
    X(joy32Message) \
    X(joyConfigChanged) \
    X(joyGetDevCapsA) \
    X(joyGetDevCapsW) \
    X(joyGetNumDevs) \
    X(joyGetPos) \
    X(joyGetPosEx) \
    X(joyGetThreshold) \
    X(joyReleaseCapture) \
    X(joySetCapture) \
    X(joySetThreshold) \
    X(mci32Message) \
    X(mciDriverNotify) \
    X(mciDriverYield) \
    X(mciExecute) \
    X(mciFreeCommandResource) \
    X(mciGetCreatorTask) \
    X(mciGetDeviceIDA) \
    X(mciGetDeviceIDFromElementIDA) \
    X(mciGetDeviceIDFromElementIDW) \
    X(mciGetDeviceIDW) \
    X(mciGetDriverData) \
    X(mciGetErrorStringA) \
    X(mciGetErrorStringW) \
    X(mciGetYieldProc) \
    X(mciLoadCommandResource) \
    X(mciSendCommandA) \
    X(mciSendCommandW) \
    X(mciSendStringA) \
    X(mciSendStringW) \
    X(mciSetDriverData) \
    X(mciSetYieldProc) \
    X(mid32Message) \
    X(midiConnect) \
    X(midiDisconnect) \
    X(midiInAddBuffer) \
    X(midiInClose) \
    X(midiInGetDevCapsA) \
    X(midiInGetDevCapsW) \
    X(midiInGetErrorTextA) \
    X(midiInGetErrorTextW) \
    X(midiInGetID) \
    X(midiInGetNumDevs) \
    X(midiInMessage) \
    X(midiInOpen) \
    X(midiInPrepareHeader) \
    X(midiInReset) \
    X(midiInStart) \
    X(midiInStop) \
    X(midiInUnprepareHeader) \
    X(midiOutCacheDrumPatches) \
    X(midiOutCachePatches) \
    X(midiOutClose) \
    X(midiOutGetDevCapsA) \
    X(midiOutGetDevCapsW) \
    X(midiOutGetErrorTextA) \
    X(midiOutGetErrorTextW) \
    X(midiOutGetID) \
    X(midiOutGetNumDevs) \
    X(midiOutGetVolume) \
    X(midiOutLongMsg) \
    X(midiOutMessage) \
    X(midiOutOpen) \
    X(midiOutPrepareHeader) \
    X(midiOutReset) \
    X(midiOutSetVolume) \
    X(midiOutShortMsg) \
    X(midiOutUnprepareHeader) \
    X(midiStreamClose) \
    X(midiStreamOpen) \
    X(midiStreamOut) \
    X(midiStreamPause) \
    X(midiStreamPosition) \
    X(midiStreamProperty) \
    X(midiStreamRestart) \
    X(midiStreamStop) \
    X(mixerClose) \
    X(mixerGetControlDetailsA) \
    X(mixerGetControlDetailsW) \
    X(mixerGetDevCapsA) \
    X(mixerGetDevCapsW) \
    X(mixerGetID) \
    X(mixerGetLineControlsA) \
    X(mixerGetLineControlsW) \
    X(mixerGetLineInfoA) \
    X(mixerGetLineInfoW) \
    X(mixerGetNumDevs) \
    X(mixerMessage) \
    X(mixerOpen) \
    X(mixerSetControlDetails) \
    X(mmDrvInstall) \
    X(mmGetCurrentTask) \
    X(mmTaskBlock) \
    X(mmTaskCreate) \
    X(mmTaskSignal) \
    X(mmTaskYield) \
    X(mmioAdvance) \
    X(mmioAscend) \
    X(mmioClose) \
    X(mmioCreateChunk) \
    X(mmioDescend) \
    X(mmioFlush) \
    X(mmioGetInfo) \
    X(mmioInstallIOProcA) \
    X(mmioInstallIOProcW) \
    X(mmioOpenA) \
    X(mmioOpenW) \
    X(mmioRead) \
    X(mmioRenameA) \
    X(mmioRenameW) \
    X(mmioSeek) \
    X(mmioSendMessage) \
    X(mmioSetBuffer) \
    X(mmioSetInfo) \
    X(mmioStringToFOURCCA) \
    X(mmioStringToFOURCCW) \
    X(mmioWrite) \
    X(mmsystemGetVersion) \
    X(mod32Message) \
    X(mxd32Message) \
    X(sndPlaySoundA) \
    X(sndPlaySoundW) \
    X(tid32Message) \
    X(timeBeginPeriod) \
    X(timeEndPeriod) \
    X(timeGetDevCaps) \
    X(timeGetSystemTime) \
    X(timeGetTime) \
    X(timeKillEvent) \
    X(timeSetEvent) \
    X(waveInAddBuffer) \
    X(waveInClose) \
    X(waveInGetDevCapsA) \
    X(waveInGetDevCapsW) \
    X(waveInGetErrorTextA) \
    X(waveInGetErrorTextW) \
    X(waveInGetID) \
    X(waveInGetNumDevs) \
    X(waveInGetPosition) \
    X(waveInMessage) \
    X(waveInOpen) \
    X(waveInPrepareHeader) \
    X(waveInReset) \
    X(waveInStart) \
    X(waveInStop) \
    X(waveInUnprepareHeader) \
    X(waveOutBreakLoop) \
    X(waveOutClose) \
    X(waveOutGetDevCapsA) \
    X(waveOutGetDevCapsW) \
    X(waveOutGetErrorTextA) \
    X(waveOutGetErrorTextW) \
    X(waveOutGetID) \
    X(waveOutGetNumDevs) \
    X(waveOutGetPitch) \
    X(waveOutGetPlaybackRate) \
    X(waveOutGetPosition) \
    X(waveOutGetVolume) \
    X(waveOutMessage) \
    X(waveOutOpen) \
    X(waveOutPause) \
    X(waveOutPrepareHeader) \
    X(waveOutReset) \
    X(waveOutRestart) \
    X(waveOutSetPitch) \
    X(waveOutSetPlaybackRate) \
    X(waveOutSetVolume) \
    X(waveOutUnprepareHeader) \
    X(waveOutWrite) \
    X(wid32Message) \
    X(wod32Message)

#define WRAP_FUNC(name) \
    static FARPROC p_##name = nullptr; \
    static const char s_name_##name[] = #name; \
    extern "C" __attribute__((naked)) void _wrap_##name() { \
        __asm__ __volatile__( \
            "movl %0, %%eax\n\t" \
            "testl %%eax, %%eax\n\t" \
            "jz 1f\n\t" \
            "jmpl *%%eax\n\t" \
            "1:\n\t" \
            "pushl %%ecx\n\t" \
            "pushl %%edx\n\t" \
            "pushl %1\n\t" \
            "pushl %2\n\t" \
            "calll _ResolveRealWinmmProc@8\n\t" \
            "popl %%edx\n\t" \
            "popl %%ecx\n\t" \
            "testl %%eax, %%eax\n\t" \
            "jz 2f\n\t" \
            "jmpl *%%eax\n\t" \
            "2:\n\t" \
            "xorl %%eax, %%eax\n\t" \
            "retl\n\t" \
            : : "m"(p_##name), "i"(&p_##name), "i"(s_name_##name) \
        ); \
    }

FOR_EACH_WINMM_EXPORT(WRAP_FUNC)

static void InitRealWinmm() {
    LONG state = InterlockedCompareExchange(&g_winmmInitState, 1, 0);
    if (state == 2) return;
    if (state == 1) {
        while (g_winmmInitState != 2) {
            Sleep(0);
        }
        return;
    }

    char path[MAX_PATH + 32]{};
    UINT len = GetSystemDirectoryA(path, MAX_PATH);
    if (len > 0 && len < MAX_PATH) {
        AppendAnsi(path, sizeof(path), "\\winmm.dll");
        HMODULE hMod = LoadLibraryA(path);
        if (hMod) {
            g_realWinmm = hMod;
            #define LOAD_FUNC(name) \
                InterlockedExchangePointer(reinterpret_cast<PVOID*>(&p_##name), \
                                           reinterpret_cast<PVOID>(GetProcAddress(hMod, #name)));
            FOR_EACH_WINMM_EXPORT(LOAD_FUNC)
            #undef LOAD_FUNC
        }
    }

    InterlockedExchange(&g_winmmInitState, 2);
}

static DWORD WINAPI LoadAsiPluginsThread(LPVOID hModSelf) {
    // Resolve real winmm outside DllMain Loader Lock if not already loaded on first timer call.
    InitRealWinmm();

    char baseDir[MAX_PATH + 32]{};
    DWORD n = GetModuleFileNameA(static_cast<HMODULE>(hModSelf), baseDir, MAX_PATH);
    if (n == 0 || n >= MAX_PATH) return 0;

    DWORD lastSlash = static_cast<DWORD>(-1);
    for (DWORD i = 0; i < n; ++i) {
        if (baseDir[i] == '\\' || baseDir[i] == '/') lastSlash = i;
    }
    if (lastSlash != static_cast<DWORD>(-1)) {
        baseDir[lastSlash + 1] = '\0';
    } else {
        baseDir[0] = '\0';
    }

    char scriptsDir[MAX_PATH + 32]{};
    AppendAnsi(scriptsDir, sizeof(scriptsDir), baseDir);
    AppendAnsi(scriptsDir, sizeof(scriptsDir), "scripts\\");

    char searchPattern[MAX_PATH + 32]{};
    AppendAnsi(searchPattern, sizeof(searchPattern), scriptsDir);
    AppendAnsi(searchPattern, sizeof(searchPattern), "*.asi");

    WIN32_FIND_DATAA fd{};
    HANDLE hFind = FindFirstFileA(searchPattern, &fd);
    if (hFind != INVALID_HANDLE_VALUE) {
        do {
            if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) {
                char fullPath[MAX_PATH * 2]{};
                AppendAnsi(fullPath, sizeof(fullPath), scriptsDir);
                AppendAnsi(fullPath, sizeof(fullPath), fd.cFileName);
                HMODULE hAsi = LoadLibraryA(fullPath);
                if (hAsi) {
                    // Support standard Ultimate ASI Loader plugins exporting InitializeASI()
                    using InitASIFn = void(__cdecl*)();
                    auto initFn = reinterpret_cast<InitASIFn>(GetProcAddress(hAsi, "InitializeASI"));
                    if (initFn) {
                        initFn();
                    }
                }
            }
        } while (FindNextFileA(hFind, &fd));
        FindClose(hFind);
    }
    return 0;
}

extern "C" BOOL APIENTRY DllMain(HMODULE hModule, DWORD ul_reason_for_call, LPVOID) {
    if (ul_reason_for_call == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(hModule);
        // No LoadLibraryA inside DllMain (respects Win32 Loader Lock);
        // any early winmm export call triggers lazy resolution via ResolveRealWinmmProc,
        // and the worker thread resolves all exports + loads scripts/*.asi right away.
        HANDLE hThread = CreateThread(nullptr, 0, LoadAsiPluginsThread, hModule, 0, nullptr);
        if (hThread) CloseHandle(hThread);
    } else if (ul_reason_for_call == DLL_PROCESS_DETACH) {
        g_realWinmm = nullptr;
    }
    return TRUE;
}
