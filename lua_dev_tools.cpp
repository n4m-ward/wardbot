/*
 * Lua Dev Tools DLL - Main Implementation
 */

#include "lua_dev_tools.h"
#include <richedit.h>
#include <windowsx.h>

#pragma comment(lib, "comctl32.lib")

// Global instance
static WNDPROC g_originalEditProc = nullptr;

// Singleton implementation
LuaDevTools& LuaDevTools::getInstance() {
    static LuaDevTools instance;
    return instance;
}

LuaDevTools::LuaDevTools() 
    : m_loggedIn(false)
    , m_nextScriptId(1)
    , m_selectedScriptId(-1)
    , m_hInstance(nullptr)
    , m_hwndLogin(nullptr)
    , m_hwndMain(nullptr)
    , m_hwndEmailEdit(nullptr)
    , m_hwndPasswordEdit(nullptr)
    , m_hwndRememberCheck(nullptr)
    , m_hwndScriptList(nullptr)
    , m_hwndTitleEdit(nullptr)
    , m_hwndIntervalEdit(nullptr)
    , m_hwndCodeEdit(nullptr)
    , m_hwndOutputLog(nullptr)
    , m_luaState(nullptr)
    , m_bgBrush(nullptr)
    , m_bgDarkerBrush(nullptr)
    , m_bgLighterBrush(nullptr)
    , m_defaultFont(nullptr)
    , m_codeFont(nullptr)
{
    // Initialize hardcoded users
    m_users.push_back({"user@example.com", "admin123"});
    m_users.push_back({"dev@tibia.com", "dev123"});
    m_users.push_back({"admin@server.com", "adminpass"});
}

LuaDevTools::~LuaDevTools() {
    shutdown();
}

std::string LuaDevTools::getDataFilePath() {
    char path[MAX_PATH];
    GetModuleFileNameA(m_hInstance, path, MAX_PATH);
    std::string fullPath(path);
    size_t lastSlash = fullPath.find_last_of("\\/");
    if (lastSlash != std::string::npos) {
        fullPath = fullPath.substr(0, lastSlash + 1);
    }
    return fullPath + "lua_scripts.json";
}

std::string LuaDevTools::getCredentialsFilePath() {
    char path[MAX_PATH];
    GetModuleFileNameA(m_hInstance, path, MAX_PATH);
    std::string fullPath(path);
    size_t lastSlash = fullPath.find_last_of("\\/");
    if (lastSlash != std::string::npos) {
        fullPath = fullPath.substr(0, lastSlash + 1);
    }
    return fullPath + "credentials.json";
}

void LuaDevTools::loadScriptsFromFile() {
    json::Value data;
    if (json::loadFromFile(getDataFilePath(), data)) {
        if (data.contains("nextId")) {
            m_nextScriptId = data["nextId"].asInt();
        }
        if (data.contains("scripts") && data["scripts"].isArray()) {
            const json::Array& arr = data["scripts"].asArray();
            for (const auto& item : arr) {
                LuaScript script;
                script.id = item.asObject().at("id").asInt();
                script.title = item.asObject().at("title").asString();
                script.code = item.asObject().at("code").asString();
                script.intervalMs = item.asObject().at("intervalMs").asInt();
                script.active = false;
                script.running = false;
                script.timerThread = nullptr;
                m_scripts.push_back(script);
            }
        }
    }
}

void LuaDevTools::saveScriptsToFile() {
    json::Value data;
    data["nextId"] = m_nextScriptId;
    json::Array arr;
    for (const auto& script : m_scripts) {
        json::Object obj;
        obj["id"] = script.id;
        obj["title"] = script.title;
        obj["code"] = script.code;
        obj["intervalMs"] = script.intervalMs;
        arr.push_back(json::Value(obj));
    }
    data["scripts"] = arr;
    json::saveToFile(getDataFilePath(), data);
}

void LuaDevTools::saveCredentials(const std::string& email, const std::string& password) {
    json::Value data;
    data["email"] = email;
    data["password"] = password;
    json::saveToFile(getCredentialsFilePath(), data);
}

bool LuaDevTools::loadSavedCredentials(std::string& email, std::string& password) {
    json::Value data;
    if (json::loadFromFile(getCredentialsFilePath(), data)) {
        if (data.contains("email") && data.contains("password")) {
            email = data["email"].asString();
            password = data["password"].asString();
            return true;
        }
    }
    return false;
}

