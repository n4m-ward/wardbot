/*
 * Lua Dev Tools DLL - Entry Point
 * This DLL is loaded by the Tibia client for Lua script testing
 */

#include "lua_dev_tools.h"

HINSTANCE g_hInstance = nullptr;
HANDLE g_hThread = nullptr;

// Thread function to run the GUI
DWORD WINAPI GuiThreadProc(LPVOID lpParam) {
    LuaDevTools& app = LuaDevTools::getInstance();
    
    if (app.initialize(g_hInstance)) {
        app.run();
    }
    
    return 0;
}

// DLL Entry Point
BOOL APIENTRY DllMain(HMODULE hModule, DWORD ul_reason_for_call, LPVOID lpReserved) {
    switch (ul_reason_for_call) {
        case DLL_PROCESS_ATTACH:
            g_hInstance = hModule;
            DisableThreadLibraryCalls(hModule);
            
            // Create GUI thread
            g_hThread = CreateThread(nullptr, 0, GuiThreadProc, nullptr, 0, nullptr);
            break;
            
        case DLL_PROCESS_DETACH:
            if (g_hThread) {
                // Signal shutdown and wait
                LuaDevTools::getInstance().shutdown();
                WaitForSingleObject(g_hThread, 3000);
                CloseHandle(g_hThread);
            }
            break;
            
        case DLL_THREAD_ATTACH:
        case DLL_THREAD_DETACH:
            break;
    }
    return TRUE;
}

// Export function to manually show the window (can be called from client)
extern "C" __declspec(dllexport) void ShowLuaDevTools() {
    LuaDevTools& app = LuaDevTools::getInstance();
    if (app.isLoggedIn()) {
        ShowWindow(app.getMainWindow(), SW_SHOW);
        SetForegroundWindow(app.getMainWindow());
    } else {
        ShowWindow(app.getLoginWindow(), SW_SHOW);
        SetForegroundWindow(app.getLoginWindow());
    }
}

// Export function to hide the window
extern "C" __declspec(dllexport) void HideLuaDevTools() {
    LuaDevTools& app = LuaDevTools::getInstance();
    if (app.isLoggedIn()) {
        ShowWindow(app.getMainWindow(), SW_HIDE);
    } else {
        ShowWindow(app.getLoginWindow(), SW_HIDE);
    }
}

// Export function to execute a Lua script directly
extern "C" __declspec(dllexport) int ExecuteLuaScript(const char* code) {
    LuaDevTools& app = LuaDevTools::getInstance();
    if (!app.isLoggedIn()) return -1;
    
    LuaScript tempScript;
    tempScript.code = code;
    app.executeScript(&tempScript);
    return 0;
}
