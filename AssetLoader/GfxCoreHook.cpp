#include "GfxCoreHook.h"

void(*gLoadGfxCoreCallback)() = nullptr;
unsigned int gGfxRetAddr = 0;
unsigned int hLibrary = 0;

struct GfxCoreModule {
    void *pInterface;
    unsigned int hLibrary;
    unsigned int initCallback;
};

unsigned int GfxCoreAddress(unsigned int addr) {
    return hLibrary + addr;
}

unsigned int GfxCoreTimestamp() {
    auto dos = (IMAGE_DOS_HEADER *)hLibrary;
    return ((IMAGE_NT_HEADERS *)(hLibrary + dos->e_lfanew))->FileHeader.TimeDateStamp;
}

void *OnGfxCoreGetPlugin(GfxCoreModule *moduleInfo) {
    hLibrary = moduleInfo->hLibrary;
    if (gLoadGfxCoreCallback)
        gLoadGfxCoreCallback();
    return CallAndReturnDynGlobal<void *>(moduleInfo->initCallback, moduleInfo);
}

void __declspec(naked) SetGfxCoreGetPluginCallback() {
    __asm call OnGfxCoreGetPlugin
    __asm add esp, 4
    __asm mov eax, gGfxRetAddr
    __asm jmp eax
}

void InitGfxCoreHook(unsigned int entryPoint, void(*callback)()) {
    gLoadGfxCoreCallback = callback;
    gGfxRetAddr = entryPoint + 5;
    patch::RedirectJump(entryPoint, SetGfxCoreGetPluginCallback);
}

// Retail Manager07.exe is encrypted on disk, so its code can't be patched when the plugin is loaded.
// Windows (Vista and later) reports the 3D library right after it's mapped, before any of its code runs.
// These declarations are documented on MSDN (LdrRegisterDllNotification), but they aren't in the SDK headers.
struct DllNotificationString {
    unsigned short length; // in bytes
    unsigned short maxLength;
    wchar_t const *buffer;
};

struct DllNotificationData {
    unsigned long flags;
    DllNotificationString const *fullName;
    DllNotificationString const *baseName;
    void *dllBase;
    unsigned long sizeOfImage;
};

wchar_t const *gWatchedDllName = nullptr;

void OnWatchedDllLoaded(void *dllBase) {
    if (hLibrary == 0) {
        hLibrary = (unsigned int)dllBase;
        gLoadGfxCoreCallback();
    }
}

void CALLBACK OnDllNotification(unsigned long reason, DllNotificationData const *data, void *) {
    if (reason == 1 // LDR_DLL_NOTIFICATION_REASON_LOADED
        && data->baseName->length == wcslen(gWatchedDllName) * sizeof(wchar_t)
        && !_wcsnicmp(data->baseName->buffer, gWatchedDllName, wcslen(gWatchedDllName)))
    {
        OnWatchedDllLoaded(data->dllBase);
    }
}

void InitGfxCoreWatch(wchar_t const *dllName, void(*callback)()) {
    gLoadGfxCoreCallback = callback;
    gWatchedDllName = dllName;
    if (HMODULE loaded = GetModuleHandleW(dllName)) {
        OnWatchedDllLoaded(loaded);
        return;
    }
    auto registerNotification = (LONG(NTAPI *)(unsigned long, decltype(&OnDllNotification), void *, void **))
        GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "LdrRegisterDllNotification");
    static void *cookie = nullptr;
    if (registerNotification)
        registerNotification(0, OnDllNotification, nullptr, &cookie);
}