bool LuaDevTools::initialize(HINSTANCE hInstance) {
    m_hInstance = hInstance;
    
    // Initialize common controls
    INITCOMMONCONTROLSEX icex;
    icex.dwSize = sizeof(INITCOMMONCONTROLSEX);
    icex.dwICC = ICC_LISTVIEW_CLASSES | ICC_STANDARD_CLASSES;
    InitCommonControlsEx(&icex);
    
    // Create GDI objects
    m_bgBrush = CreateSolidBrush(COLOR_BG_DARK);
    m_bgDarkerBrush = CreateSolidBrush(COLOR_BG_DARKER);
    m_bgLighterBrush = CreateSolidBrush(COLOR_BG_LIGHTER);
    
    m_defaultFont = CreateFontA(14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, "Segoe UI");
    
    m_codeFont = CreateFontA(14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY, FIXED_PITCH | FF_MODERN, "Consolas");
    
    // Initialize Lua
    m_luaState = luaL_newstate();
    if (m_luaState) {
        luaL_openlibs(m_luaState);
    }
    
    // Load scripts from file
    loadScriptsFromFile();
    
    // Register window classes
    WNDCLASSEXA wcLogin = {0};
    wcLogin.cbSize = sizeof(WNDCLASSEXA);
    wcLogin.style = CS_HREDRAW | CS_VREDRAW;
    wcLogin.lpfnWndProc = LoginWndProc;
    wcLogin.hInstance = hInstance;
    wcLogin.hCursor = LoadCursor(NULL, IDC_ARROW);
    wcLogin.hbrBackground = m_bgBrush;
    wcLogin.lpszClassName = "LuaDevToolsLogin";
    RegisterClassExA(&wcLogin);
    
    WNDCLASSEXA wcMain = {0};
    wcMain.cbSize = sizeof(WNDCLASSEXA);
    wcMain.style = CS_HREDRAW | CS_VREDRAW;
    wcMain.lpfnWndProc = MainWndProc;
    wcMain.hInstance = hInstance;
    wcMain.hCursor = LoadCursor(NULL, IDC_ARROW);
    wcMain.hbrBackground = m_bgBrush;
    wcMain.lpszClassName = "LuaDevToolsMain";
    RegisterClassExA(&wcMain);
    
    return true;
}

void LuaDevTools::run() {
    showLoginWindow();
    
    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
}

void LuaDevTools::shutdown() {
    stopAllScripts();
    saveScriptsToFile();
    
    if (m_luaState) {
        lua_close(m_luaState);
        m_luaState = nullptr;
    }
    
    if (m_bgBrush) DeleteObject(m_bgBrush);
    if (m_bgDarkerBrush) DeleteObject(m_bgDarkerBrush);
    if (m_bgLighterBrush) DeleteObject(m_bgLighterBrush);
    if (m_defaultFont) DeleteObject(m_defaultFont);
    if (m_codeFont) DeleteObject(m_codeFont);
}

bool LuaDevTools::isExpired() {
    // Parse expiration date (DD/MM/YYYY)
    int expDay, expMonth, expYear;
    sscanf(EXPIRATION_DATE, "%d/%d/%d", &expDay, &expMonth, &expYear);
    
    // Get current date
    SYSTEMTIME st;
    GetLocalTime(&st);
    
    // Compare dates
    if (st.wYear > expYear) return true;
    if (st.wYear == expYear && st.wMonth > expMonth) return true;
    if (st.wYear == expYear && st.wMonth == expMonth && st.wDay >= expDay) return true;
    
    return false;
}

bool LuaDevTools::login(const std::string& email, const std::string& password) {
    // Check if DLL has expired
    if (isExpired()) {
        return false;
    }
    
    for (const auto& user : m_users) {
        if (user.email == email && user.password == password) {
            m_loggedIn = true;
            m_currentUser = email;
            return true;
        }
    }
    return false;
}

void LuaDevTools::logout() {
    stopAllScripts();
    m_loggedIn = false;
    m_currentUser.clear();
    m_selectedScriptId = -1;
}

int LuaDevTools::createScript(const std::string& title, const std::string& code, int intervalMs) {
    LuaScript script;
    script.id = m_nextScriptId++;
    script.title = title;
    script.code = code;
    script.intervalMs = intervalMs;
    script.active = false;
    script.running = false;
    script.timerThread = nullptr;
    m_scripts.push_back(script);
    saveScriptsToFile();
    return script.id;
}

