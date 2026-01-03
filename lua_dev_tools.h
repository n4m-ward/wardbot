/*
 * Lua Dev Tools DLL
 * Script testing tool for Tibia client developers
 */

#ifndef LUA_DEV_TOOLS_H
#define LUA_DEV_TOOLS_H

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <commctrl.h>
#include <string>
#include <vector>
#include <map>
#include <functional>
#include <fstream>
#include <sstream>
#include <thread>
#include <mutex>
#include <atomic>

// JSON simple implementation
#include "json.hpp"

// Lua headers
extern "C" {
    #include "lua.h"
    #include "lualib.h"
    #include "lauxlib.h"
}

#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "user32.lib")

// Colors for dark mode
// Expiration date - DLL will stop working after this date
#define EXPIRATION_DATE     "31/01/2026"

#define COLOR_BG_DARK       RGB(30, 30, 30)
#define COLOR_BG_DARKER     RGB(20, 20, 20)
#define COLOR_BG_LIGHTER    RGB(45, 45, 45)
#define COLOR_TEXT          RGB(220, 220, 220)
#define COLOR_TEXT_DIM      RGB(150, 150, 150)
#define COLOR_ACCENT        RGB(0, 122, 204)
#define COLOR_ACCENT_HOVER  RGB(28, 151, 234)
#define COLOR_SUCCESS       RGB(76, 175, 80)
#define COLOR_DANGER        RGB(244, 67, 54)
#define COLOR_WARNING       RGB(255, 152, 0)

// Lua syntax highlighting colors
#define COLOR_LUA_KEYWORD   RGB(86, 156, 214)
#define COLOR_LUA_STRING    RGB(206, 145, 120)
#define COLOR_LUA_COMMENT   RGB(106, 153, 85)
#define COLOR_LUA_NUMBER    RGB(181, 206, 168)
#define COLOR_LUA_FUNCTION  RGB(220, 220, 170)

// Window dimensions
#define WINDOW_WIDTH        900
#define WINDOW_HEIGHT       700
#define LOGIN_WIDTH         400
#define LOGIN_HEIGHT        350

// Control IDs
#define ID_LOGIN_EMAIL      1001
#define ID_LOGIN_PASSWORD   1002
#define ID_LOGIN_REMEMBER   1003
#define ID_LOGIN_BUTTON     1004
#define ID_SCRIPT_LIST      2001
#define ID_SCRIPT_TITLE     2002
#define ID_SCRIPT_INTERVAL  2003
#define ID_SCRIPT_EDITOR    2004
#define ID_BTN_NEW          2005
#define ID_BTN_SAVE         2006
#define ID_BTN_DELETE       2007
#define ID_BTN_TOGGLE       2008
#define ID_BTN_LOGOUT       2009
#define ID_OUTPUT_LOG       2010

// User structure
struct User {
    std::string email;
    std::string password;
};

// Script structure
struct LuaScript {
    int id;
    std::string title;
    std::string code;
    int intervalMs;
    bool active;
    std::atomic<bool> running;
    std::thread* timerThread;
    
    LuaScript() : id(0), intervalMs(1000), active(false), running(false), timerThread(nullptr) {}
};

// Main application class
class LuaDevTools {
public:
    static LuaDevTools& getInstance();
    
    bool initialize(HINSTANCE hInstance);
    void run();
    void shutdown();
    
    // Login
    bool login(const std::string& email, const std::string& password);
    void logout();
    bool isExpired();
    bool isLoggedIn() const { return m_loggedIn; }
    void saveCredentials(const std::string& email, const std::string& password);
    bool loadSavedCredentials(std::string& email, std::string& password);
    
    // Script CRUD
    int createScript(const std::string& title, const std::string& code, int intervalMs);
    bool updateScript(int id, const std::string& title, const std::string& code, int intervalMs);
    bool deleteScript(int id);
    LuaScript* getScript(int id);
    std::vector<LuaScript>& getScripts() { return m_scripts; }
    
    // Script execution
    bool toggleScript(int id);
    void executeScript(LuaScript* script);
    void stopAllScripts();
    
    // UI
    void showLoginWindow();
    void showMainWindow();
    void refreshScriptList();
    void loadScriptToEditor(int id);
    void appendLog(const std::string& message);
    
    // Getters
    HINSTANCE getHInstance() const { return m_hInstance; }
    HWND getLoginWindow() const { return m_hwndLogin; }
    HWND getMainWindow() const { return m_hwndMain; }
    std::string getCredentialsFilePath();
    
    // Public for window proc access
    int m_selectedScriptId;
    
private:
    LuaDevTools();
    ~LuaDevTools();
    
    void loadScriptsFromFile();
    void saveScriptsToFile();
    std::string getDataFilePath();
    
    // Hardcoded users
    std::vector<User> m_users;
    
    // State
    bool m_loggedIn;
    std::string m_currentUser;
    std::vector<LuaScript> m_scripts;
    int m_nextScriptId;
    
    // Windows
    HINSTANCE m_hInstance;
    HWND m_hwndLogin;
    HWND m_hwndMain;
    
    // Login controls
    HWND m_hwndEmailEdit;
    HWND m_hwndPasswordEdit;
    HWND m_hwndRememberCheck;
    
    // Main controls
    HWND m_hwndScriptList;
    HWND m_hwndTitleEdit;
    HWND m_hwndIntervalEdit;
    HWND m_hwndCodeEdit;
    HWND m_hwndOutputLog;
    
    // Lua state
    lua_State* m_luaState;
    std::mutex m_luaMutex;
    
    // GDI objects
    HBRUSH m_bgBrush;
    HBRUSH m_bgDarkerBrush;
    HBRUSH m_bgLighterBrush;
    HFONT m_defaultFont;
    HFONT m_codeFont;
};

// Window procedures
LRESULT CALLBACK LoginWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
LRESULT CALLBACK MainWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
LRESULT CALLBACK CodeEditSubclassProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam, UINT_PTR uIdSubclass, DWORD_PTR dwRefData);

#endif // LUA_DEV_TOOLS_H