bool LuaDevTools::updateScript(int id, const std::string& title, const std::string& code, int intervalMs) {
    for (auto& script : m_scripts) {
        if (script.id == id) {
            bool wasActive = script.active;
            if (wasActive) {
                toggleScript(id); // Stop it first
            }
            script.title = title;
            script.code = code;
            script.intervalMs = intervalMs;
            saveScriptsToFile();
            return true;
        }
    }
    return false;
}

bool LuaDevTools::deleteScript(int id) {
    for (auto it = m_scripts.begin(); it != m_scripts.end(); ++it) {
        if (it->id == id) {
            if (it->active) {
                it->running = false;
                if (it->timerThread && it->timerThread->joinable()) {
                    it->timerThread->join();
                    delete it->timerThread;
                }
            }
            m_scripts.erase(it);
            saveScriptsToFile();
            return true;
        }
    }
    return false;
}

LuaScript* LuaDevTools::getScript(int id) {
    for (auto& script : m_scripts) {
        if (script.id == id) {
            return &script;
        }
    }
    return nullptr;
}

bool LuaDevTools::toggleScript(int id) {
    LuaScript* script = getScript(id);
    if (!script) return false;
    
    if (script->active) {
        // Stop the script
        script->running = false;
        if (script->timerThread && script->timerThread->joinable()) {
            script->timerThread->join();
            delete script->timerThread;
            script->timerThread = nullptr;
        }
        script->active = false;
        appendLog("[STOPPED] " + script->title);
    } else {
        // Start the script
        script->active = true;
        script->running = true;
        script->timerThread = new std::thread([this, script]() {
            while (script->running) {
                executeScript(script);
                std::this_thread::sleep_for(std::chrono::milliseconds(script->intervalMs));
            }
        });
        appendLog("[STARTED] " + script->title + " (interval: " + std::to_string(script->intervalMs) + "ms)");
    }
    
    return true;
}

void LuaDevTools::executeScript(LuaScript* script) {
    if (!m_luaState || !script) return;
    
    std::lock_guard<std::mutex> lock(m_luaMutex);
    
    int error = luaL_dostring(m_luaState, script->code.c_str());
    if (error) {
        const char* errorMsg = lua_tostring(m_luaState, -1);
        std::string msg = "[ERROR] " + script->title + ": " + (errorMsg ? errorMsg : "Unknown error");
        appendLog(msg);
        lua_pop(m_luaState, 1);
    }
}

void LuaDevTools::stopAllScripts() {
    for (auto& script : m_scripts) {
        if (script.active) {
            script.running = false;
            if (script.timerThread && script.timerThread->joinable()) {
                script.timerThread->join();
                delete script.timerThread;
                script.timerThread = nullptr;
            }
            script.active = false;
        }
    }
}

void LuaDevTools::showLoginWindow() {
    int screenWidth = GetSystemMetrics(SM_CXSCREEN);
    int screenHeight = GetSystemMetrics(SM_CYSCREEN);
    int x = (screenWidth - LOGIN_WIDTH) / 2;
    int y = (screenHeight - LOGIN_HEIGHT) / 2;
    
    m_hwndLogin = CreateWindowExA(
        WS_EX_TOPMOST,
        "LuaDevToolsLogin",
        "Lua Dev Tools - Login",
        WS_POPUP | WS_CAPTION | WS_SYSMENU,
        x, y, LOGIN_WIDTH, LOGIN_HEIGHT,
        NULL, NULL, m_hInstance, NULL
    );
    
    // Title label
    HWND hwndTitle = CreateWindowExA(0, "STATIC", "Lua Dev Tools",
        WS_CHILD | WS_VISIBLE | SS_CENTER,
        0, 30, LOGIN_WIDTH, 30, m_hwndLogin, NULL, m_hInstance, NULL);
    SendMessage(hwndTitle, WM_SETFONT, (WPARAM)m_defaultFont, TRUE);
    
    // Email label
    HWND hwndEmailLabel = CreateWindowExA(0, "STATIC", "Email:",
        WS_CHILD | WS_VISIBLE,
        50, 80, 300, 20, m_hwndLogin, NULL, m_hInstance, NULL);
    SendMessage(hwndEmailLabel, WM_SETFONT, (WPARAM)m_defaultFont, TRUE);
    
    // Email edit
    m_hwndEmailEdit = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", "",
        WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,
        50, 100, 300, 25, m_hwndLogin, (HMENU)ID_LOGIN_EMAIL, m_hInstance, NULL);
    SendMessage(m_hwndEmailEdit, WM_SETFONT, (WPARAM)m_defaultFont, TRUE);
    
    // Password label
    HWND hwndPassLabel = CreateWindowExA(0, "STATIC", "Password:",
        WS_CHILD | WS_VISIBLE,
        50, 140, 300, 20, m_hwndLogin, NULL, m_hInstance, NULL);
    SendMessage(hwndPassLabel, WM_SETFONT, (WPARAM)m_defaultFont, TRUE);
    
    // Password edit
    m_hwndPasswordEdit = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", "",
        WS_CHILD | WS_VISIBLE | ES_PASSWORD | ES_AUTOHSCROLL,
        50, 160, 300, 25, m_hwndLogin, (HMENU)ID_LOGIN_PASSWORD, m_hInstance, NULL);
    SendMessage(m_hwndPasswordEdit, WM_SETFONT, (WPARAM)m_defaultFont, TRUE);
    
    // Remember checkbox
    m_hwndRememberCheck = CreateWindowExA(0, "BUTTON", "Remember me",
        WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX,
        50, 200, 300, 25, m_hwndLogin, (HMENU)ID_LOGIN_REMEMBER, m_hInstance, NULL);
    SendMessage(m_hwndRememberCheck, WM_SETFONT, (WPARAM)m_defaultFont, TRUE);
    
    // Login button
    HWND hwndLoginBtn = CreateWindowExA(0, "BUTTON", "Login",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        50, 250, 300, 35, m_hwndLogin, (HMENU)ID_LOGIN_BUTTON, m_hInstance, NULL);
    SendMessage(hwndLoginBtn, WM_SETFONT, (WPARAM)m_defaultFont, TRUE);
    
    // Load saved credentials
    std::string savedEmail, savedPassword;
    if (loadSavedCredentials(savedEmail, savedPassword)) {
        SetWindowTextA(m_hwndEmailEdit, savedEmail.c_str());
        SetWindowTextA(m_hwndPasswordEdit, savedPassword.c_str());
        SendMessage(m_hwndRememberCheck, BM_SETCHECK, BST_CHECKED, 0);
    }
    
    ShowWindow(m_hwndLogin, SW_SHOW);
    UpdateWindow(m_hwndLogin);
}

void LuaDevTools::showMainWindow() {
    if (m_hwndLogin) {
        DestroyWindow(m_hwndLogin);
        m_hwndLogin = nullptr;
    }
    
    int screenWidth = GetSystemMetrics(SM_CXSCREEN);
    int screenHeight = GetSystemMetrics(SM_CYSCREEN);
    int x = (screenWidth - WINDOW_WIDTH) / 2;
    int y = (screenHeight - WINDOW_HEIGHT) / 2;
    
    m_hwndMain = CreateWindowExA(
        WS_EX_TOPMOST,
        "LuaDevToolsMain",
        "Lua Dev Tools - Script Manager",
        WS_OVERLAPPEDWINDOW,
        x, y, WINDOW_WIDTH, WINDOW_HEIGHT,
        NULL, NULL, m_hInstance, NULL
    );
    
    // Left panel - Script list
    HWND hwndListLabel = CreateWindowExA(0, "STATIC", "Scripts:",
        WS_CHILD | WS_VISIBLE,
        10, 10, 250, 20, m_hwndMain, NULL, m_hInstance, NULL);
    SendMessage(hwndListLabel, WM_SETFONT, (WPARAM)m_defaultFont, TRUE);
    
    m_hwndScriptList = CreateWindowExA(WS_EX_CLIENTEDGE, WC_LISTVIEWA, "",
        WS_CHILD | WS_VISIBLE | LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS,
        10, 35, 250, 400, m_hwndMain, (HMENU)ID_SCRIPT_LIST, m_hInstance, NULL);
    SendMessage(m_hwndScriptList, WM_SETFONT, (WPARAM)m_defaultFont, TRUE);
    
    // Setup list columns
    LVCOLUMNA lvc = {0};
    lvc.mask = LVCF_TEXT | LVCF_WIDTH;
    lvc.cx = 140;
    lvc.pszText = (LPSTR)"Title";
    ListView_InsertColumn(m_hwndScriptList, 0, &lvc);
    
    lvc.cx = 50;
    lvc.pszText = (LPSTR)"Status";
    ListView_InsertColumn(m_hwndScriptList, 1, &lvc);
    
    lvc.cx = 50;
    lvc.pszText = (LPSTR)"Action";
    ListView_InsertColumn(m_hwndScriptList, 2, &lvc);
    
    // Buttons under list
    HWND hwndNewBtn = CreateWindowExA(0, "BUTTON", "New Script",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        10, 445, 80, 30, m_hwndMain, (HMENU)ID_BTN_NEW, m_hInstance, NULL);
    SendMessage(hwndNewBtn, WM_SETFONT, (WPARAM)m_defaultFont, TRUE);
    
    HWND hwndToggleBtn = CreateWindowExA(0, "BUTTON", "Toggle",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        95, 445, 80, 30, m_hwndMain, (HMENU)ID_BTN_TOGGLE, m_hInstance, NULL);
    SendMessage(hwndToggleBtn, WM_SETFONT, (WPARAM)m_defaultFont, TRUE);
    
    HWND hwndDeleteBtn = CreateWindowExA(0, "BUTTON", "Delete",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        180, 445, 80, 30, m_hwndMain, (HMENU)ID_BTN_DELETE, m_hInstance, NULL);
    SendMessage(hwndDeleteBtn, WM_SETFONT, (WPARAM)m_defaultFont, TRUE);
    
    // Right panel - Editor
    HWND hwndTitleLabel = CreateWindowExA(0, "STATIC", "Title:",
        WS_CHILD | WS_VISIBLE,
        280, 10, 50, 20, m_hwndMain, NULL, m_hInstance, NULL);
    SendMessage(hwndTitleLabel, WM_SETFONT, (WPARAM)m_defaultFont, TRUE);
    
    m_hwndTitleEdit = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", "",
        WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,
        330, 10, 300, 25, m_hwndMain, (HMENU)ID_SCRIPT_TITLE, m_hInstance, NULL);
    SendMessage(m_hwndTitleEdit, WM_SETFONT, (WPARAM)m_defaultFont, TRUE);
    
    HWND hwndIntervalLabel = CreateWindowExA(0, "STATIC", "Interval (ms):",
        WS_CHILD | WS_VISIBLE,
        650, 10, 90, 20, m_hwndMain, NULL, m_hInstance, NULL);
    SendMessage(hwndIntervalLabel, WM_SETFONT, (WPARAM)m_defaultFont, TRUE);
    
    m_hwndIntervalEdit = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", "1000",
        WS_CHILD | WS_VISIBLE | ES_NUMBER,
        745, 10, 80, 25, m_hwndMain, (HMENU)ID_SCRIPT_INTERVAL, m_hInstance, NULL);
    SendMessage(m_hwndIntervalEdit, WM_SETFONT, (WPARAM)m_defaultFont, TRUE);
    
    HWND hwndCodeLabel = CreateWindowExA(0, "STATIC", "Lua Code:",
        WS_CHILD | WS_VISIBLE,
        280, 45, 100, 20, m_hwndMain, NULL, m_hInstance, NULL);
    SendMessage(hwndCodeLabel, WM_SETFONT, (WPARAM)m_defaultFont, TRUE);
    
    m_hwndCodeEdit = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", "",
        WS_CHILD | WS_VISIBLE | WS_VSCROLL | WS_HSCROLL | 
        ES_MULTILINE | ES_AUTOVSCROLL | ES_AUTOHSCROLL | ES_WANTRETURN,
        280, 70, 590, 280, m_hwndMain, (HMENU)ID_SCRIPT_EDITOR, m_hInstance, NULL);
    SendMessage(m_hwndCodeEdit, WM_SETFONT, (WPARAM)m_codeFont, TRUE);
    
    // Subclass the code editor for tab handling
    SetWindowSubclass(m_hwndCodeEdit, CodeEditSubclassProc, 0, 0);
    
    // Save button
    HWND hwndSaveBtn = CreateWindowExA(0, "BUTTON", "Save Script",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        280, 360, 100, 30, m_hwndMain, (HMENU)ID_BTN_SAVE, m_hInstance, NULL);
    SendMessage(hwndSaveBtn, WM_SETFONT, (WPARAM)m_defaultFont, TRUE);
    
    // Output log
    HWND hwndLogLabel = CreateWindowExA(0, "STATIC", "Output Log:",
        WS_CHILD | WS_VISIBLE,
        280, 400, 100, 20, m_hwndMain, NULL, m_hInstance, NULL);
    SendMessage(hwndLogLabel, WM_SETFONT, (WPARAM)m_defaultFont, TRUE);
    
    m_hwndOutputLog = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", "",
        WS_CHILD | WS_VISIBLE | WS_VSCROLL | ES_MULTILINE | ES_AUTOVSCROLL | ES_READONLY,
        280, 425, 590, 150, m_hwndMain, (HMENU)ID_OUTPUT_LOG, m_hInstance, NULL);
    SendMessage(m_hwndOutputLog, WM_SETFONT, (WPARAM)m_codeFont, TRUE);
    
    // Logout button
    HWND hwndLogoutBtn = CreateWindowExA(0, "BUTTON", "Logout",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        10, 590, 80, 30, m_hwndMain, (HMENU)ID_BTN_LOGOUT, m_hInstance, NULL);
    SendMessage(hwndLogoutBtn, WM_SETFONT, (WPARAM)m_defaultFont, TRUE);
    
    // User info
    std::string userInfo = "Logged in as: " + m_currentUser;
    HWND hwndUserInfo = CreateWindowExA(0, "STATIC", userInfo.c_str(),
        WS_CHILD | WS_VISIBLE,
        100, 595, 300, 20, m_hwndMain, NULL, m_hInstance, NULL);
    SendMessage(hwndUserInfo, WM_SETFONT, (WPARAM)m_defaultFont, TRUE);
    
    refreshScriptList();
    
    ShowWindow(m_hwndMain, SW_SHOW);
    UpdateWindow(m_hwndMain);
}

void LuaDevTools::refreshScriptList() {
    if (!m_hwndScriptList) return;
    
    ListView_DeleteAllItems(m_hwndScriptList);
    
    int index = 0;
    for (const auto& script : m_scripts) {
        LVITEMA lvi = {0};
        lvi.mask = LVIF_TEXT | LVIF_PARAM;
        lvi.iItem = index;
        lvi.iSubItem = 0;
        lvi.pszText = (LPSTR)script.title.c_str();
        lvi.lParam = script.id;
        ListView_InsertItem(m_hwndScriptList, &lvi);
        
        ListView_SetItemText(m_hwndScriptList, index, 1, 
            (LPSTR)(script.active ? "ON" : "OFF"));
        ListView_SetItemText(m_hwndScriptList, index, 2, (LPSTR)"...");
        
        ++index;
    }
}

void LuaDevTools::loadScriptToEditor(int id) {
    LuaScript* script = getScript(id);
    if (!script) {
        m_selectedScriptId = -1;
        SetWindowTextA(m_hwndTitleEdit, "");
        SetWindowTextA(m_hwndIntervalEdit, "1000");
        SetWindowTextA(m_hwndCodeEdit, "");
        return;
    }
    
    m_selectedScriptId = id;
    SetWindowTextA(m_hwndTitleEdit, script->title.c_str());
    SetWindowTextA(m_hwndIntervalEdit, std::to_string(script->intervalMs).c_str());
    SetWindowTextA(m_hwndCodeEdit, script->code.c_str());
}

void LuaDevTools::appendLog(const std::string& message) {
    if (!m_hwndOutputLog) return;
    
    // Get current time
    SYSTEMTIME st;
    GetLocalTime(&st);
    char timeStr[32];
    sprintf_s(timeStr, "[%02d:%02d:%02d] ", st.wHour, st.wMinute, st.wSecond);
    
    std::string fullMsg = timeStr + message + "\r\n";
    
    // Append to log
    int len = GetWindowTextLengthA(m_hwndOutputLog);
    SendMessageA(m_hwndOutputLog, EM_SETSEL, len, len);
    SendMessageA(m_hwndOutputLog, EM_REPLACESEL, FALSE, (LPARAM)fullMsg.c_str());
    
    // Scroll to bottom
    SendMessageA(m_hwndOutputLog, EM_SCROLLCARET, 0, 0);
}

// Login window procedure
LRESULT CALLBACK LoginWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    LuaDevTools& app = LuaDevTools::getInstance();
    
    switch (msg) {
        case WM_CTLCOLORSTATIC:
        case WM_CTLCOLOREDIT:
        case WM_CTLCOLORBTN: {
            HDC hdc = (HDC)wParam;
            SetTextColor(hdc, COLOR_TEXT);
            SetBkColor(hdc, COLOR_BG_LIGHTER);
            static HBRUSH hBrush = CreateSolidBrush(COLOR_BG_LIGHTER);
            return (LRESULT)hBrush;
        }
        
        case WM_COMMAND:
            if (LOWORD(wParam) == ID_LOGIN_BUTTON) {
                char email[256], password[256];
                GetWindowTextA(GetDlgItem(hwnd, ID_LOGIN_EMAIL), email, 256);
                GetWindowTextA(GetDlgItem(hwnd, ID_LOGIN_PASSWORD), password, 256);
                
                if (app.login(email, password)) {
                    // Check if remember is checked
                    if (SendMessage(GetDlgItem(hwnd, ID_LOGIN_REMEMBER), BM_GETCHECK, 0, 0) == BST_CHECKED) {
                        app.saveCredentials(email, password);
                    } else {
                        // Delete saved credentials
                        DeleteFileA(app.getCredentialsFilePath().c_str());
                    }
                    app.showMainWindow();
                } else {
                    MessageBoxA(hwnd, "Invalid email or password!", "Login Failed", MB_OK | MB_ICONERROR);
                }
            }
            break;
        
        case WM_CLOSE:
            PostQuitMessage(0);
            break;
        
        default:
            return DefWindowProcA(hwnd, msg, wParam, lParam);
    }
    return 0;
}

// Main window procedure
LRESULT CALLBACK MainWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    LuaDevTools& app = LuaDevTools::getInstance();
    
    switch (msg) {
        case WM_CTLCOLORSTATIC: {
            HDC hdc = (HDC)wParam;
            SetTextColor(hdc, COLOR_TEXT);
            SetBkColor(hdc, COLOR_BG_DARK);
            static HBRUSH hBrush = CreateSolidBrush(COLOR_BG_DARK);
            return (LRESULT)hBrush;
        }
        
        case WM_CTLCOLOREDIT: {
            HDC hdc = (HDC)wParam;
            SetTextColor(hdc, COLOR_TEXT);
            SetBkColor(hdc, COLOR_BG_DARKER);
            static HBRUSH hBrush = CreateSolidBrush(COLOR_BG_DARKER);
            return (LRESULT)hBrush;
        }
        
        case WM_CTLCOLORLISTBOX: {
            HDC hdc = (HDC)wParam;
            SetTextColor(hdc, COLOR_TEXT);
            SetBkColor(hdc, COLOR_BG_DARKER);
            static HBRUSH hBrush = CreateSolidBrush(COLOR_BG_DARKER);
            return (LRESULT)hBrush;
        }
        
        case WM_NOTIFY: {
            NMHDR* nmhdr = (NMHDR*)lParam;
            if (nmhdr->idFrom == ID_SCRIPT_LIST) {
                if (nmhdr->code == LVN_ITEMCHANGED) {
                    NMLISTVIEW* nmlv = (NMLISTVIEW*)lParam;
                    if (nmlv->uNewState & LVIS_SELECTED) {
                        int id = (int)nmlv->lParam;
                        app.loadScriptToEditor(id);
                    }
                } else if (nmhdr->code == NM_CUSTOMDRAW) {
                    NMLVCUSTOMDRAW* lvcd = (NMLVCUSTOMDRAW*)lParam;
                    switch (lvcd->nmcd.dwDrawStage) {
                        case CDDS_PREPAINT:
                            return CDRF_NOTIFYITEMDRAW;
                        case CDDS_ITEMPREPAINT:
                            lvcd->clrText = COLOR_TEXT;
                            lvcd->clrTextBk = COLOR_BG_DARKER;
                            return CDRF_DODEFAULT;
                    }
                }
            }
            break;
        }
        
        case WM_COMMAND:
            switch (LOWORD(wParam)) {
                case ID_BTN_NEW: {
                    app.loadScriptToEditor(-1);
                    SetWindowTextA(GetDlgItem(hwnd, ID_SCRIPT_TITLE), "New Script");
                    SetWindowTextA(GetDlgItem(hwnd, ID_SCRIPT_INTERVAL), "1000");
                    SetWindowTextA(GetDlgItem(hwnd, ID_SCRIPT_EDITOR), "-- Enter your Lua code here\nprint(\"Hello from Lua!\")");
                    break;
                }
                
                case ID_BTN_SAVE: {
                    char title[256], interval[32], code[65536];
                    GetWindowTextA(GetDlgItem(hwnd, ID_SCRIPT_TITLE), title, 256);
                    GetWindowTextA(GetDlgItem(hwnd, ID_SCRIPT_INTERVAL), interval, 32);
                    GetWindowTextA(GetDlgItem(hwnd, ID_SCRIPT_EDITOR), code, 65536);
                    
                    int intervalMs = atoi(interval);
                    if (intervalMs < 100) intervalMs = 100;
                    
                    LuaScript* selected = app.getScript(app.m_selectedScriptId);
                    if (selected) {
                        app.updateScript(app.m_selectedScriptId, title, code, intervalMs);
                        app.appendLog("[SAVED] " + std::string(title));
                    } else {
                        int newId = app.createScript(title, code, intervalMs);
                        app.m_selectedScriptId = newId;
                        app.appendLog("[CREATED] " + std::string(title));
                    }
                    app.refreshScriptList();
                    break;
                }
                
                case ID_BTN_DELETE: {
                    if (app.m_selectedScriptId > 0) {
                        LuaScript* script = app.getScript(app.m_selectedScriptId);
                        if (script) {
                            std::string title = script->title;
                            if (MessageBoxA(hwnd, ("Delete script '" + title + "'?").c_str(), 
                                "Confirm Delete", MB_YESNO | MB_ICONQUESTION) == IDYES) {
                                app.deleteScript(app.m_selectedScriptId);
                                app.loadScriptToEditor(-1);
                                app.refreshScriptList();
                                app.appendLog("[DELETED] " + title);
                            }
                        }
                    }
                    break;
                }
                
                case ID_BTN_TOGGLE: {
                    if (app.m_selectedScriptId > 0) {
                        app.toggleScript(app.m_selectedScriptId);
                        app.refreshScriptList();
                    }
                    break;
                }
                
                case ID_BTN_LOGOUT: {
                    app.logout();
                    DestroyWindow(hwnd);
                    app.showLoginWindow();
                    break;
                }
            }
            break;
        
        case WM_CLOSE:
            app.shutdown();
            PostQuitMessage(0);
            break;
        
        default:
            return DefWindowProcA(hwnd, msg, wParam, lParam);
    }
    return 0;
}

// Code editor subclass for tab handling
LRESULT CALLBACK CodeEditSubclassProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam, 
                                       UINT_PTR uIdSubclass, DWORD_PTR dwRefData) {
    switch (msg) {
        case WM_KEYDOWN:
            if (wParam == VK_TAB) {
                DWORD start, end;
                SendMessage(hwnd, EM_GETSEL, (WPARAM)&start, (LPARAM)&end);
                
                if (GetKeyState(VK_SHIFT) & 0x8000) {
                    // Shift+Tab: Remove indentation
                    int len = GetWindowTextLengthA(hwnd);
                    char* buffer = new char[len + 1];
                    GetWindowTextA(hwnd, buffer, len + 1);
                    
                    // Find line start
                    int lineStart = start;
                    while (lineStart > 0 && buffer[lineStart - 1] != '\n') {
                        lineStart--;
                    }
                    
                    // Check if line starts with tab
                    if (buffer[lineStart] == '\t') {
                        SendMessage(hwnd, EM_SETSEL, lineStart, lineStart + 1);
                        SendMessage(hwnd, EM_REPLACESEL, TRUE, (LPARAM)"");
                        SendMessage(hwnd, EM_SETSEL, start - 1, start - 1);
                    }
                    
                    delete[] buffer;
                } else {
                    // Tab: Insert tab character
                    SendMessage(hwnd, EM_REPLACESEL, TRUE, (LPARAM)"\t");
                }
                return 0;
            }
            break;
        
        case WM_NCDESTROY:
            RemoveWindowSubclass(hwnd, CodeEditSubclassProc, uIdSubclass);
            break;
    }
    
    return DefSubclassProc(hwnd, msg, wParam, lParam);
}
