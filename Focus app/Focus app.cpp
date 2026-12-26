// ==============================================================================
// FOCUS PRO v3.0 - 144Hz Pure Direct2D Carousel, Schedule Lock & Focus Shield
// Native C++20 | Winsock2 Local Bridge | 2-Tier Emergency Safety | Dynamic Island
// ==============================================================================

#define _CRT_SECURE_NO_WARNINGS
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX

#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <windowsx.h>
#include <commctrl.h>
#include <dwmapi.h>
#include <mmsystem.h>
#include <shlwapi.h>
#include <shellapi.h>
#include <bcrypt.h>

#include <string>
#include <vector>
#include <unordered_map>
#include <chrono>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cassert>

#include "AppTypes.h"
#include "Quotes.h"
#include "Storage.h"
#include "LocalBridge.h"
#include "SafeBlocker.h"
#include "AmbientAudio.h"
#include "D2DHelpers.h"

#pragma comment(linker, "\"/manifestdependency:type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")
#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "dwmapi.lib")
#pragma comment(lib, "winmm.lib")
#pragma comment(lib, "shlwapi.lib")
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "advapi32.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "bcrypt.lib")

#ifndef DWMWA_USE_IMMERSIVE_DARK_MODE
#define DWMWA_USE_IMMERSIVE_DARK_MODE 20
#endif
#ifndef CREATE_WAITABLE_TIMER_HIGH_RESOLUTION
#define CREATE_WAITABLE_TIMER_HIGH_RESOLUTION 0x00000002
#endif

// ================= WINDOW DIMENSIONS (Logical DIPs) =================
constexpr float LOGICAL_W        = 760.0f;
constexpr float LOGICAL_H        = 620.0f;
constexpr float ISLAND_CANVAS_W  = 404.0f;
constexpr float ISLAND_CANVAS_H  = 148.0f;

// ================= TIMERS & HOTKEYS & MESSAGES =================
#define IDT_CLOCK_TIMER         2001
#define IDT_BLOCKER_TIMER       2003
#define IDT_ISLAND_ZORDER_TIMER 2004

#define HOTKEY_PAUSE_ID         3001
#define HOTKEY_PANIC_ID         3002
#define HOTKEY_ISLAND_ID        3003

#define WM_TRAYICON             (WM_USER + 200)
#define WM_RESTORE_EXISTING     (WM_USER + 205)
#define WM_BRIDGE_VIOLATION     (WM_USER + 206)
#define ID_TRAY_OPEN            4001
#define ID_TRAY_TOGGLE          4002
#define ID_TRAY_ISLAND          4003
#define ID_TRAY_PANIC           4004
#define ID_TRAY_AUTOSTART       4005
#define ID_TRAY_TECH_SAFE       4006
#define ID_TRAY_EMERGENCY       4007

// ================= HITBOX IDS =================
enum HitId : int {
    HIT_NONE = 0,
    HIT_TAB_0 = 2,
    HIT_TAB_1 = 3,
    HIT_TAB_2 = 4,
    HIT_TAB_3 = 6,
    HIT_BTN_ISLAND_TOGGLE = 5,

    // Tab 0
    HIT_MODE_POMODORO = 10,
    HIT_MODE_CONTINUOUS = 11,
    HIT_MODE_CUSTOM = 12,
    HIT_BTN_ACTIVE_TASK_DONE = 13,
    HIT_BTN_ACTIVE_TASK_GOTO = 14,
    HIT_BTN_START_PAUSE = 15,
    HIT_BTN_RESET = 16,
    HIT_BTN_BREATHE = 17,
    HIT_BTN_SOUND = 18,
    HIT_CUSTOM_MIN_MINUS = 19,
    HIT_CUSTOM_MIN_PLUS = 20,
    HIT_BTN_RANDOM_QUOTE = 21,
    HIT_CUSTOM_MIN_BOX = 22,

    // Tab 1
    HIT_BTN_CLEAR_DONE = 30,
    HIT_BTN_SAVE_TASKS = 31,
    HIT_BTN_ADD_TASK = 32,
    HIT_TOGGLE_ASK_ON_EXIT = 33,
    HIT_BTN_PREPARE_SHUTDOWN = 34,
    HIT_INPUT_TASK_BOX = 35,

    // Tab 2 (Schedules & Safety)
    HIT_SCH_START_MINUS = 80,
    HIT_SCH_START_BOX = 81,
    HIT_SCH_START_PLUS = 82,
    HIT_SCH_END_MINUS = 83,
    HIT_SCH_END_BOX = 84,
    HIT_SCH_END_PLUS = 85,
    HIT_SCH_ADD = 86,
    HIT_BTN_TECH_SAFE = 87,
    HIT_BTN_EMERGENCY_TIER2 = 88,
    HIT_BTN_OPEN_EXT_DIR = 89,
    HIT_SCH_COMMIT_NOW = 90,

    // Tab 3 (Blocker & Settings)
    HIT_BTN_OPEN_LOG = 40,
    HIT_SUBTAB_BLACKLIST = 41,
    HIT_SUBTAB_WHITELIST = 42,
    HIT_BTN_ADD_KW = 43,
    HIT_BTN_RESET_KW = 44,
    HIT_TOGGLE_AUTOSTART = 45,
    HIT_TOGGLE_MOTIVATION = 46,
    HIT_TOGGLE_STRICT = 47,
    HIT_TOGGLE_EYECARE = 48,
    HIT_BTN_PANIC_TAB3 = 49,
    HIT_INPUT_KW_BOX = 50,

    // Overlays
    HIT_STARTUP_START_NOW = 60,
    HIT_STARTUP_EDIT_TASKS = 61,
    HIT_EXIT_WRITE_PLAN = 62,
    HIT_EXIT_ISLAND_MODE = 63,
    HIT_EXIT_QUIT_NOW = 64,
    HIT_EXIT_CANCEL = 65,
    HIT_EMERG_INPUT_BOX = 66,
    HIT_EMERG_CONFIRM = 67,
    HIT_EMERG_CANCEL = 68,

    // Dynamic Island Hitboxes
    HIT_ISL_OPEN_APP = 70,
    HIT_ISL_TOGGLE_FOCUS = 71,
    HIT_ISL_RESET = 72,
    HIT_ISL_SOUND = 73,
    HIT_ISL_BREATHE = 74,
    HIT_ISL_TASK_DONE = 75,
    HIT_ISL_HIDE = 76,
    HIT_ISL_GRACE_ALLOW = 77,

    // Dynamic List Hitbox Ranges
    HIT_TASK_TOGGLE_BASE   = 1000,
    HIT_TASK_PIN_BASE      = 2000,
    HIT_TASK_DEL_BASE      = 3000,
    HIT_KW_DEL_BASE        = 4000,
    HIT_STARTUP_TASK_BASE  = 5000,
    HIT_SCH_DAY_BASE       = 6000,
    HIT_SCH_TOGGLE_BASE    = 6100,
    HIT_SCH_DEL_BASE       = 6200,
};

enum class AlertKind {
    None,
    Blocked,
    GraceWarning,
    Motivation,
    EyeCare,
    SessionComplete
};

struct HitItem {
    int id;
    D2D1_RECT_F rect;
};

// ================= GLOBAL APPLICATION STATE =================
HINSTANCE g_hInstance = NULL;
HWND g_hWnd = NULL;
HWND g_hIslandWnd = NULL;
UINT g_dpi = 96;
int g_targetRefreshHz = 144;

AppSettings g_settings;
DailyStats g_stats;
std::vector<std::wstring> g_blacklist;
std::vector<std::wstring> g_whitelist;
std::vector<TaskItem> g_tasks;
std::vector<ScheduleSlot> g_schedules;
ScheduleStatus g_schedStatus;
std::wstring g_currentQuote;
bool g_techSafeMode = false;
bool g_emergencyAuthorized = false;
bool g_startupSilent = false;
HANDLE g_singleInstanceMutex = NULL;

// Schedule Draft Composer & 15s Undo Grace before Hardcore Lock
int g_draftStartMin = 7 * 60 + 30;
int g_draftEndMin = 21 * 60 + 30;
uint8_t g_draftDayMask = 0x7F;
std::wstring g_draftStartText = L"07:30";
int g_draftStartCaret = 5;
bool g_draftStartFocused = false;
std::wstring g_draftEndText = L"21:30";
int g_draftEndCaret = 5;
bool g_draftEndFocused = false;
float g_draftCaretBlink = 0.0f;
ULONGLONG g_lockCommitDeadline = 0; // Non-zero during 15s undo grace after enabling a schedule

// Timer & Session State
bool g_isFocusing = false;
PomodoroState g_pomodoroState = PomodoroState::Work;
std::chrono::steady_clock::time_point g_sessionStartTime;
std::chrono::steady_clock::time_point g_lastTickTime;
int g_elapsedBeforePause = 0;
long long g_focusActiveRealMs = 0;
long long g_todaySecAccMs = 0;
int g_lastStatsSaveSec = 0;
int g_lastMotiSecTriggered = 0;
int g_lastEyeSecTriggered = 0;

// Windows Event Hook & Engines
HWINEVENTHOOK g_hHookFg = NULL;
HWINEVENTHOOK g_hHookTitle = NULL;
SafeBlocker::BlockerEngine g_blocker;
LocalBridge::BridgeServer g_bridge;
AmbientAudioEngine g_audio;
NOTIFYICONDATAW g_nid = {};
bool g_trayAdded = false;

// Direct2D Factories & Text Formats
ComPtr<ID2D1Factory> g_d2dFactory;
ComPtr<IDWriteFactory> g_dwriteFactory;
ComPtr<ID2D1StrokeStyle> g_roundStroke;
ComPtr<IDWriteTextFormat> g_fmtTitle, g_fmtNormal, g_fmtSmall, g_fmtBold;
ComPtr<IDWriteTextFormat> g_fmtCenterBold, g_fmtCenterSmall, g_fmtTimer, g_fmtIslandTimer, g_fmtQuote, g_fmtMono;

// Main Window Direct2D Target
ComPtr<ID2D1HwndRenderTarget> g_mainRT;
ComPtr<ID2D1SolidColorBrush> g_mainBrush;

// Dynamic Island Direct2D Memory DC Target
HDC g_islMemDC = NULL;
HBITMAP g_islDIB = NULL;
HBITMAP g_islOldBmp = NULL;
ComPtr<ID2D1DCRenderTarget> g_islRT;
ComPtr<ID2D1SolidColorBrush> g_islBrush;

// UI State
int g_currentTab = 0;
int g_prevTab = 0;
int g_keywordSubTab = 0;
bool g_isBreathing = false;
float g_breathCycleSec = 0.0f;
bool g_showStartupOverlay = false;
bool g_showExitOverlay = false;
bool g_showEmergencyOverlay = false;
std::chrono::steady_clock::time_point g_emergStart;
std::wstring g_emergChallenge;
std::wstring g_emergInput;
int g_emergCaret = 0;
float g_emergCaretBlink = 0.0f;
bool g_emergInputFocused = false;

// Direct2D High-Performance Native Text Input State
std::wstring g_inputTaskText;
int g_taskCaret = 0;
float g_caretBlink = 0.0f;
bool g_inputTaskFocused = false;

std::wstring g_inputKwText;
int g_kwCaret = 0;
float g_kwCaretBlink = 0.0f;
bool g_inputKwFocused = false;

// 90Hz Spring Physics Animation State
bool g_animActive = false;
bool g_forceMainRender = false;
bool g_forceIslRender = false;
std::chrono::steady_clock::time_point g_lastFrameTime;

// g_spTabPos is the unified physical slider (0.0f -> 1.0f -> 2.0f) that moves BOTH the tab nav pill AND the page carousel!
D2DUI::SpringFloat g_spTabPos;
D2DUI::SpringFloat g_spModeX;
D2DUI::SpringFloat g_spRingProgress;
D2DUI::SpringFloat g_spOverlayAlpha;
bool g_autoStartEnabled = false;
D2DUI::SpringFloat g_spAutoStart, g_spMoti, g_spStrict, g_spEye, g_spAskExit;
D2DUI::SpringFloat g_spScrollTasks, g_spScrollChips, g_spScrollSched;
float g_targetScrollTasksY = 0.0f, g_maxScrollTasksY = 0.0f;
float g_targetScrollChipsY = 0.0f, g_maxScrollChipsY = 0.0f;
float g_targetScrollSchedY = 0.0f, g_maxScrollSchedY = 0.0f;
float g_continuousSweepAngle = 0.0f;

std::vector<HitItem> g_hitItems;
std::unordered_map<int, float> g_hoverAlpha;
int g_hoverId = HIT_NONE;
int g_pressedId = HIT_NONE;
bool g_trackingMouse = false;

// Dynamic Island State & Springs
bool g_islandDocked = true;
bool g_islandHovered = false;
bool g_islandAlertActive = false;
bool g_islandDragging = false;
bool g_islandCustomPos = false;
int  g_islandCustomX = 0;
int  g_islandCustomY = 0;
RECT g_lastWorkRect = {};
AlertKind g_alertKind = AlertKind::None;
std::wstring g_alertTitle;
std::wstring g_alertBody;
std::chrono::steady_clock::time_point g_alertStartTime;
int g_alertDurationMs = 6000;

D2DUI::SpringFloat g_spIslW;
D2DUI::SpringFloat g_spIslH;
D2DUI::SpringFloat g_spIslR;
D2DUI::SpringFloat g_spIslYOffset;
D2DUI::SpringFloat g_spIslOpacity;
D2DUI::SpringFloat g_spIslPulse;
D2D1_RECT_F g_islandCurRect = D2D1::RectF(92, 6, 312, 42);
std::vector<HitItem> g_islHits;
std::unordered_map<int, float> g_islHoverAlpha;
int g_islHoverId = HIT_NONE;
int g_islPressedId = HIT_NONE;
bool g_islTrackingMouse = false;

// Grace Warning Pending Action
bool g_graceActive = false;
SafeBlocker::BlockEvaluation g_graceEval;
std::chrono::steady_clock::time_point g_graceStart;

// Forward Declarations
LRESULT CALLBACK MainWndProc(HWND, UINT, WPARAM, LPARAM);
LRESULT CALLBACK IslandWndProc(HWND, UINT, WPARAM, LPARAM);
void WakeAnimations();
void TriggerIslandAlert(AlertKind kind, const std::wstring& title, const std::wstring& body, int durationMs);
void SetIslandDocked(bool docked);
void RenderMainWindow();
void RenderIslandWindow();
void PanicEmergencyStop();
void ToggleAutoStart();
void SyncBridgePolicy();
void ToggleTechSafeMode();
void OpenEmergencyOverlay();

// ================= UTILITY HELPERS =================
inline int DipToPx(float dip, UINT dpi) {
    return MulDiv((int)roundf(dip), (int)dpi, 96);
}
inline float PxToDip(int px, UINT dpi) {
    return (float)px * 96.0f / (float)dpi;
}

int DetectTargetRefreshHz() {
    // Cap at 90 FPS to keep CPU/GPU usage low and tab switching smooth without DWM stutter.
    return 90;
}

void AddTrayIcon(HWND hwnd) {
    if (g_trayAdded) return;
    g_nid = {};
    g_nid.cbSize = sizeof(NOTIFYICONDATAW);
    g_nid.hWnd = hwnd;
    g_nid.uID = 1;
    g_nid.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP;
    g_nid.uCallbackMessage = WM_TRAYICON;
    g_nid.hIcon = LoadIconW(NULL, IDI_SHIELD);
    wcscpy_s(g_nid.szTip, L"Focus Pro - 144Hz Carousel & Dynamic Island");
    Shell_NotifyIconW(NIM_ADD, &g_nid);
    g_trayAdded = true;
}

void RemoveTrayIcon() {
    if (g_trayAdded) {
        Shell_NotifyIconW(NIM_DELETE, &g_nid);
        g_trayAdded = false;
    }
}

void RestoreMainWindow() {
    if (!g_hWnd) return;
    ShowWindow(g_hWnd, SW_RESTORE);
    SetForegroundWindow(g_hWnd);
    WakeAnimations();
}

void WakeAnimations() {
    g_animActive = true;
    g_forceMainRender = true;
    g_forceIslRender = true;
}

// ================= EMERGENCY PANIC STOP =================
void PanicEmergencyStop() {
    if (g_hHookFg) { UnhookWinEvent(g_hHookFg); g_hHookFg = NULL; }
    if (g_hHookTitle) { UnhookWinEvent(g_hHookTitle); g_hHookTitle = NULL; }

    g_audio.StopImmediate();
    SafeBlocker::EmergencyReleaseAllKeys();

    if (g_hWnd) {
        KillTimer(g_hWnd, IDT_CLOCK_TIMER);
        KillTimer(g_hWnd, IDT_BLOCKER_TIMER);
        UnregisterHotKey(g_hWnd, HOTKEY_PAUSE_ID);
        UnregisterHotKey(g_hWnd, HOTKEY_ISLAND_ID);
        UnregisterHotKey(g_hWnd, HOTKEY_PANIC_ID);
    }

    RemoveTrayIcon();
    g_bridge.Shutdown();
    g_blocker.Shutdown();

    Storage::SaveConfig(g_settings, g_stats);
    Storage::SaveTasks(g_tasks);
    Storage::SaveSchedules(g_schedules);
    Storage::SaveBlacklist(g_blacklist);
    Storage::SaveWhitelist(g_whitelist);

    PlaySound(TEXT("SystemHand"), NULL, SND_ALIAS | SND_ASYNC);

    if (g_hIslandWnd && IsWindow(g_hIslandWnd)) DestroyWindow(g_hIslandWnd);
    if (g_hWnd && IsWindow(g_hWnd)) DestroyWindow(g_hWnd);
    PostQuitMessage(0);
}

std::wstring GenerateEmergencyCode64() {
    static const wchar_t alphabet[] = L"ABCDEFGHJKLMNPQRSTUVWXYZabcdefghijkmnopqrstuvwxyz23456789";
    constexpr size_t N = sizeof(alphabet) / sizeof(alphabet[0]) - 1;
    unsigned char buf[64] = {};
    if (BCryptGenRandom(NULL, buf, sizeof(buf), BCRYPT_USE_SYSTEM_PREFERRED_RNG) != 0) {
        ULONGLONG seed = GetTickCount64() ^ ((ULONGLONG)GetCurrentProcessId() << 16);
        for (int i = 0; i < 64; ++i) {
            seed = seed * 6364136223846793005ULL + 1442695040888963407ULL;
            buf[i] = (unsigned char)(seed >> 32);
        }
    }
    std::wstring code;
    code.reserve(64);
    for (int i = 0; i < 64; ++i) code.push_back(alphabet[buf[i] % N]);
    return code;
}

bool IsHardcoreLockActive() {
    if (!g_schedStatus.locked || g_emergencyAuthorized) return false;
    if (g_lockCommitDeadline != 0 && GetTickCount64() < g_lockCommitDeadline) return false;
    return true;
}

bool ParseHHMMInput(const std::wstring& raw, int& outMinutes) {
    std::wstring s = SafeBlocker::TrimW(raw);
    if (s.empty()) return false;
    int h = -1, m = 0;
    size_t colon = s.find(L':');
    if (colon != std::wstring::npos) {
        std::wstring hs = SafeBlocker::TrimW(s.substr(0, colon));
        std::wstring ms = SafeBlocker::TrimW(s.substr(colon + 1));
        if (hs.empty() || ms.empty() || hs.size() > 2 || ms.size() > 2) return false;
        for (WCHAR c : hs) if (c < L'0' || c > L'9') return false;
        for (WCHAR c : ms) if (c < L'0' || c > L'9') return false;
        h = _wtoi(hs.c_str());
        m = _wtoi(ms.c_str());
    } else {
        if (s.size() > 4) return false;
        for (WCHAR c : s) if (c < L'0' || c > L'9') return false;
        if (s.size() <= 2) {
            h = _wtoi(s.c_str());
            m = 0;
        } else if (s.size() == 3) {
            h = s[0] - L'0';
            m = _wtoi(s.substr(1).c_str());
        } else {
            h = _wtoi(s.substr(0, 2).c_str());
            m = _wtoi(s.substr(2, 2).c_str());
        }
    }
    if (h < 0 || h > 23 || m < 0 || m > 59) return false;
    outMinutes = h * 60 + m;
    return true;
}

void CommitScheduleTimeInputs() {
    int parsed = 0;
    if (ParseHHMMInput(g_draftStartText, parsed)) g_draftStartMin = parsed;
    g_draftStartText = Storage::FormatMinutesHHMM(g_draftStartMin);
    g_draftStartCaret = (int)g_draftStartText.size();

    if (ParseHHMMInput(g_draftEndText, parsed)) g_draftEndMin = parsed;
    g_draftEndText = Storage::FormatMinutesHHMM(g_draftEndMin);
    g_draftEndCaret = (int)g_draftEndText.size();
}

void SyncBridgePolicy() {
    g_schedStatus = Storage::IsScheduleLockedNow(g_schedules);
    if (!g_schedStatus.locked) {
        g_lockCommitDeadline = 0;
    } else if (g_lockCommitDeadline != 0 && GetTickCount64() >= g_lockCommitDeadline) {
        g_lockCommitDeadline = 0;
    }
    bool hardcore = IsHardcoreLockActive();
    bool isWorkPhase = g_isFocusing && (g_settings.timerMode != TimerMode::Pomodoro || g_pomodoroState == PomodoroState::Work);
    bool effectiveLocked = !g_emergencyAuthorized && (hardcore || isWorkPhase);
    g_bridge.UpdatePolicySnapshot(
        effectiveLocked,
        hardcore,
        g_isFocusing,
        g_schedStatus.remainMinutes,
        g_techSafeMode,
        g_emergencyAuthorized,
        g_schedules,
        g_blacklist,
        g_whitelist
    );
}

void OpenEmergencyOverlay() {
    g_showStartupOverlay = false;
    g_showExitOverlay = false;
    g_showEmergencyOverlay = true;
    g_emergStart = std::chrono::steady_clock::now();
    g_emergChallenge = GenerateEmergencyCode64();
    g_emergInput.clear();
    g_emergCaret = 0;
    g_emergCaretBlink = 0.5f;
    g_emergInputFocused = false;
    RestoreMainWindow();
    WakeAnimations();
}

void CALLBACK WinEventProc(HWINEVENTHOOK, DWORD event, HWND hwnd, LONG idObject, LONG idChild, DWORD, DWORD);

void ToggleTechSafeMode() {
    g_techSafeMode = !g_techSafeMode;
    SafeBlocker::EmergencyReleaseAllKeys();
    if (g_techSafeMode) {
        if (g_hHookFg) { UnhookWinEvent(g_hHookFg); g_hHookFg = NULL; }
        if (g_hHookTitle) { UnhookWinEvent(g_hHookTitle); g_hHookTitle = NULL; }
        g_graceActive = false;
        SetIslandDocked(false);
        Storage::LogEvent(L"AN TOAN KY THUAT", L"Da BAT che do an toan ky thuat (ngat SendInput/hook/Island; Extension van khoa).");
    } else {
        if (!g_hHookFg) g_hHookFg = SetWinEventHook(EVENT_SYSTEM_FOREGROUND, EVENT_SYSTEM_FOREGROUND, NULL, WinEventProc, 0, 0, WINEVENT_OUTOFCONTEXT | WINEVENT_SKIPOWNPROCESS);
        if (!g_hHookTitle) g_hHookTitle = SetWinEventHook(EVENT_OBJECT_NAMECHANGE, EVENT_OBJECT_NAMECHANGE, NULL, WinEventProc, 0, 0, WINEVENT_OUTOFCONTEXT | WINEVENT_SKIPOWNPROCESS);
        SetIslandDocked(true);
        Storage::LogEvent(L"AN TOAN KY THUAT", L"Da TAT che do an toan ky thuat (bat lai bao ve Windows).");
    }
    SyncBridgePolicy();
    WakeAnimations();
}

// ================= DIRECT2D INITIALIZATION =================
bool InitD2DFactories() {
    if (FAILED(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, g_d2dFactory.GetAddressOf()))) return false;
    if (FAILED(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory), &g_dwriteFactory))) return false;

    D2D1_STROKE_STYLE_PROPERTIES sp = D2D1::StrokeStyleProperties(D2D1_CAP_STYLE_ROUND, D2D1_CAP_STYLE_ROUND, D2D1_CAP_STYLE_ROUND, D2D1_LINE_JOIN_ROUND, 10.0f, D2D1_DASH_STYLE_SOLID, 0.0f);
    g_d2dFactory->CreateStrokeStyle(sp, nullptr, 0, &g_roundStroke);

    auto makeFmt = [&](LPCWSTR font, float size, DWRITE_FONT_WEIGHT weight, DWRITE_TEXT_ALIGNMENT align, DWRITE_PARAGRAPH_ALIGNMENT palign, ComPtr<IDWriteTextFormat>& out) {
        g_dwriteFactory->CreateTextFormat(font, NULL, weight, DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL, size, L"vi-vn", &out);
        if (out) {
            out->SetTextAlignment(align);
            out->SetParagraphAlignment(palign);
        }
    };

    makeFmt(L"Segoe UI", 21.0f, DWRITE_FONT_WEIGHT_BOLD,      DWRITE_TEXT_ALIGNMENT_LEADING,  DWRITE_PARAGRAPH_ALIGNMENT_CENTER, g_fmtTitle);
    makeFmt(L"Segoe UI", 13.5f, DWRITE_FONT_WEIGHT_NORMAL,    DWRITE_TEXT_ALIGNMENT_LEADING,  DWRITE_PARAGRAPH_ALIGNMENT_CENTER, g_fmtNormal);
    makeFmt(L"Segoe UI", 12.0f, DWRITE_FONT_WEIGHT_NORMAL,    DWRITE_TEXT_ALIGNMENT_LEADING,  DWRITE_PARAGRAPH_ALIGNMENT_CENTER, g_fmtSmall);
    makeFmt(L"Segoe UI", 13.5f, DWRITE_FONT_WEIGHT_SEMI_BOLD, DWRITE_TEXT_ALIGNMENT_LEADING,  DWRITE_PARAGRAPH_ALIGNMENT_CENTER, g_fmtBold);
    makeFmt(L"Segoe UI", 13.5f, DWRITE_FONT_WEIGHT_SEMI_BOLD, DWRITE_TEXT_ALIGNMENT_CENTER,   DWRITE_PARAGRAPH_ALIGNMENT_CENTER, g_fmtCenterBold);
    makeFmt(L"Segoe UI", 12.0f, DWRITE_FONT_WEIGHT_NORMAL,    DWRITE_TEXT_ALIGNMENT_CENTER,   DWRITE_PARAGRAPH_ALIGNMENT_CENTER, g_fmtCenterSmall);
    makeFmt(L"Segoe UI", 48.0f, DWRITE_FONT_WEIGHT_BOLD,      DWRITE_TEXT_ALIGNMENT_CENTER,   DWRITE_PARAGRAPH_ALIGNMENT_CENTER, g_fmtTimer);
    makeFmt(L"Segoe UI", 20.0f, DWRITE_FONT_WEIGHT_BOLD,      DWRITE_TEXT_ALIGNMENT_CENTER,   DWRITE_PARAGRAPH_ALIGNMENT_CENTER, g_fmtIslandTimer);
    makeFmt(L"Segoe UI", 13.0f, DWRITE_FONT_WEIGHT_NORMAL,    DWRITE_TEXT_ALIGNMENT_LEADING,  DWRITE_PARAGRAPH_ALIGNMENT_CENTER, g_fmtQuote);
    makeFmt(L"Consolas", 13.5f, DWRITE_FONT_WEIGHT_BOLD,      DWRITE_TEXT_ALIGNMENT_CENTER,   DWRITE_PARAGRAPH_ALIGNMENT_CENTER, g_fmtMono);
    return true;
}

void EnsureMainRenderTarget() {
    if (g_mainRT) return;
    RECT rc;
    GetClientRect(g_hWnd, &rc);
    D2D1_RENDER_TARGET_PROPERTIES props = D2D1::RenderTargetProperties();
    props.dpiX = (float)g_dpi;
    props.dpiY = (float)g_dpi;
    D2D1_HWND_RENDER_TARGET_PROPERTIES hwndProps = D2D1::HwndRenderTargetProperties(
        g_hWnd,
        D2D1::SizeU(rc.right - rc.left, rc.bottom - rc.top),
        D2D1_PRESENT_OPTIONS_IMMEDIATELY
    );
    if (SUCCEEDED(g_d2dFactory->CreateHwndRenderTarget(props, hwndProps, &g_mainRT))) {
        g_mainRT->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_CLEARTYPE);
        g_mainRT->CreateSolidColorBrush(D2DUI::COL_TEXT, &g_mainBrush);
    }
}

void EnsureIslandResources() {
    if (g_islRT && g_islMemDC && g_islDIB) return;
    int pw = DipToPx(ISLAND_CANVAS_W, g_dpi);
    int ph = DipToPx(ISLAND_CANVAS_H, g_dpi);

    BITMAPINFO bmi = {};
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = pw;
    bmi.bmiHeader.biHeight = -ph;
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;

    void* bits = nullptr;
    g_islMemDC = CreateCompatibleDC(NULL);
    g_islDIB = CreateDIBSection(g_islMemDC, &bmi, DIB_RGB_COLORS, &bits, NULL, 0);
    if (g_islMemDC && g_islDIB) {
        g_islOldBmp = (HBITMAP)SelectObject(g_islMemDC, g_islDIB);
        RECT rc = { 0, 0, pw, ph };
        D2D1_RENDER_TARGET_PROPERTIES props = D2D1::RenderTargetProperties(
            D2D1_RENDER_TARGET_TYPE_DEFAULT,
            D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED),
            (float)g_dpi, (float)g_dpi
        );
        if (SUCCEEDED(g_d2dFactory->CreateDCRenderTarget(&props, &g_islRT)) && SUCCEEDED(g_islRT->BindDC(g_islMemDC, &rc))) {
            g_islRT->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE);
            g_islRT->CreateSolidColorBrush(D2DUI::COL_TEXT, &g_islBrush);
        }
    }
}

void CleanupIslandResources() {
    g_islBrush.Reset();
    g_islRT.Reset();
    if (g_islMemDC) {
        if (g_islOldBmp) SelectObject(g_islMemDC, g_islOldBmp);
        if (g_islDIB) DeleteObject(g_islDIB);
        DeleteDC(g_islMemDC);
    }
    g_islOldBmp = NULL;
    g_islDIB = NULL;
    g_islMemDC = NULL;
}

// ================= CORE TIMER & FOCUS ACTIONS =================
int GetCurrentTargetSeconds() {
    if (g_settings.timerMode == TimerMode::Pomodoro) {
        return (g_pomodoroState == PomodoroState::Work ? g_settings.pomodoroWorkMinutes : g_settings.pomodoroBreakMinutes) * 60;
    } else if (g_settings.timerMode == TimerMode::Custom) {
        return (std::max)(1, g_settings.customMinutes) * 60;
    }
    return 3600;
}

int GetCurrentElapsedSeconds() {
    int el = g_elapsedBeforePause;
    if (g_isFocusing) {
        auto now = std::chrono::steady_clock::now();
        el += (int)std::chrono::duration_cast<std::chrono::seconds>(now - g_sessionStartTime).count();
    }
    return el;
}

float ComputeTargetRingProgress() {
    if (g_settings.timerMode == TimerMode::Continuous) return 1.0f;
    int target = GetCurrentTargetSeconds();
    if (target <= 0) return 0.0f;
    float remain = (float)(target - GetCurrentElapsedSeconds());
    return std::clamp(remain / (float)target, 0.0f, 1.0f);
}

void ResetTimer() {
    g_sessionStartTime = std::chrono::steady_clock::now();
    g_elapsedBeforePause = 0;
    g_pomodoroState = PomodoroState::Work;
    WakeAnimations();
}

void ToggleFocus() {
    g_isFocusing = !g_isFocusing;
    auto now = std::chrono::steady_clock::now();
    g_lastTickTime = now;

    if (g_isFocusing) {
        g_sessionStartTime = now;
        if (g_settings.ambientSound != AmbientSoundType::None) {
            g_audio.SetMode(g_settings.ambientSound, g_settings.ambientVolume);
        }
        PlaySound(TEXT("SystemAsterisk"), NULL, SND_ALIAS | SND_ASYNC);
    } else {
        int curElapsed = (int)std::chrono::duration_cast<std::chrono::seconds>(now - g_sessionStartTime).count();
        g_elapsedBeforePause += curElapsed;
        g_audio.SetMode(AmbientSoundType::None, g_settings.ambientVolume);
        SafeBlocker::EmergencyReleaseAllKeys();
    }

    g_spIslPulse.velocity = 8.0f;
    SyncBridgePolicy();
    WakeAnimations();
}

void CycleAmbientSound() {
    int next = ((int)g_settings.ambientSound + 1) % 4;
    g_settings.ambientSound = static_cast<AmbientSoundType>(next);
    g_audio.SetMode(g_settings.ambientSound, g_settings.ambientVolume);
    Storage::SaveConfig(g_settings, g_stats);
    WakeAnimations();
}

void SwitchTab(int newTab) {
    if (newTab < 0 || newTab > 3 || newTab == g_currentTab) return;
    g_prevTab = g_currentTab;
    g_currentTab = newTab;
    g_inputTaskFocused = false;
    g_inputKwFocused = false;
    g_emergInputFocused = false;
    if (g_draftStartFocused || g_draftEndFocused) CommitScheduleTimeInputs();
    g_draftStartFocused = false;
    g_draftEndFocused = false;
    WakeAnimations();
}

// ================= DYNAMIC ISLAND CONTROLS & ALERTS =================
void ComputeSafeIslandWorkBounds(POINT refPt, int pw, RECT& outWork, POINT& outDefaultPos) {
    HMONITOR hMon = MonitorFromPoint(refPt, MONITOR_DEFAULTTOPRIMARY);
    MONITORINFO mi = { sizeof(mi) };
    if (GetMonitorInfoW(hMon, &mi)) {
        outWork = mi.rcWork;
        APPBARDATA abd = { sizeof(abd) };
        UINT_PTR tbState = SHAppBarMessage(ABM_GETSTATE, &abd);
        bool isAutoHide = (tbState & ABS_AUTOHIDE) != 0;
        if (!isAutoHide) {
            HWND hTray = FindWindowW(L"Shell_TrayWnd", NULL);
            if (hTray && IsWindowVisible(hTray)) {
                RECT tr = {};
                if (GetWindowRect(hTray, &tr)) {
                    int monW = mi.rcMonitor.right - mi.rcMonitor.left;
                    if (tr.left >= mi.rcMonitor.left - 16 && tr.right <= mi.rcMonitor.right + 16 &&
                        tr.top <= mi.rcMonitor.top + 4 && tr.bottom > outWork.top &&
                        tr.bottom < mi.rcMonitor.top + DipToPx(160.0f, g_dpi) &&
                        (tr.right - tr.left) > monW / 2) {
                        outWork.top = tr.bottom;
                    }
                }
            }
        }
    } else {
        SystemParametersInfoW(SPI_GETWORKAREA, 0, &outWork, 0);
    }

    int workW = outWork.right - outWork.left;
    outDefaultPos.x = outWork.left + (workW - pw) / 2;
    outDefaultPos.y = outWork.top + DipToPx(2.0f, g_dpi);
}

void ClampIslandCustomPos(int pw) {
    RECT work = {};
    POINT defPos = {};
    POINT ref = { g_islandCustomX + pw / 2, g_islandCustomY + DipToPx(24.0f, g_dpi) };
    ComputeSafeIslandWorkBounds(ref, pw, work, defPos);
    int minX = work.left - DipToPx(60.0f, g_dpi);
    int maxX = work.right - pw + DipToPx(60.0f, g_dpi);
    int minY = work.top;
    int maxY = work.bottom - DipToPx(52.0f, g_dpi);
    if (maxX < minX) maxX = minX;
    if (maxY < minY) maxY = minY;
    g_islandCustomX = std::clamp(g_islandCustomX, minX, maxX);
    g_islandCustomY = std::clamp(g_islandCustomY, minY, maxY);
}

bool IsTaskbarAboveIsland() {
    if (!g_hIslandWnd || !IsWindowVisible(g_hIslandWnd)) return false;
    HWND prev = GetWindow(g_hIslandWnd, GW_HWNDPREV);
    WCHAR cls[64] = {};
    for (int i = 0; prev && i < 48; ++i) {
        if (IsWindowVisible(prev) && GetClassNameW(prev, cls, 64) > 0) {
            if (wcscmp(cls, L"Shell_TrayWnd") == 0 || wcscmp(cls, L"Shell_SecondaryTrayWnd") == 0) {
                return true;
            }
        }
        prev = GetWindow(prev, GW_HWNDPREV);
    }
    return false;
}

void ReassertIslandTopmost() {
    if (!g_hIslandWnd || !IsWindow(g_hIslandWnd) || !IsWindowVisible(g_hIslandWnd) || g_islandDragging) return;
    SetWindowPos(g_hIslandWnd, HWND_TOPMOST, 0, 0, 0, 0,
                 SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_NOOWNERZORDER);
}

void PositionIslandWindow() {
    if (!g_hIslandWnd) return;
    int pw = DipToPx(ISLAND_CANVAS_W, g_dpi);
    int ph = DipToPx(ISLAND_CANVAS_H, g_dpi);
    RECT work = {};
    POINT defPos = {};
    ComputeSafeIslandWorkBounds(POINT{ 0, 0 }, pw, work, defPos);
    g_lastWorkRect = work;

    int x = defPos.x;
    int y = defPos.y;
    if (g_islandCustomPos) {
        ClampIslandCustomPos(pw);
        x = g_islandCustomX;
        y = g_islandCustomY;
    }
    SetWindowPos(g_hIslandWnd, HWND_TOPMOST, x, y, pw, ph, SWP_NOACTIVATE | SWP_NOSIZE | SWP_NOOWNERZORDER);
}

void EnsureIslandWindowVisible() {
    if (!g_hIslandWnd || !IsWindow(g_hIslandWnd)) {
        int pw = DipToPx(ISLAND_CANVAS_W, g_dpi);
        int ph = DipToPx(ISLAND_CANVAS_H, g_dpi);
        RECT work = {};
        POINT defPos = {};
        ComputeSafeIslandWorkBounds(POINT{ 0, 0 }, pw, work, defPos);
        g_lastWorkRect = work;

        int x = defPos.x;
        int y = defPos.y;
        if (g_islandCustomPos) {
            ClampIslandCustomPos(pw);
            x = g_islandCustomX;
            y = g_islandCustomY;
        }
        g_hIslandWnd = CreateWindowExW(
            WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_LAYERED | WS_EX_NOACTIVATE,
            L"FocusIslandClass", L"Focus Dynamic Island",
            WS_POPUP, x, y, pw, ph, NULL, NULL, g_hInstance, NULL
        );
    }
    if (!IsWindowVisible(g_hIslandWnd)) {
        PositionIslandWindow();
        ShowWindow(g_hIslandWnd, SW_SHOWNOACTIVATE);
    } else {
        ReassertIslandTopmost();
    }
}

void SetIslandDocked(bool docked) {
    g_islandDocked = docked;
    if (docked) {
        EnsureIslandWindowVisible();
    }
    WakeAnimations();
}

void TriggerIslandAlert(AlertKind kind, const std::wstring& title, const std::wstring& body, int durationMs) {
    g_alertKind = kind;
    g_alertTitle = title;
    g_alertBody = body;
    g_alertDurationMs = durationMs;
    g_alertStartTime = std::chrono::steady_clock::now();
    g_islandAlertActive = true;
    g_spIslPulse.velocity = 10.0f;

    EnsureIslandWindowVisible();
    WakeAnimations();

    if (kind == AlertKind::Motivation || kind == AlertKind::EyeCare || kind == AlertKind::SessionComplete) {
        PlaySound(TEXT("SystemAsterisk"), NULL, SND_ALIAS | SND_ASYNC);
    }
}

void ToggleAutoStart() {
    bool newState = !g_autoStartEnabled;
    if (Storage::SetAutoStart(newState)) {
        g_autoStartEnabled = Storage::IsAutoStartEnabled();
        if (g_autoStartEnabled) {
            TriggerIslandAlert(AlertKind::SessionComplete, L"🪟 Khởi động cùng Windows 11: BẬT", L"Focus Pro sẽ tự động khởi động cùng Windows 11.", 4000);
            PlaySound(TEXT("SystemAsterisk"), NULL, SND_ALIAS | SND_ASYNC);
        } else {
            TriggerIslandAlert(AlertKind::Motivation, L"🪟 Khởi động cùng Windows 11: TẮT", L"Đã hủy tự khởi động cùng Windows 11.", 3500);
            PlaySound(TEXT("SystemHand"), NULL, SND_ALIAS | SND_ASYNC);
        }
        WakeAnimations();
    }
}

void EvaluateDistractionNow() {
    if (g_techSafeMode || g_emergencyAuthorized) return;
    bool inSched = IsHardcoreLockActive();
    bool isWorkPhase = g_isFocusing && (g_settings.timerMode != TimerMode::Pomodoro || g_pomodoroState == PomodoroState::Work);
    bool shouldBlock = inSched || isWorkPhase;
    if (!shouldBlock) return;

    ULONGLONG lastBeatMs = 9999999ULL, titleAgeMs = 9999999ULL;
    std::wstring extTitle;
    bool extWorkProfile = false;
    g_bridge.GetExtensionHealth(lastBeatMs, extTitle, titleAgeMs, extWorkProfile);
    bool extAlive = (lastBeatMs < 75000);

    SafeBlocker::BlockEvaluation ev = g_blocker.EvaluateForegroundWindow(g_hWnd, g_hIslandWnd, inSched, extAlive, extTitle, titleAgeMs, extWorkProfile);
    if (!ev.matched) {
        if (g_graceActive) {
            g_graceActive = false;
            if (g_islandAlertActive && g_alertKind == AlertKind::GraceWarning) {
                g_islandAlertActive = false;
                WakeAnimations();
            }
        }
        return;
    }

    // Trong Khung Giờ Khóa cứng: luôn chặn tức thì (không cho 3s grace / Tha 5 phút)
    if (g_settings.strictBlock || inSched) {
        if (g_blocker.DispatchBlock(ev, g_settings.totalViolations + 1)) {
            g_settings.totalViolations++;
            TriggerIslandAlert(AlertKind::Blocked, L"🛡️ Đã chặn sao nhãng", L"Đã đóng: \"" + ev.matchedKeyword + L"\". Tập trung nhé!", 3500);
            WakeAnimations();
        }
    } else {
        if (!g_graceActive) {
            g_graceActive = true;
            g_graceStart = std::chrono::steady_clock::now();
            g_graceEval = ev;
            TriggerIslandAlert(AlertKind::GraceWarning, L"⚠️ Cảnh báo sao nhãng (3s)", L"Phát hiện \"" + ev.matchedKeyword + L"\". Tự đóng sau 3 giây...", 3400);
        }
    }
}

void CALLBACK WinEventProc(HWINEVENTHOOK, DWORD event, HWND hwnd, LONG idObject, LONG idChild, DWORD, DWORD) {
    if (idObject != OBJID_WINDOW || idChild != CHILDID_SELF) return;
    if (event == EVENT_SYSTEM_FOREGROUND && g_hIslandWnd && IsWindowVisible(g_hIslandWnd) && !g_islandDragging) {
        WCHAR cls[64] = {};
        GetClassNameW(hwnd, cls, 64);
        if (wcscmp(cls, L"Windows.UI.Core.CoreWindow") != 0) {
            ReassertIslandTopmost();
            if (wcscmp(cls, L"Shell_TrayWnd") == 0 || wcscmp(cls, L"Shell_SecondaryTrayWnd") == 0) {
                if (g_hWnd) SetTimer(g_hWnd, IDT_ISLAND_ZORDER_TIMER, 120, NULL);
            }
        }
    }
    if (g_techSafeMode || (!g_isFocusing && !IsHardcoreLockActive())) return;
    if (hwnd != GetForegroundWindow()) return;
    EvaluateDistractionNow();
}

// ================= 90Hz SPRING PHYSICS ENGINE =================
bool StepAllAnimations(float dt, bool& outMainDirty, bool& outIslDirty) {
    bool moving = false;
    bool islMoving = false;

    // 1. Snappy tab indicator pill spring (single-page render eliminates dual-page carousel overdraw)
    moving |= g_spTabPos.Step((float)g_currentTab, 420.0f, 42.0f, dt);

    // Smooth Glowing Caret Blinking
    if (g_inputTaskFocused) {
        g_caretBlink = fmodf(g_caretBlink + dt * 2.8f, 2.0f);
        moving = true;
    }
    if (g_inputKwFocused) {
        g_kwCaretBlink = fmodf(g_kwCaretBlink + dt * 2.8f, 2.0f);
        moving = true;
    }
    if (g_emergInputFocused) {
        g_emergCaretBlink = fmodf(g_emergCaretBlink + dt * 2.8f, 2.0f);
        moving = true;
    }
    if (g_draftStartFocused || g_draftEndFocused) {
        g_draftCaretBlink = fmodf(g_draftCaretBlink + dt * 2.8f, 2.0f);
        moving = true;
    }
    if (g_lockCommitDeadline != 0) {
        if (GetTickCount64() < g_lockCommitDeadline) moving = true;
    }

    int modeIdx = (g_settings.timerMode == TimerMode::Pomodoro) ? 0 : (g_settings.timerMode == TimerMode::Continuous ? 1 : 2);
    moving |= g_spModeX.Step(166.0f + modeIdx * 142.0f, 460.0f, 40.0f, dt);
    bool ringMoved = g_spRingProgress.Step(ComputeTargetRingProgress(), 220.0f, 26.0f, dt);
    moving |= ringMoved;
    islMoving |= ringMoved;
    moving |= g_spOverlayAlpha.Step((g_showStartupOverlay || g_showExitOverlay || g_showEmergencyOverlay) ? 1.0f : 0.0f, 380.0f, 38.0f, dt);

    moving |= g_spAutoStart.Step(g_autoStartEnabled ? 1.0f : 0.0f, 480.0f, 38.0f, dt);
    moving |= g_spMoti.Step(g_settings.motivationEnabled ? 1.0f : 0.0f, 480.0f, 38.0f, dt);
    moving |= g_spStrict.Step(g_settings.strictBlock ? 1.0f : 0.0f, 480.0f, 38.0f, dt);
    moving |= g_spEye.Step(g_settings.eyeCareEnabled ? 1.0f : 0.0f, 480.0f, 38.0f, dt);
    moving |= g_spAskExit.Step(g_settings.askTasksOnExit ? 1.0f : 0.0f, 480.0f, 38.0f, dt);

    moving |= g_spScrollTasks.Step(g_targetScrollTasksY, 420.0f, 40.0f, dt);
    moving |= g_spScrollChips.Step(g_targetScrollChipsY, 420.0f, 40.0f, dt);
    moving |= g_spScrollSched.Step(g_targetScrollSchedY, 420.0f, 40.0f, dt);

    if (g_showEmergencyOverlay) {
        moving = true; // Keep 180s countdown ticking smoothly
    }

    for (auto& kv : g_hoverAlpha) {
        float target = (kv.first == g_hoverId) ? 1.0f : 0.0f;
        float diff = target - kv.second;
        if (fabsf(diff) > 0.002f) {
            kv.second += diff * (std::min)(1.0f, 18.0f * dt);
            moving = true;
        } else {
            kv.second = target;
        }
    }

    if (g_isBreathing) {
        g_breathCycleSec = fmodf(g_breathCycleSec + dt, 19.0f);
        moving = true;
        islMoving = true;
    } else if (g_isFocusing && g_settings.timerMode == TimerMode::Continuous) {
        g_continuousSweepAngle = fmodf(g_continuousSweepAngle + dt * 0.45f, 1.0f);
        moving = true;
    }

    // 2. Dynamic Island Springs
    if (g_islandAlertActive) {
        auto now = std::chrono::steady_clock::now();
        int elMs = (int)std::chrono::duration_cast<std::chrono::milliseconds>(now - g_alertStartTime).count();
        if (elMs >= g_alertDurationMs) {
            g_islandAlertActive = false;
            islMoving = true;
        } else if (g_alertKind == AlertKind::GraceWarning) {
            islMoving = true;
        }
    }

    bool islVisibleTarget = g_islandDocked || g_islandAlertActive;
    float targetW = 224.0f, targetH = 38.0f, targetR = 19.0f, targetY = 0.0f, targetOp = 1.0f;

    if (!islVisibleTarget) {
        targetW = 140.0f; targetH = 26.0f; targetR = 13.0f; targetY = -44.0f; targetOp = 0.0f;
    } else if (g_islandAlertActive) {
        targetW = 378.0f; targetH = 104.0f; targetR = 24.0f; targetY = 2.0f; targetOp = 1.0f;
    } else if (g_islandHovered) {
        targetW = 378.0f; targetH = 118.0f; targetR = 26.0f; targetY = 2.0f; targetOp = 1.0f;
    }

    islMoving |= g_spIslW.Step(targetW, 340.0f, 29.0f, dt);
    islMoving |= g_spIslH.Step(targetH, 340.0f, 29.0f, dt);
    islMoving |= g_spIslR.Step(targetR, 340.0f, 29.0f, dt);
    islMoving |= g_spIslYOffset.Step(targetY, 340.0f, 30.0f, dt);
    islMoving |= g_spIslOpacity.Step(targetOp, 380.0f, 34.0f, dt);
    islMoving |= g_spIslPulse.Step(0.0f, 300.0f, 22.0f, dt);

    for (auto& kv : g_islHoverAlpha) {
        float target = (kv.first == g_islHoverId) ? 1.0f : 0.0f;
        float diff = target - kv.second;
        if (fabsf(diff) > 0.002f) {
            kv.second += diff * (std::min)(1.0f, 20.0f * dt);
            islMoving = true;
        } else {
            kv.second = target;
        }
    }

    if (!islVisibleTarget && !islMoving && g_spIslOpacity.value <= 0.01f && g_hIslandWnd && IsWindowVisible(g_hIslandWnd)) {
        ShowWindow(g_hIslandWnd, SW_HIDE);
    }

    outMainDirty = moving;
    outIslDirty = islMoving;
    return moving || islMoving;
}

// ================= PURE DIRECT2D TEXT INPUT & HELPERS =================
void DrawD2DTextInput(
    ID2D1RenderTarget* rt,
    ID2D1SolidColorBrush* br,
    IDWriteTextFormat* fmt,
    const D2D1_RECT_F& rect,
    const std::wstring& text,
    const std::wstring& placeholder,
    bool focused,
    int caretPos,
    float caretBlink,
    float alpha
) {
    D2D1_COLOR_F bgCol = D2DUI::COL_BG;
    D2D1_COLOR_F borderCol = focused ? D2DUI::COL_ACCENT : D2DUI::COL_BORDER;
    float strokeW = focused ? 1.5f : 1.0f;
    D2DUI::DrawRoundCard(rt, br, rect, 8.0f, D2DUI::WithAlpha(bgCol, alpha), D2DUI::WithAlpha(borderCol, alpha), strokeW);

    D2D1_RECT_F textRect = D2D1::RectF(rect.left + 12.0f, rect.top, rect.right - 12.0f, rect.bottom);
    rt->PushAxisAlignedClip(textRect, D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);

    if (text.empty() && !focused) {
        D2DUI::DrawTextBox(rt, fmt, br, placeholder, textRect, D2DUI::WithAlpha(D2DUI::COL_TEXT_MUTED, alpha));
    } else {
        if (text.empty() && focused) {
            D2DUI::DrawTextBox(rt, fmt, br, placeholder, textRect, D2DUI::WithAlpha(D2DUI::COL_TEXT_MUTED, 0.45f * alpha));
        }

        if (!text.empty()) {
            D2DUI::DrawTextBox(rt, fmt, br, text, textRect, D2DUI::WithAlpha(D2DUI::COL_TEXT, alpha));
        }

        if (focused) {
            float caretAlpha = (0.5f + 0.5f * sinf(caretBlink * 3.14159f)) * alpha;
            if (caretAlpha > 0.05f) {
                float caretX = textRect.left;
                if (!text.empty() && caretPos > 0) {
                    std::wstring sub = text.substr(0, caretPos);
                    ComPtr<IDWriteTextLayout> layout;
                    if (SUCCEEDED(g_dwriteFactory->CreateTextLayout(sub.c_str(), (UINT32)sub.size(), fmt, 1000.0f, textRect.bottom - textRect.top, &layout))) {
                        DWRITE_TEXT_METRICS tm = {};
                        if (SUCCEEDED(layout->GetMetrics(&tm))) {
                            caretX += tm.widthIncludingTrailingWhitespace;
                        }
                    }
                }
                float cyTop = rect.top + 6.0f;
                float cyBot = rect.bottom - 6.0f;
                br->SetColor(D2DUI::WithAlpha(D2DUI::COL_ACCENT, caretAlpha));
                rt->DrawLine(D2D1::Point2F(caretX, cyTop), D2D1::Point2F(caretX, cyBot), br, 2.0f);
            }
        }
    }

    rt->PopAxisAlignedClip();
}

void AddTaskFromInput() {
    std::wstring txt = g_inputTaskText;
    size_t s = txt.find_first_not_of(L" \t\r\n");
    if (s != std::wstring::npos) {
        size_t e = txt.find_last_not_of(L" \t\r\n");
        txt = txt.substr(s, e - s + 1);
        g_tasks.insert(g_tasks.begin(), { txt, false });
        g_inputTaskText.clear();
        g_taskCaret = 0;
        Storage::SaveTasks(g_tasks);
        g_targetScrollTasksY = 0.0f;
        PlaySound(TEXT("SystemAsterisk"), NULL, SND_ALIAS | SND_ASYNC);
        WakeAnimations();
    }
}

void AddKeywordFromInput() {
    std::wstring kw = SafeBlocker::ToLowerW(g_inputKwText);
    size_t s = kw.find_first_not_of(L" \t\r\n");
    if (s != std::wstring::npos) {
        size_t e = kw.find_last_not_of(L" \t\r\n");
        kw = kw.substr(s, e - s + 1);
        auto& targetList = (g_keywordSubTab == 0) ? g_blacklist : g_whitelist;
        if (std::find(targetList.begin(), targetList.end(), kw) == targetList.end()) {
            targetList.push_back(kw);
            if (g_keywordSubTab == 0) Storage::SaveBlacklist(g_blacklist);
            else Storage::SaveWhitelist(g_whitelist);
            g_blocker.UpdateLists(g_blacklist, g_whitelist);
            SyncBridgePolicy();
        }
        g_inputKwText.clear();
        g_kwCaret = 0;
        WakeAnimations();
    }
}

// ================= DYNAMIC ISLAND RENDERING & WNDPROC =================
float GetIslHover(int id) {
    auto it = g_islHoverAlpha.find(id);
    return (it != g_islHoverAlpha.end()) ? it->second : 0.0f;
}
void PushIslHit(int id, const D2D1_RECT_F& r) {
    g_islHits.push_back({ id, r });
    if (g_islHoverAlpha.find(id) == g_islHoverAlpha.end()) g_islHoverAlpha[id] = 0.0f;
}

void RenderIslandWindow() {
    if (!g_hIslandWnd || !IsWindowVisible(g_hIslandWnd)) return;
    EnsureIslandResources();
    if (!g_islRT || !g_islBrush) return;

    g_islHits.clear();
    ID2D1RenderTarget* rt = g_islRT.Get();
    ID2D1SolidColorBrush* br = g_islBrush.Get();

    float w = (std::max)(80.0f, g_spIslW.value + g_spIslPulse.value * 1.6f);
    float h = (std::max)(24.0f, g_spIslH.value + g_spIslPulse.value * 0.6f);
    float r = g_spIslR.value;
    float alpha = std::clamp(g_spIslOpacity.value, 0.0f, 1.0f);

    float left = (ISLAND_CANVAS_W - w) * 0.5f;
    float top = (std::max)(2.0f, 6.0f + g_spIslYOffset.value);
    D2D1_RECT_F pill = D2D1::RectF(left, top, left + w, top + h);
    g_islandCurRect = pill;

    rt->BeginDraw();
    rt->Clear(D2D1::ColorF(0, 0, 0, 0));

    for (int s = 3; s >= 1; --s) {
        float pad = s * 3.0f;
        D2D1_RECT_F sh = D2D1::RectF(pill.left - pad, pill.top - pad * 0.4f + s * 2.0f, pill.right + pad, pill.bottom + pad);
        D2DUI::DrawRoundCard(rt, br, sh, r + pad, D2D1::ColorF(0, 0, 0, 0.10f * alpha), D2D1::ColorF(0, 0, 0, 0), 0.0f);
    }

    D2D1_COLOR_F activeCol = g_isFocusing ? (g_pomodoroState == PomodoroState::Break ? D2DUI::COL_ACCENT : D2DUI::COL_GREEN) : D2DUI::COL_AMBER;
    D2D1_COLOR_F borderCol = D2DUI::HexColor(0x2B3345);
    if (g_islandAlertActive) {
        if (g_alertKind == AlertKind::Blocked || g_alertKind == AlertKind::GraceWarning) borderCol = D2DUI::COL_RED;
        else if (g_alertKind == AlertKind::Motivation) borderCol = D2DUI::COL_AMBER;
        else if (g_alertKind == AlertKind::EyeCare) borderCol = D2DUI::COL_TEAL;
        else borderCol = D2DUI::COL_GREEN;
    } else if (g_isBreathing) {
        borderCol = D2DUI::COL_TEAL;
    }

    D2DUI::DrawRoundCard(rt, br, pill, r, D2DUI::WithAlpha(D2DUI::HexColor(0x0B0D12), 0.96f * alpha), D2DUI::WithAlpha(borderCol, 0.75f * alpha), 1.3f);

    int el = GetCurrentElapsedSeconds();
    int showSec = (g_settings.timerMode == TimerMode::Continuous) ? el : (std::max)(0, GetCurrentTargetSeconds() - el);
    WCHAR tBuf[16];
    swprintf_s(tBuf, L"%02d:%02d", showSec / 60, showSec % 60);

    if (g_islandAlertActive && h > 72.0f) {
        float cAlpha = std::clamp((h - 60.0f) / 40.0f, 0.0f, 1.0f) * alpha;
        D2DUI::DrawTextBox(rt, g_fmtBold.Get(), br, g_alertTitle, D2D1::RectF(pill.left + 18, pill.top + 12, pill.right - 18, pill.top + 36), D2DUI::WithAlpha(borderCol, cAlpha));
        float bodyRight = (g_alertKind == AlertKind::GraceWarning) ? (pill.right - 126) : (pill.right - 18);
        D2DUI::DrawTextBox(rt, g_fmtQuote.Get(), br, g_alertBody, D2D1::RectF(pill.left + 18, pill.top + 38, bodyRight, pill.bottom - 14), D2DUI::WithAlpha(D2DUI::COL_TEXT, cAlpha));

        if (g_alertKind == AlertKind::GraceWarning) {
            D2D1_RECT_F rGrace = D2D1::RectF(pill.right - 118, pill.top + 52, pill.right - 14, pill.top + 84);
            PushIslHit(HIT_ISL_GRACE_ALLOW, rGrace);
            D2DUI::DrawRoundCard(rt, br, rGrace, 9.0f, D2DUI::WithAlpha(D2DUI::LerpColor(D2DUI::COL_SURFACE_LIGHT, D2DUI::COL_ACCENT, GetIslHover(HIT_ISL_GRACE_ALLOW)), cAlpha), D2DUI::WithAlpha(D2DUI::COL_BORDER, cAlpha), 1.0f);
            D2DUI::DrawTextBox(rt, g_fmtCenterSmall.Get(), br, L"⏸ Tha 5p", rGrace, D2DUI::WithAlpha(D2DUI::COL_TEXT, cAlpha));

            auto now = std::chrono::steady_clock::now();
            float frac = std::clamp(1.0f - std::chrono::duration<float>(now - g_graceStart).count() / 3.0f, 0.0f, 1.0f);
            D2DUI::DrawRoundCard(rt, br, D2D1::RectF(pill.left + 18, pill.bottom - 7, pill.left + 18 + (w - 36) * frac, pill.bottom - 3), 2.0f, D2DUI::WithAlpha(D2DUI::COL_RED, cAlpha), D2D1::ColorF(0, 0, 0, 0), 0.0f);
        }
    } else if (g_islandHovered && h > 82.0f) {
        float cAlpha = std::clamp((h - 70.0f) / 40.0f, 0.0f, 1.0f) * alpha;
        float cx = pill.left + 28.0f, cy = pill.top + 26.0f, ringR = 13.0f;
        br->SetColor(D2DUI::WithAlpha(D2DUI::COL_SURFACE_LIGHT, cAlpha));
        rt->DrawEllipse(D2D1::Ellipse(D2D1::Point2F(cx, cy), ringR, ringR), br, 3.0f);
        D2DUI::DrawArcProgress(g_d2dFactory.Get(), rt, br, g_roundStroke.Get(), cx, cy, ringR, 3.0f, g_spRingProgress.value, D2DUI::WithAlpha(activeCol, cAlpha));

        D2DUI::DrawTextBox(rt, g_fmtIslandTimer.Get(), br, tBuf, D2D1::RectF(pill.left + 46, pill.top + 12, pill.left + 124, pill.top + 40), D2DUI::WithAlpha(D2DUI::COL_TEXT, cAlpha));
        std::wstring stLbl = g_isBreathing ? L"🧘 Hít thở" : (g_isFocusing ? (g_pomodoroState == PomodoroState::Break ? L"☕ Nghỉ ngơi" : L"● Tập trung") : L"⏸ Tạm dừng");
        D2DUI::DrawTextBox(rt, g_fmtSmall.Get(), br, stLbl, D2D1::RectF(pill.left + 126, pill.top + 12, pill.right - 98, pill.top + 40), D2DUI::WithAlpha(g_isBreathing ? D2DUI::COL_TEAL : activeCol, cAlpha));

        D2D1_RECT_F rOpen = D2D1::RectF(pill.right - 92, pill.top + 12, pill.right - 44, pill.top + 38);
        D2D1_RECT_F rHide = D2D1::RectF(pill.right - 38, pill.top + 12, pill.right - 12, pill.top + 38);
        PushIslHit(HIT_ISL_OPEN_APP, rOpen);
        PushIslHit(HIT_ISL_HIDE, rHide);
        D2DUI::DrawRoundCard(rt, br, rOpen, 8.0f, D2DUI::WithAlpha(D2DUI::LerpColor(D2DUI::COL_SURFACE_LIGHT, D2DUI::COL_ACCENT, GetIslHover(HIT_ISL_OPEN_APP) * 0.7f), cAlpha), D2DUI::WithAlpha(D2DUI::COL_BORDER, cAlpha), 1.0f);
        D2DUI::DrawTextBox(rt, g_fmtCenterSmall.Get(), br, L"↗ Mở", rOpen, D2DUI::WithAlpha(D2DUI::COL_TEXT, cAlpha));
        D2DUI::DrawRoundCard(rt, br, rHide, 8.0f, D2DUI::WithAlpha(D2DUI::LerpColor(D2DUI::COL_SURFACE_LIGHT, D2DUI::COL_RED, GetIslHover(HIT_ISL_HIDE) * 0.5f), cAlpha), D2DUI::WithAlpha(D2DUI::COL_BORDER, cAlpha), 1.0f);
        D2DUI::DrawTextBox(rt, g_fmtCenterSmall.Get(), br, L"✕", rHide, D2DUI::WithAlpha(D2DUI::COL_TEXT_MUTED, cAlpha));

        int actIdx = -1;
        for (int i = 0; i < (int)g_tasks.size(); ++i) if (!g_tasks[i].completed) { actIdx = i; break; }
        std::wstring taskTxt = (actIdx >= 0) ? (L"📌 " + g_tasks[actIdx].text) : L"💡 Chưa có mục tiêu hôm nay";
        D2DUI::DrawTextBox(rt, g_fmtSmall.Get(), br, taskTxt, D2D1::RectF(pill.left + 16, pill.top + 46, pill.right - 74, pill.top + 70), D2DUI::WithAlpha(D2DUI::COL_TEXT_MUTED, cAlpha));
        if (actIdx >= 0) {
            D2D1_RECT_F rDone = D2D1::RectF(pill.right - 68, pill.top + 46, pill.right - 14, pill.top + 70);
            PushIslHit(HIT_ISL_TASK_DONE, rDone);
            D2DUI::DrawRoundCard(rt, br, rDone, 7.0f, D2DUI::WithAlpha(D2DUI::LerpColor(D2DUI::COL_SURFACE_LIGHT, D2DUI::COL_GREEN, GetIslHover(HIT_ISL_TASK_DONE) * 0.8f), cAlpha), D2DUI::WithAlpha(D2DUI::COL_GREEN, 0.5f * cAlpha), 1.0f);
            D2DUI::DrawTextBox(rt, g_fmtCenterSmall.Get(), br, L"✓ Xong", rDone, D2DUI::WithAlpha(D2DUI::COL_TEXT, cAlpha));
        }

        D2D1_RECT_F rTog = D2D1::RectF(pill.left + 14, pill.top + 78, pill.left + 148, pill.top + 106);
        D2D1_RECT_F rRst = D2D1::RectF(pill.left + 156, pill.top + 78, pill.left + 194, pill.top + 106);
        D2D1_RECT_F rSnd = D2D1::RectF(pill.left + 202, pill.top + 78, pill.left + 302, pill.top + 106);
        D2D1_RECT_F rBrt = D2D1::RectF(pill.left + 310, pill.top + 78, pill.right - 14, pill.top + 106);
        PushIslHit(HIT_ISL_TOGGLE_FOCUS, rTog);
        PushIslHit(HIT_ISL_RESET, rRst);
        PushIslHit(HIT_ISL_SOUND, rSnd);
        PushIslHit(HIT_ISL_BREATHE, rBrt);

        D2DUI::DrawRoundCard(rt, br, rTog, 9.0f, D2DUI::WithAlpha(g_isFocusing ? D2DUI::HexColor(0xD97706) : D2DUI::COL_GREEN, cAlpha), D2D1::ColorF(0, 0, 0, 0), 0.0f);
        D2DUI::DrawTextBox(rt, g_fmtCenterSmall.Get(), br, g_isFocusing ? L"⏸ Tạm dừng" : L"▶ Bắt đầu", rTog, D2DUI::WithAlpha(D2DUI::COL_TEXT, cAlpha));

        D2DUI::DrawRoundCard(rt, br, rRst, 9.0f, D2DUI::WithAlpha(D2DUI::LerpColor(D2DUI::COL_SURFACE_LIGHT, D2DUI::COL_BORDER, GetIslHover(HIT_ISL_RESET)), cAlpha), D2DUI::WithAlpha(D2DUI::COL_BORDER, cAlpha), 1.0f);
        D2DUI::DrawTextBox(rt, g_fmtCenterSmall.Get(), br, L"↺", rRst, D2DUI::WithAlpha(D2DUI::COL_TEXT, cAlpha));

        const wchar_t* sndS[4] = { L"🎧 Tắt", L"🌧 Mưa", L"🌊 Sóng", L"🧠 Sâu" };
        bool sndOn = (g_settings.ambientSound != AmbientSoundType::None);
        D2DUI::DrawRoundCard(rt, br, rSnd, 9.0f, D2DUI::WithAlpha(sndOn ? D2DUI::COL_ACCENT : D2DUI::COL_SURFACE_LIGHT, cAlpha), D2DUI::WithAlpha(D2DUI::COL_BORDER, cAlpha), 1.0f);
        D2DUI::DrawTextBox(rt, g_fmtCenterSmall.Get(), br, sndS[(int)g_settings.ambientSound], rSnd, D2DUI::WithAlpha(D2DUI::COL_TEXT, cAlpha));

        D2DUI::DrawRoundCard(rt, br, rBrt, 9.0f, D2DUI::WithAlpha(g_isBreathing ? D2DUI::COL_TEAL : D2DUI::COL_SURFACE_LIGHT, cAlpha), D2DUI::WithAlpha(D2DUI::COL_BORDER, cAlpha), 1.0f);
        D2DUI::DrawTextBox(rt, g_fmtCenterSmall.Get(), br, L"🧘", rBrt, D2DUI::WithAlpha(D2DUI::COL_TEXT, cAlpha));
    } else {
        float cx = pill.left + 20.0f, cy = pill.top + h * 0.5f, ringR = 9.5f;
        br->SetColor(D2DUI::WithAlpha(D2DUI::COL_SURFACE_LIGHT, alpha));
        rt->DrawEllipse(D2D1::Ellipse(D2D1::Point2F(cx, cy), ringR, ringR), br, 2.5f);
        D2DUI::DrawArcProgress(g_d2dFactory.Get(), rt, br, g_roundStroke.Get(), cx, cy, ringR, 2.5f, g_spRingProgress.value, D2DUI::WithAlpha(activeCol, alpha));

        std::wstring mid = g_isBreathing ? L"🧘 Hít thở" : (g_isFocusing ? (g_pomodoroState == PomodoroState::Break ? L"Nghỉ ngơi" : L"Tập trung") : L"Tạm dừng");
        D2DUI::DrawTextBox(rt, g_fmtSmall.Get(), br, mid, D2D1::RectF(pill.left + 36, pill.top, pill.right - 72, pill.bottom), D2DUI::WithAlpha(activeCol, alpha));
        D2DUI::DrawTextBox(rt, g_fmtCenterBold.Get(), br, tBuf, D2D1::RectF(pill.right - 74, pill.top, pill.right - 12, pill.bottom), D2DUI::WithAlpha(D2DUI::COL_TEXT, alpha));
    }

    rt->EndDraw();

    RECT wr;
    GetWindowRect(g_hIslandWnd, &wr);
    POINT ptDst = { wr.left, wr.top };
    SIZE szWnd  = { DipToPx(ISLAND_CANVAS_W, g_dpi), DipToPx(ISLAND_CANVAS_H, g_dpi) };
    POINT ptSrc = { 0, 0 };
    BLENDFUNCTION blend = { AC_SRC_OVER, 0, 255, AC_SRC_ALPHA };
    UpdateLayeredWindow(g_hIslandWnd, NULL, &ptDst, &szWnd, g_islMemDC, &ptSrc, 0, &blend, ULW_ALPHA);
}

LRESULT CALLBACK IslandWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    static POINT s_dragStartScreen = {};
    static RECT s_dragStartWin = {};
    static bool s_moved = false;

    switch (msg) {
    case WM_NCHITTEST: {
        POINT pt = { GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
        ScreenToClient(hwnd, &pt);
        float dx = PxToDip(pt.x, g_dpi), dy = PxToDip(pt.y, g_dpi);
        return D2DUI::PtInRectF(g_islandCurRect, dx, dy) ? HTCLIENT : HTTRANSPARENT;
    }
    case WM_MOUSEMOVE: {
        if (g_islandDragging) {
            POINT cur; GetCursorPos(&cur);
            int dx = cur.x - s_dragStartScreen.x;
            int dy = cur.y - s_dragStartScreen.y;
            if (abs(dx) > 4 || abs(dy) > 4) s_moved = true;
            if (s_moved) {
                g_islandCustomPos = true;
                g_islandCustomX = s_dragStartWin.left + dx;
                g_islandCustomY = s_dragStartWin.top + dy;
                ClampIslandCustomPos(DipToPx(ISLAND_CANVAS_W, g_dpi));
                SetWindowPos(hwnd, HWND_TOPMOST, g_islandCustomX, g_islandCustomY, 0, 0, SWP_NOSIZE | SWP_NOACTIVATE | SWP_NOOWNERZORDER);
            }
            return 0;
        }
        if (!g_islTrackingMouse) {
            TRACKMOUSEEVENT tme = { sizeof(tme), TME_LEAVE, hwnd, 0 };
            TrackMouseEvent(&tme);
            g_islTrackingMouse = true;
        }
        if (!g_islandHovered) {
            g_islandHovered = true;
            WakeAnimations();
        }
        float x = PxToDip(GET_X_LPARAM(lParam), g_dpi);
        float y = PxToDip(GET_Y_LPARAM(lParam), g_dpi);
        int found = HIT_NONE;
        for (int i = (int)g_islHits.size() - 1; i >= 0; --i) {
            if (D2DUI::PtInRectF(g_islHits[i].rect, x, y)) { found = g_islHits[i].id; break; }
        }
        if (found != g_islHoverId) {
            g_islHoverId = found;
            SetCursor(LoadCursorW(NULL, (found != HIT_NONE) ? IDC_HAND : IDC_ARROW));
            WakeAnimations();
        }
        return 0;
    }
    case WM_MOUSELEAVE:
        g_islTrackingMouse = false;
        g_islHoverId = HIT_NONE;
        if (g_islandHovered && !g_islandDragging) {
            g_islandHovered = false;
            WakeAnimations();
        }
        return 0;
    case WM_LBUTTONDOWN: {
        g_islandDragging = true;
        s_moved = false;
        GetCursorPos(&s_dragStartScreen);
        GetWindowRect(hwnd, &s_dragStartWin);
        SetCapture(hwnd);

        float x = PxToDip(GET_X_LPARAM(lParam), g_dpi);
        float y = PxToDip(GET_Y_LPARAM(lParam), g_dpi);
        g_islPressedId = HIT_NONE;
        for (int i = (int)g_islHits.size() - 1; i >= 0; --i) {
            if (D2DUI::PtInRectF(g_islHits[i].rect, x, y)) { g_islPressedId = g_islHits[i].id; break; }
        }
        return 0;
    }
    case WM_LBUTTONUP: {
        if (g_islandDragging) {
            ReleaseCapture();
            g_islandDragging = false;
            if (s_moved) {
                int pw = DipToPx(ISLAND_CANVAS_W, g_dpi);
                ClampIslandCustomPos(pw);
                SetWindowPos(hwnd, HWND_TOPMOST, g_islandCustomX, g_islandCustomY, 0, 0, SWP_NOSIZE | SWP_NOACTIVATE | SWP_NOOWNERZORDER);
            } else {
                float x = PxToDip(GET_X_LPARAM(lParam), g_dpi);
                float y = PxToDip(GET_Y_LPARAM(lParam), g_dpi);
                int rel = HIT_NONE;
                for (int i = (int)g_islHits.size() - 1; i >= 0; --i) {
                    if (D2DUI::PtInRectF(g_islHits[i].rect, x, y)) { rel = g_islHits[i].id; break; }
                }
                if (rel != HIT_NONE && rel == g_islPressedId) {
                    if (rel == HIT_ISL_OPEN_APP) RestoreMainWindow();
                    else if (rel == HIT_ISL_HIDE) { g_islandHovered = false; SetIslandDocked(false); }
                    else if (rel == HIT_ISL_TOGGLE_FOCUS) ToggleFocus();
                    else if (rel == HIT_ISL_RESET) ResetTimer();
                    else if (rel == HIT_ISL_SOUND) CycleAmbientSound();
                    else if (rel == HIT_ISL_BREATHE) { g_isBreathing = !g_isBreathing; g_breathCycleSec = 0.0f; WakeAnimations(); }
                    else if (rel == HIT_ISL_TASK_DONE) {
                        for (auto& t : g_tasks) if (!t.completed) { t.completed = true; break; }
                        Storage::SaveTasks(g_tasks);
                        PlaySound(TEXT("SystemAsterisk"), NULL, SND_ALIAS | SND_ASYNC);
                        WakeAnimations();
                    } else if (rel == HIT_ISL_GRACE_ALLOW) {
                        g_blocker.AllowTemporarily(g_graceEval.matchedKeyword, 300000);
                        g_graceActive = false;
                        g_islandAlertActive = false;
                        WakeAnimations();
                    }
                }
            }
            g_islPressedId = HIT_NONE;
        }
        return 0;
    }
    case WM_LBUTTONDBLCLK:
        g_islandCustomPos = false;
        PositionIslandWindow();
        WakeAnimations();
        return 0;
    case WM_DESTROY:
        CleanupIslandResources();
        g_hIslandWnd = NULL;
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

// ================= MAIN WINDOW RENDERING (144Hz Direct2D Carousel) =================
float GetHover(int id) {
    auto it = g_hoverAlpha.find(id);
    return (it != g_hoverAlpha.end()) ? it->second : 0.0f;
}
void PushHit(int id, const D2D1_RECT_F& r) {
    g_hitItems.push_back({ id, r });
    if (g_hoverAlpha.find(id) == g_hoverAlpha.end()) g_hoverAlpha[id] = 0.0f;
}

void RenderTab0(ID2D1RenderTarget* rt, ID2D1SolidColorBrush* br, float ox, float alpha, bool canHit) {
    float cx = 380.0f + ox, cy = 216.0f, radius = 96.0f;

    if (g_isBreathing) {
        float scale = 0.58f;
        std::wstring phaseTxt;
        int secRemain = 0;
        D2D1_COLOR_F orbCol = D2DUI::COL_TEAL;

        if (g_breathCycleSec < 4.0f) {
            scale = 0.58f + 0.42f * D2DUI::EaseInOutSine(g_breathCycleSec / 4.0f);
            secRemain = (int)ceilf(4.0f - g_breathCycleSec);
            phaseTxt = L"Hít vào sâu...";
        } else if (g_breathCycleSec < 11.0f) {
            scale = 1.0f + 0.025f * sinf((g_breathCycleSec - 4.0f) * 2.0f);
            secRemain = (int)ceilf(11.0f - g_breathCycleSec);
            phaseTxt = L"Giữ hơi nhẹ...";
            orbCol = D2DUI::COL_ACCENT;
        } else {
            scale = 1.0f - 0.42f * D2DUI::EaseInOutSine((g_breathCycleSec - 11.0f) / 8.0f);
            secRemain = (int)ceilf(19.0f - g_breathCycleSec);
            phaseTxt = L"Thở ra chậm...";
            orbCol = D2DUI::COL_GREEN;
        }

        br->SetColor(D2DUI::WithAlpha(orbCol, 0.14f * alpha));
        rt->FillEllipse(D2D1::Ellipse(D2D1::Point2F(cx, cy), radius * scale, radius * scale), br);
        br->SetColor(D2DUI::WithAlpha(orbCol, 0.85f * alpha));
        rt->DrawEllipse(D2D1::Ellipse(D2D1::Point2F(cx, cy), radius * scale, radius * scale), br, 4.0f);

        WCHAR bBuf[16];
        swprintf_s(bBuf, L"%ds", secRemain);
        D2DUI::DrawTextBox(rt, g_fmtTimer.Get(), br, bBuf, D2D1::RectF(cx - 80, cy - 36, cx + 80, cy + 14), D2DUI::WithAlpha(D2DUI::COL_TEXT, alpha));
        D2DUI::DrawTextBox(rt, g_fmtCenterBold.Get(), br, phaseTxt, D2D1::RectF(cx - 90, cy + 16, cx + 90, cy + 44), D2DUI::WithAlpha(orbCol, alpha));
    } else {
        D2D1_COLOR_F activeCol = g_isFocusing ? (g_pomodoroState == PomodoroState::Break ? D2DUI::COL_ACCENT : D2DUI::COL_GREEN) : D2DUI::COL_AMBER;
        D2DUI::DrawSubtleGlowRing(rt, br, cx, cy, radius, activeCol, g_isFocusing ? alpha : alpha * 0.45f);
        br->SetColor(D2DUI::WithAlpha(D2DUI::COL_SURFACE_LIGHT, alpha));
        rt->DrawEllipse(D2D1::Ellipse(D2D1::Point2F(cx, cy), radius, radius), br, 8.0f);

        if (g_settings.timerMode == TimerMode::Continuous) {
            D2DUI::DrawArcProgress(g_d2dFactory.Get(), rt, br, g_roundStroke.Get(), cx, cy, radius, 8.0f, 1.0f, D2DUI::WithAlpha(activeCol, (g_isFocusing ? 0.35f : 0.25f) * alpha));
            if (g_isFocusing) {
                constexpr float PI = 3.14159265f;
                float a0 = -PI * 0.5f + g_continuousSweepAngle * 2.0f * PI;
                float a1 = a0 + 0.45f;
                D2D1_POINT_2F p0 = D2D1::Point2F(cx + cosf(a0) * radius, cy + sinf(a0) * radius);
                D2D1_POINT_2F p1 = D2D1::Point2F(cx + cosf(a1) * radius, cy + sinf(a1) * radius);
                ComPtr<ID2D1PathGeometry> geo;
                if (SUCCEEDED(g_d2dFactory->CreatePathGeometry(&geo))) {
                    ComPtr<ID2D1GeometrySink> sink;
                    if (SUCCEEDED(geo->Open(&sink))) {
                        sink->BeginFigure(p0, D2D1_FIGURE_BEGIN_HOLLOW);
                        sink->AddArc(D2D1::ArcSegment(p1, D2D1::SizeF(radius, radius), 0.0f, D2D1_SWEEP_DIRECTION_CLOCKWISE, D2D1_ARC_SIZE_SMALL));
                        sink->EndFigure(D2D1_FIGURE_END_OPEN);
                        sink->Close();
                        br->SetColor(D2DUI::WithAlpha(activeCol, alpha));
                        rt->DrawGeometry(geo.Get(), br, 8.0f, g_roundStroke.Get());
                    }
                }
            }
        } else {
            D2DUI::DrawArcProgress(g_d2dFactory.Get(), rt, br, g_roundStroke.Get(), cx, cy, radius, 8.0f, g_spRingProgress.value, D2DUI::WithAlpha(activeCol, alpha));
        }

        int elapsed = GetCurrentElapsedSeconds();
        int dispSec = (g_settings.timerMode == TimerMode::Continuous) ? elapsed : (std::max)(0, GetCurrentTargetSeconds() - elapsed);
        WCHAR timeBuf[16];
        swprintf_s(timeBuf, L"%02d:%02d", dispSec / 60, dispSec % 60);
        D2DUI::DrawTextBox(rt, g_fmtTimer.Get(), br, timeBuf, D2D1::RectF(cx - 86, cy - 36, cx + 86, cy + 16), D2DUI::WithAlpha(D2DUI::COL_TEXT, alpha));

        std::wstring modeSub = (g_settings.timerMode == TimerMode::Continuous)
            ? (g_isFocusing ? L"⏱ ĐANG ĐẾM LIÊN TỤC" : L"⏸ TẠM DỪNG")
            : (g_settings.timerMode == TimerMode::Pomodoro ? (g_pomodoroState == PomodoroState::Work ? L"🍅 LÀM VIỆC" : L"☕ NGHỈ NGƠI") : L"🎯 HẸN GIỜ");
        D2DUI::DrawTextBox(rt, g_fmtCenterSmall.Get(), br, modeSub, D2D1::RectF(cx - 86, cy + 18, cx + 86, cy + 44), D2DUI::WithAlpha(activeCol, alpha));
    }

    // Mode Selector Sliding Pill
    float pillW = 428.0f, pillX = 166.0f + ox;
    D2DUI::DrawRoundCard(rt, br, D2D1::RectF(pillX, 338, pillX + pillW, 372), 17.0f, D2DUI::WithAlpha(D2DUI::COL_SURFACE, alpha), D2DUI::WithAlpha(D2DUI::COL_BORDER, alpha), 1.0f);
    D2DUI::DrawRoundCard(rt, br, D2D1::RectF(g_spModeX.value + ox + 3, 341, g_spModeX.value + ox + 141, 369), 14.0f, D2DUI::WithAlpha(D2DUI::COL_ACCENT, alpha), D2D1::ColorF(0, 0, 0, 0), 0.0f);

    const wchar_t* modeNames[3] = { L"🍅 Pomodoro", L"⏱ Liên tục", L"🎯 Tùy chỉnh" };
    int modeIds[3] = { HIT_MODE_POMODORO, HIT_MODE_CONTINUOUS, HIT_MODE_CUSTOM };
    int activeIdx = (g_settings.timerMode == TimerMode::Pomodoro) ? 0 : (g_settings.timerMode == TimerMode::Continuous ? 1 : 2);
    for (int i = 0; i < 3; ++i) {
        D2D1_RECT_F mr = D2D1::RectF(pillX + i * 142.0f, 338, pillX + (i + 1) * 142.0f, 372);
        if (canHit) PushHit(modeIds[i], mr);
        D2DUI::DrawTextBox(rt, g_fmtCenterSmall.Get(), br, modeNames[i], mr, D2DUI::WithAlpha((i == activeIdx) ? D2DUI::COL_TEXT : D2DUI::COL_TEXT_MUTED, alpha));
    }

    // Pure Direct2D Custom Minutes Quick Controls
    if (g_settings.timerMode == TimerMode::Custom) {
        D2D1_RECT_F rMinus = D2D1::RectF(600.0f + ox, 338, 626.0f + ox, 372);
        D2D1_RECT_F rBox   = D2D1::RectF(628.0f + ox, 338, 672.0f + ox, 372);
        D2D1_RECT_F rPlus  = D2D1::RectF(674.0f + ox, 338, 700.0f + ox, 372);
        if (canHit) {
            PushHit(HIT_CUSTOM_MIN_MINUS, rMinus);
            PushHit(HIT_CUSTOM_MIN_BOX, rBox);
            PushHit(HIT_CUSTOM_MIN_PLUS, rPlus);
        }
        D2DUI::DrawRoundCard(rt, br, rMinus, 7.0f, D2DUI::WithAlpha(D2DUI::LerpColor(D2DUI::COL_SURFACE_LIGHT, D2DUI::COL_ACCENT, GetHover(HIT_CUSTOM_MIN_MINUS) * 0.4f), alpha), D2DUI::WithAlpha(D2DUI::COL_BORDER, alpha), 1.0f);
        D2DUI::DrawTextBox(rt, g_fmtCenterBold.Get(), br, L"−", rMinus, D2DUI::WithAlpha(D2DUI::COL_TEXT, alpha));

        WCHAR cBuf[16];
        swprintf_s(cBuf, L"%dp", g_settings.customMinutes);
        D2DUI::DrawRoundCard(rt, br, rBox, 7.0f, D2DUI::WithAlpha(D2DUI::COL_BG, alpha), D2DUI::WithAlpha(D2DUI::COL_BORDER, alpha), 1.0f);
        D2DUI::DrawTextBox(rt, g_fmtCenterBold.Get(), br, cBuf, rBox, D2DUI::WithAlpha(D2DUI::COL_ACCENT, alpha));

        D2DUI::DrawRoundCard(rt, br, rPlus, 7.0f, D2DUI::WithAlpha(D2DUI::LerpColor(D2DUI::COL_SURFACE_LIGHT, D2DUI::COL_ACCENT, GetHover(HIT_CUSTOM_MIN_PLUS) * 0.4f), alpha), D2DUI::WithAlpha(D2DUI::COL_BORDER, alpha), 1.0f);
        D2DUI::DrawTextBox(rt, g_fmtCenterBold.Get(), br, L"+", rPlus, D2DUI::WithAlpha(D2DUI::COL_TEXT, alpha));
    }

    // Active Current Task Strip
    D2D1_RECT_F taskBar = D2D1::RectF(130.0f + ox, 384, 630.0f + ox, 420);
    D2DUI::DrawRoundCard(rt, br, taskBar, 10.0f, D2DUI::WithAlpha(D2DUI::COL_SURFACE, alpha), D2DUI::WithAlpha(D2DUI::COL_BORDER, alpha), 1.0f);
    int activeTaskIdx = -1;
    for (int i = 0; i < (int)g_tasks.size(); ++i) if (!g_tasks[i].completed) { activeTaskIdx = i; break; }

    if (activeTaskIdx >= 0) {
        D2DUI::DrawTextBox(rt, g_fmtBold.Get(), br, L"📌 Đang làm: " + g_tasks[activeTaskIdx].text, D2D1::RectF(144.0f + ox, 384, 540.0f + ox, 420), D2DUI::WithAlpha(D2DUI::COL_TEXT, alpha));
        D2D1_RECT_F doneBtn = D2D1::RectF(548.0f + ox, 390, 622.0f + ox, 414);
        if (canHit) PushHit(HIT_BTN_ACTIVE_TASK_DONE, doneBtn);
        D2DUI::DrawRoundCard(rt, br, doneBtn, 7.0f, D2DUI::WithAlpha(D2DUI::LerpColor(D2DUI::COL_SURFACE_LIGHT, D2DUI::COL_GREEN, GetHover(HIT_BTN_ACTIVE_TASK_DONE) * 0.8f), alpha), D2DUI::WithAlpha(D2DUI::COL_GREEN, 0.6f * alpha), 1.0f);
        D2DUI::DrawTextBox(rt, g_fmtCenterSmall.Get(), br, L"✓ Xong", doneBtn, D2DUI::WithAlpha(D2DUI::COL_TEXT, alpha));
    } else {
        if (canHit) PushHit(HIT_BTN_ACTIVE_TASK_GOTO, taskBar);
        D2DUI::DrawTextBox(rt, g_fmtCenterSmall.Get(), br, L"💡 Chưa có mục tiêu — Nhấn để thêm việc cần làm ngay", taskBar, D2DUI::WithAlpha(D2DUI::COL_TEXT_MUTED, alpha));
    }

    // Primary Action Row
    D2D1_RECT_F rStart   = D2D1::RectF(132.0f + ox, 434, 344.0f + ox, 478);
    D2D1_RECT_F rReset   = D2D1::RectF(354.0f + ox, 434, 404.0f + ox, 478);
    D2D1_RECT_F rBreathe = D2D1::RectF(414.0f + ox, 434, 502.0f + ox, 478);
    D2D1_RECT_F rSound   = D2D1::RectF(512.0f + ox, 434, 628.0f + ox, 478);

    if (canHit) {
        PushHit(HIT_BTN_START_PAUSE, rStart);
        PushHit(HIT_BTN_RESET, rReset);
        PushHit(HIT_BTN_BREATHE, rBreathe);
        PushHit(HIT_BTN_SOUND, rSound);
    }

    D2D1_COLOR_F startBase = g_isFocusing ? D2DUI::HexColor(0xD97706) : D2DUI::COL_GREEN;
    D2DUI::DrawRoundCard(rt, br, rStart, 12.0f, D2DUI::WithAlpha(D2DUI::LerpColor(startBase, D2D1::ColorF(1, 1, 1, 1), GetHover(HIT_BTN_START_PAUSE) * 0.14f), alpha), D2D1::ColorF(0, 0, 0, 0), 0.0f);
    D2DUI::DrawTextBox(rt, g_fmtCenterBold.Get(), br, g_isFocusing ? L"⏸ Tạm dừng" : L"▶ Bắt đầu tập trung", rStart, D2DUI::WithAlpha(D2DUI::COL_TEXT, alpha));

    D2DUI::DrawRoundCard(rt, br, rReset, 12.0f, D2DUI::WithAlpha(D2DUI::LerpColor(D2DUI::COL_SURFACE, D2DUI::COL_SURFACE_LIGHT, GetHover(HIT_BTN_RESET)), alpha), D2DUI::WithAlpha(D2DUI::COL_BORDER, alpha), 1.0f);
    D2DUI::DrawTextBox(rt, g_fmtCenterBold.Get(), br, L"↺", rReset, D2DUI::WithAlpha(D2DUI::COL_TEXT, alpha));

    D2DUI::DrawRoundCard(rt, br, rBreathe, 12.0f, D2DUI::WithAlpha(g_isBreathing ? D2DUI::COL_TEAL : D2DUI::LerpColor(D2DUI::COL_SURFACE, D2DUI::COL_SURFACE_LIGHT, GetHover(HIT_BTN_BREATHE)), alpha), D2DUI::WithAlpha(g_isBreathing ? D2DUI::COL_TEAL : D2DUI::COL_BORDER, alpha), 1.0f);
    D2DUI::DrawTextBox(rt, g_fmtCenterBold.Get(), br, L"🧘 Thở", rBreathe, D2DUI::WithAlpha(D2DUI::COL_TEXT, alpha));

    bool soundOn = (g_settings.ambientSound != AmbientSoundType::None);
    D2DUI::DrawRoundCard(rt, br, rSound, 12.0f, D2DUI::WithAlpha(soundOn ? D2DUI::HexColor(0x2563EB) : D2DUI::LerpColor(D2DUI::COL_SURFACE, D2DUI::COL_SURFACE_LIGHT, GetHover(HIT_BTN_SOUND)), alpha), D2DUI::WithAlpha(soundOn ? D2DUI::COL_ACCENT : D2DUI::COL_BORDER, alpha), 1.0f);
    const wchar_t* sndLabels[4] = { L"🎧 Âm thanh", L"🌧 Mưa rơi", L"🌊 Sóng biển", L"🧠 Sóng não" };
    D2DUI::DrawTextBox(rt, g_fmtCenterSmall.Get(), br, sndLabels[(int)g_settings.ambientSound], rSound, D2DUI::WithAlpha(D2DUI::COL_TEXT, alpha));

    // Motivation Quote Card
    D2D1_RECT_F qCard = D2D1::RectF(36.0f + ox, 496, 724.0f + ox, 596);
    D2DUI::DrawRoundCard(rt, br, qCard, 12.0f, D2DUI::WithAlpha(D2DUI::COL_SURFACE, alpha), D2DUI::WithAlpha(D2DUI::COL_BORDER, alpha), 1.0f);
    D2DUI::DrawRoundCard(rt, br, D2D1::RectF(36.0f + ox, 510, 40.5f + ox, 582), 2.0f, D2DUI::WithAlpha(D2DUI::COL_AMBER, alpha), D2D1::ColorF(0, 0, 0, 0), 0.0f);
    D2DUI::DrawTextBox(rt, g_fmtQuote.Get(), br, g_currentQuote, D2D1::RectF(56.0f + ox, 508, 704.0f + ox, 558), D2DUI::WithAlpha(D2DUI::COL_TEXT, alpha));

    int activeSec = (int)(g_focusActiveRealMs / 1000);
    int remMoti = 1800 - (activeSec % 1800);
    WCHAR motiBuf[64];
    swprintf_s(motiBuf, L"⏳ Động viên tiếp theo sau: %02d:%02d   •   Alt+Shift+P: Tạm dừng", remMoti / 60, remMoti % 60);
    D2DUI::DrawTextBox(rt, g_fmtSmall.Get(), br, motiBuf, D2D1::RectF(56.0f + ox, 562, 570.0f + ox, 588), D2DUI::WithAlpha(D2DUI::COL_TEXT_MUTED, alpha));

    D2D1_RECT_F rQuoteBtn = D2D1::RectF(586.0f + ox, 560, 708.0f + ox, 588);
    if (canHit) PushHit(HIT_BTN_RANDOM_QUOTE, rQuoteBtn);
    D2DUI::DrawRoundCard(rt, br, rQuoteBtn, 8.0f, D2DUI::WithAlpha(D2DUI::LerpColor(D2DUI::COL_SURFACE_LIGHT, D2DUI::COL_ACCENT, GetHover(HIT_BTN_RANDOM_QUOTE) * 0.5f), alpha), D2DUI::WithAlpha(D2DUI::COL_BORDER, alpha), 1.0f);
    D2DUI::DrawTextBox(rt, g_fmtCenterSmall.Get(), br, L"🎲 Đổi câu mới", rQuoteBtn, D2DUI::WithAlpha(D2DUI::COL_TEXT, alpha));
}

void RenderTab1(ID2D1RenderTarget* rt, ID2D1SolidColorBrush* br, float ox, float alpha, bool canHit) {
    D2D1_RECT_F topCard = D2D1::RectF(36.0f + ox, 112, 724.0f + ox, 162);
    D2DUI::DrawRoundCard(rt, br, topCard, 12.0f, D2DUI::WithAlpha(D2DUI::COL_SURFACE, alpha), D2DUI::WithAlpha(D2DUI::COL_BORDER, alpha), 1.0f);
    D2DUI::DrawTextBox(rt, g_fmtBold.Get(), br, L"📝 Kế hoạch làm việc & Nhắc cho lần mở máy tới", D2D1::RectF(52.0f + ox, 116, 480.0f + ox, 138), D2DUI::WithAlpha(D2DUI::COL_ACCENT, alpha));
    D2DUI::DrawTextBox(rt, g_fmtSmall.Get(), br, L"Nhấn vào công việc để hoàn thành • Việc chưa xong sẽ tự bật lên khi mở máy sau", D2D1::RectF(52.0f + ox, 138, 490.0f + ox, 158), D2DUI::WithAlpha(D2DUI::COL_TEXT_MUTED, alpha));

    D2D1_RECT_F rClear = D2D1::RectF(504.0f + ox, 122, 622.0f + ox, 152);
    D2D1_RECT_F rSave  = D2D1::RectF(630.0f + ox, 122, 710.0f + ox, 152);
    if (canHit) {
        PushHit(HIT_BTN_CLEAR_DONE, rClear);
        PushHit(HIT_BTN_SAVE_TASKS, rSave);
    }
    D2DUI::DrawRoundCard(rt, br, rClear, 8.0f, D2DUI::WithAlpha(D2DUI::LerpColor(D2DUI::COL_SURFACE_LIGHT, D2DUI::COL_RED, GetHover(HIT_BTN_CLEAR_DONE) * 0.4f), alpha), D2DUI::WithAlpha(D2DUI::COL_BORDER, alpha), 1.0f);
    D2DUI::DrawTextBox(rt, g_fmtCenterSmall.Get(), br, L"🧹 Xóa việc xong", rClear, D2DUI::WithAlpha(D2DUI::COL_TEXT, alpha));
    D2DUI::DrawRoundCard(rt, br, rSave, 8.0f, D2DUI::WithAlpha(D2DUI::LerpColor(D2DUI::COL_SURFACE_LIGHT, D2DUI::COL_GREEN, GetHover(HIT_BTN_SAVE_TASKS) * 0.5f), alpha), D2DUI::WithAlpha(D2DUI::COL_BORDER, alpha), 1.0f);
    D2DUI::DrawTextBox(rt, g_fmtCenterSmall.Get(), br, L"💾 Lưu", rSave, D2DUI::WithAlpha(D2DUI::COL_TEXT, alpha));

    // Pure Direct2D Text Input Box for Tasks
    D2D1_RECT_F inputCard = D2D1::RectF(36.0f + ox, 176, 600.0f + ox, 218);
    if (canHit) PushHit(HIT_INPUT_TASK_BOX, inputCard);
    DrawD2DTextInput(rt, br, g_fmtSmall.Get(), inputCard, g_inputTaskText, L"Nhập việc muốn làm (nhấn Enter để thêm)...", g_inputTaskFocused, g_taskCaret, g_caretBlink, alpha);

    D2D1_RECT_F rAdd = D2D1::RectF(608.0f + ox, 176, 724.0f + ox, 218);
    if (canHit) PushHit(HIT_BTN_ADD_TASK, rAdd);
    D2DUI::DrawRoundCard(rt, br, rAdd, 10.0f, D2DUI::WithAlpha(D2DUI::LerpColor(D2DUI::COL_ACCENT, D2D1::ColorF(1, 1, 1, 1), GetHover(HIT_BTN_ADD_TASK) * 0.15f), alpha), D2D1::ColorF(0, 0, 0, 0), 0.0f);
    D2DUI::DrawTextBox(rt, g_fmtCenterBold.Get(), br, L"➕ Thêm việc", rAdd, D2DUI::WithAlpha(D2DUI::COL_TEXT, alpha));

    D2D1_RECT_F listClip = D2D1::RectF(36.0f + ox, 230, 724.0f + ox, 546);
    float totalH = (float)g_tasks.size() * 48.0f;
    g_maxScrollTasksY = (std::max)(0.0f, totalH - (listClip.bottom - listClip.top));
    g_targetScrollTasksY = std::clamp(g_targetScrollTasksY, 0.0f, g_maxScrollTasksY);
    float curScrollY = std::clamp(g_spScrollTasks.value, 0.0f, g_maxScrollTasksY);

    rt->PushAxisAlignedClip(listClip, D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
    if (g_tasks.empty()) {
        D2DUI::DrawRoundCard(rt, br, D2D1::RectF(36.0f + ox, 240, 724.0f + ox, 340), 12.0f, D2DUI::WithAlpha(D2DUI::COL_SURFACE, 0.6f * alpha), D2DUI::WithAlpha(D2DUI::COL_BORDER, alpha), 1.0f);
        D2DUI::DrawTextBox(rt, g_fmtCenterBold.Get(), br, L"✨ Danh sách đang trống.\nHãy ghi lại việc quan trọng bạn muốn làm hôm nay hoặc lần tới!", D2D1::RectF(56.0f + ox, 250, 704.0f + ox, 330), D2DUI::WithAlpha(D2DUI::COL_TEXT_MUTED, alpha));
    } else {
        for (int i = 0; i < (int)g_tasks.size(); ++i) {
            float ry = 230.0f + i * 48.0f - curScrollY;
            if (ry + 42.0f < 230.0f || ry > 546.0f) continue;

            float rightPad = (g_maxScrollTasksY > 0.0f) ? 10.0f : 0.0f;
            D2D1_RECT_F rowRc = D2D1::RectF(36.0f + ox, ry, 724.0f - rightPad + ox, ry + 42.0f);
            int hitRow = HIT_TASK_TOGGLE_BASE + i;
            int hitPin = HIT_TASK_PIN_BASE + i;
            int hitDel = HIT_TASK_DEL_BASE + i;

            float hov = (std::max)({ GetHover(hitRow), GetHover(hitPin), GetHover(hitDel) });
            D2DUI::DrawRoundCard(rt, br, rowRc, 10.0f, D2DUI::WithAlpha(D2DUI::LerpColor(D2DUI::COL_SURFACE, D2DUI::COL_SURFACE_LIGHT, hov), alpha), D2DUI::WithAlpha(D2DUI::COL_BORDER, alpha), 1.0f);
            if (canHit) PushHit(hitRow, D2D1::RectF(rowRc.left, rowRc.top, rowRc.right - 76.0f, rowRc.bottom));

            bool done = g_tasks[i].completed;
            D2D1_RECT_F cb = D2D1::RectF(rowRc.left + 14.0f, ry + 11.0f, rowRc.left + 34.0f, ry + 31.0f);
            D2DUI::DrawRoundCard(rt, br, cb, 6.0f, D2DUI::WithAlpha(done ? D2DUI::COL_GREEN : D2DUI::COL_SURFACE_LIGHT, alpha), D2DUI::WithAlpha(done ? D2DUI::COL_GREEN : D2DUI::COL_BORDER, alpha), 1.2f);
            if (done) D2DUI::DrawTextBox(rt, g_fmtCenterSmall.Get(), br, L"✓", cb, D2DUI::WithAlpha(D2DUI::COL_TEXT, alpha));

            D2D1_RECT_F txtRc = D2D1::RectF(rowRc.left + 46.0f, ry, rowRc.right - 84.0f, ry + 42.0f);
            D2DUI::DrawTextBox(rt, g_fmtBold.Get(), br, g_tasks[i].text, txtRc, D2DUI::WithAlpha(done ? D2DUI::COL_TEXT_MUTED : D2DUI::COL_TEXT, alpha));
            if (done) {
                float textW = txtRc.right - txtRc.left;
                ComPtr<IDWriteTextLayout> layout;
                if (SUCCEEDED(g_dwriteFactory->CreateTextLayout(g_tasks[i].text.c_str(), (UINT32)g_tasks[i].text.size(), g_fmtBold.Get(), textW, 42.0f, &layout))) {
                    DWRITE_TEXT_METRICS tm = {};
                    if (SUCCEEDED(layout->GetMetrics(&tm))) textW = (std::min)(textW, tm.widthIncludingTrailingWhitespace + 4.0f);
                }
                br->SetColor(D2DUI::WithAlpha(D2DUI::COL_TEXT_MUTED, 0.70f * alpha));
                rt->DrawLine(D2D1::Point2F(txtRc.left, ry + 21.0f), D2D1::Point2F(txtRc.left + textW, ry + 21.0f), br, 1.3f);
            }

            D2D1_RECT_F rPin = D2D1::RectF(rowRc.right - 72.0f, ry + 8.0f, rowRc.right - 42.0f, ry + 34.0f);
            D2D1_RECT_F rDel = D2D1::RectF(rowRc.right - 36.0f, ry + 8.0f, rowRc.right - 8.0f,  ry + 34.0f);
            if (i == 0 && !done) {
                D2DUI::DrawTextBox(rt, g_fmtCenterSmall.Get(), br, L"📌", rPin, D2DUI::WithAlpha(D2DUI::COL_GREEN, alpha));
            } else {
                if (canHit) PushHit(hitPin, rPin);
                D2DUI::DrawRoundCard(rt, br, rPin, 6.0f, D2DUI::WithAlpha(D2DUI::COL_SURFACE_LIGHT, (0.4f + 0.6f * GetHover(hitPin)) * alpha), D2D1::ColorF(0, 0, 0, 0), 0.0f);
                D2DUI::DrawTextBox(rt, g_fmtCenterSmall.Get(), br, L"▲", rPin, D2DUI::WithAlpha(D2DUI::COL_ACCENT, alpha));
            }
            if (canHit) PushHit(hitDel, rDel);
            D2DUI::DrawRoundCard(rt, br, rDel, 6.0f, D2DUI::WithAlpha(D2DUI::COL_SURFACE_LIGHT, (0.4f + 0.6f * GetHover(hitDel)) * alpha), D2D1::ColorF(0, 0, 0, 0), 0.0f);
            D2DUI::DrawTextBox(rt, g_fmtCenterSmall.Get(), br, L"✕", rDel, D2DUI::WithAlpha(D2DUI::COL_RED, alpha));
        }
    }
    rt->PopAxisAlignedClip();

    if (g_maxScrollTasksY > 0.0f) {
        float trackH = listClip.bottom - listClip.top;
        float thumbH = (std::max)(28.0f, trackH * (trackH / (trackH + g_maxScrollTasksY)));
        float thumbY = listClip.top + (curScrollY / g_maxScrollTasksY) * (trackH - thumbH);
        D2DUI::DrawRoundCard(rt, br, D2D1::RectF(720.0f + ox, thumbY, 724.0f + ox, thumbY + thumbH), 2.0f, D2DUI::WithAlpha(D2DUI::COL_BORDER, alpha), D2D1::ColorF(0, 0, 0, 0), 0.0f);
    }

    D2D1_RECT_F botCard = D2D1::RectF(36.0f + ox, 558, 724.0f + ox, 600);
    D2DUI::DrawRoundCard(rt, br, botCard, 10.0f, D2DUI::WithAlpha(D2DUI::COL_SURFACE, alpha), D2DUI::WithAlpha(D2DUI::COL_BORDER, alpha), 1.0f);
    if (canHit) PushHit(HIT_TOGGLE_ASK_ON_EXIT, D2D1::RectF(52.0f + ox, 566, 510.0f + ox, 592));
    D2DUI::DrawToggleSwitch(rt, br, 52.0f + ox, 568, g_spAskExit.value, alpha);
    D2DUI::DrawTextBox(rt, g_fmtBold.Get(), br, L"Nhắc ghi kế hoạch trước khi tắt máy / đóng app", D2D1::RectF(104.0f + ox, 566, 520.0f + ox, 592), D2DUI::WithAlpha(D2DUI::COL_TEXT, alpha));

    D2D1_RECT_F rPrep = D2D1::RectF(542.0f + ox, 565, 712.0f + ox, 593);
    if (canHit) PushHit(HIT_BTN_PREPARE_SHUTDOWN, rPrep);
    D2DUI::DrawRoundCard(rt, br, rPrep, 8.0f, D2DUI::WithAlpha(D2DUI::LerpColor(D2DUI::COL_SURFACE_LIGHT, D2DUI::COL_ACCENT, GetHover(HIT_BTN_PREPARE_SHUTDOWN) * 0.6f), alpha), D2DUI::WithAlpha(D2DUI::COL_BORDER, alpha), 1.0f);
    D2DUI::DrawTextBox(rt, g_fmtCenterSmall.Get(), br, L"🌙 Lưu & Chuẩn bị nghỉ", rPrep, D2DUI::WithAlpha(D2DUI::COL_TEXT, alpha));
}

void RenderTab2(ID2D1RenderTarget* rt, ID2D1SolidColorBrush* br, float ox, float alpha, bool canHit) {
    bool isLocked = IsHardcoreLockActive();
    bool inGrace = g_schedStatus.locked && !g_emergencyAuthorized && g_lockCommitDeadline != 0 && GetTickCount64() < g_lockCommitDeadline;

    // 1. Live Schedule Status + Extension Bridge Health Banner
    D2D1_RECT_F banner = D2D1::RectF(36.0f + ox, 112, 724.0f + ox, 168);
    D2D1_COLOR_F bAccent = isLocked ? D2DUI::COL_RED : (inGrace ? D2DUI::COL_AMBER : D2DUI::COL_GREEN);
    D2DUI::DrawRoundCard(rt, br, banner, 12.0f, D2DUI::WithAlpha(D2DUI::COL_SURFACE, alpha), D2DUI::WithAlpha(bAccent, 0.45f * alpha), 1.2f);

    if (inGrace) {
        int secLeft = (int)((g_lockCommitDeadline - GetTickCount64() + 999) / 1000);
        WCHAR gBuf[128];
        swprintf_s(gBuf, L"⏳ Sắp kích hoạt Khóa cứng sau %d giây (%s)", secLeft, g_schedStatus.activeLabel.c_str());
        D2DUI::DrawTextBox(rt, g_fmtBold.Get(), br, gBuf, D2D1::RectF(52.0f + ox, 118, 520.0f + ox, 142), D2DUI::WithAlpha(D2DUI::COL_AMBER, alpha));
        D2DUI::DrawTextBox(rt, g_fmtSmall.Get(), br, L"Nếu bấm nhầm, gạt tắt hoặc xóa khung giờ ngay trước khi đếm xong!", D2D1::RectF(52.0f + ox, 142, 520.0f + ox, 162), D2DUI::WithAlpha(D2DUI::COL_TEXT_MUTED, alpha));
    } else if (isLocked) {
        int h = g_schedStatus.remainMinutes / 60;
        int m = g_schedStatus.remainMinutes % 60;
        WCHAR lBuf[96];
        swprintf_s(lBuf, L"🔒 ĐANG KHÓA CỨNG — Còn %d giờ %02d phút (%s)", h, m, g_schedStatus.activeLabel.c_str());
        D2DUI::DrawTextBox(rt, g_fmtBold.Get(), br, lBuf, D2D1::RectF(52.0f + ox, 118, 520.0f + ox, 142), D2DUI::WithAlpha(D2DUI::COL_RED, alpha));
        D2DUI::DrawTextBox(rt, g_fmtSmall.Get(), br, L"Chỉnh sửa lịch & xóa từ khóa đã khóa cho tới khi hết giờ nghỉ", D2D1::RectF(52.0f + ox, 142, 520.0f + ox, 162), D2DUI::WithAlpha(D2DUI::COL_TEXT_MUTED, alpha));
    } else {
        D2DUI::DrawTextBox(rt, g_fmtBold.Get(), br, L"🔓 NGOÀI GIỜ KHÓA — Có thể thiết đặt lịch", D2D1::RectF(52.0f + ox, 118, 520.0f + ox, 142), D2DUI::WithAlpha(D2DUI::COL_GREEN, alpha));
        D2DUI::DrawTextBox(rt, g_fmtSmall.Get(), br, L"Lịch lưu tự động vào schedules.txt • Hỗ trợ khung giờ xuyên đêm", D2D1::RectF(52.0f + ox, 142, 520.0f + ox, 162), D2DUI::WithAlpha(D2DUI::COL_TEXT_MUTED, alpha));
    }

    if (inGrace) {
        D2D1_RECT_F commitBtn = D2D1::RectF(564.0f + ox, 126, 708.0f + ox, 154);
        if (canHit) PushHit(HIT_SCH_COMMIT_NOW, commitBtn);
        D2DUI::DrawRoundCard(rt, br, commitBtn, 14.0f, D2DUI::WithAlpha(D2DUI::LerpColor(D2DUI::WithAlpha(D2DUI::COL_RED, 0.2f), D2DUI::COL_RED, GetHover(HIT_SCH_COMMIT_NOW) * 0.5f), alpha), D2DUI::WithAlpha(D2DUI::COL_RED, 0.7f * alpha), 1.0f);
        D2DUI::DrawTextBox(rt, g_fmtCenterSmall.Get(), br, L"🔒 Khóa ngay", commitBtn, D2DUI::WithAlpha(D2DUI::COL_TEXT, alpha));
    } else {
        ULONGLONG lastBeatMs = 9999999ULL, titleAgeMs = 9999999ULL;
        std::wstring extTitle;
        bool extWorkProfile = false;
        g_bridge.GetExtensionHealth(lastBeatMs, extTitle, titleAgeMs, extWorkProfile);
        bool extOk = (lastBeatMs < 75000);
        D2D1_RECT_F extBadge = D2D1::RectF(534.0f + ox, 126, 708.0f + ox, 154);
        D2D1_COLOR_F eCol = extOk ? D2DUI::COL_GREEN : D2DUI::COL_AMBER;
        D2DUI::DrawRoundCard(rt, br, extBadge, 14.0f, D2DUI::WithAlpha(eCol, 0.14f * alpha), D2DUI::WithAlpha(eCol, 0.5f * alpha), 1.0f);
        D2DUI::DrawTextBox(rt, g_fmtCenterSmall.Get(), br, extOk ? L"● Extension: Sẵn sàng" : L"○ Chưa nối Extension", extBadge, D2DUI::WithAlpha(eCol, alpha));
    }

    // 2. Schedule Composer Card
    D2D1_RECT_F comp = D2D1::RectF(36.0f + ox, 180, 724.0f + ox, 274);
    float cAlpha = isLocked ? alpha * 0.45f : alpha;
    D2DUI::DrawRoundCard(rt, br, comp, 12.0f, D2DUI::WithAlpha(D2DUI::COL_SURFACE, alpha), D2DUI::WithAlpha(D2DUI::COL_BORDER, alpha), 1.0f);
    D2DUI::DrawTextBox(rt, g_fmtBold.Get(), br, isLocked ? L"🔒 Thêm khung giờ khóa mới (Tạm khóa trong giờ khóa)" : L"➕ Thêm khung giờ khóa mới", D2D1::RectF(52.0f + ox, 186, 540.0f + ox, 208), D2DUI::WithAlpha(D2DUI::COL_TEXT, cAlpha));

    // Start time stepper
    D2D1_RECT_F rSM = D2D1::RectF(52.0f + ox, 214, 80.0f + ox, 244);
    D2D1_RECT_F rSB = D2D1::RectF(82.0f + ox, 214, 150.0f + ox, 244);
    D2D1_RECT_F rSP = D2D1::RectF(152.0f + ox, 214, 180.0f + ox, 244);
    // End time stepper
    D2D1_RECT_F rEM = D2D1::RectF(214.0f + ox, 214, 242.0f + ox, 244);
    D2D1_RECT_F rEB = D2D1::RectF(244.0f + ox, 214, 312.0f + ox, 244);
    D2D1_RECT_F rEP = D2D1::RectF(314.0f + ox, 214, 342.0f + ox, 244);
    D2D1_RECT_F rAddS = D2D1::RectF(566.0f + ox, 214, 708.0f + ox, 244);

    if (canHit && !isLocked) {
        PushHit(HIT_SCH_START_MINUS, rSM); PushHit(HIT_SCH_START_BOX, rSB); PushHit(HIT_SCH_START_PLUS, rSP);
        PushHit(HIT_SCH_END_MINUS, rEM);   PushHit(HIT_SCH_END_BOX, rEB);   PushHit(HIT_SCH_END_PLUS, rEP);
        PushHit(HIT_SCH_ADD, rAddS);
    }

    auto drawStepBtn = [&](int id, const D2D1_RECT_F& r, const wchar_t* lbl) {
        D2DUI::DrawRoundCard(rt, br, r, 7.0f, D2DUI::WithAlpha(D2DUI::LerpColor(D2DUI::COL_SURFACE_LIGHT, D2DUI::COL_ACCENT, GetHover(id) * 0.4f), cAlpha), D2DUI::WithAlpha(D2DUI::COL_BORDER, cAlpha), 1.0f);
        D2DUI::DrawTextBox(rt, g_fmtCenterBold.Get(), br, lbl, r, D2DUI::WithAlpha(D2DUI::COL_TEXT, cAlpha));
    };
    drawStepBtn(HIT_SCH_START_MINUS, rSM, L"−");
    DrawD2DTextInput(rt, br, g_fmtBold.Get(), rSB, g_draftStartText, L"HH:MM", g_draftStartFocused && !isLocked, g_draftStartCaret, g_draftCaretBlink, cAlpha);
    drawStepBtn(HIT_SCH_START_PLUS, rSP, L"+");

    D2DUI::DrawTextBox(rt, g_fmtCenterBold.Get(), br, L"→", D2D1::RectF(182.0f + ox, 214, 212.0f + ox, 244), D2DUI::WithAlpha(D2DUI::COL_TEXT_MUTED, cAlpha));

    drawStepBtn(HIT_SCH_END_MINUS, rEM, L"−");
    DrawD2DTextInput(rt, br, g_fmtBold.Get(), rEB, g_draftEndText, L"HH:MM", g_draftEndFocused && !isLocked, g_draftEndCaret, g_draftCaretBlink, cAlpha);
    drawStepBtn(HIT_SCH_END_PLUS, rEP, L"+");

    bool draftOvernight = (g_draftStartMin > g_draftEndMin);
    D2DUI::DrawTextBox(rt, g_fmtSmall.Get(), br, draftOvernight ? L"🌙 Khóa xuyên đêm" : L"☀️ Trong ngày", D2D1::RectF(352.0f + ox, 214, 558.0f + ox, 244), D2DUI::WithAlpha(draftOvernight ? D2DUI::COL_AMBER : D2DUI::COL_TEXT_MUTED, cAlpha));

    D2DUI::DrawRoundCard(rt, br, rAddS, 8.0f, D2DUI::WithAlpha(D2DUI::LerpColor(D2DUI::COL_ACCENT, D2D1::ColorF(1, 1, 1, 1), GetHover(HIT_SCH_ADD) * 0.14f), cAlpha), D2D1::ColorF(0, 0, 0, 0), 0.0f);
    D2DUI::DrawTextBox(rt, g_fmtCenterBold.Get(), br, L"➕ Lưu khung giờ", rAddS, D2DUI::WithAlpha(D2DUI::COL_TEXT, cAlpha));

    // Weekday Chips (T2..CN)
    static const wchar_t* dayLabels[7] = { L"T2", L"T3", L"T4", L"T5", L"T6", L"T7", L"CN" };
    for (int d = 0; d < 7; ++d) {
        D2D1_RECT_F dr = D2D1::RectF(52.0f + d * 42.0f + ox, 249, 88.0f + d * 42.0f + ox, 269);
        bool on = (g_draftDayMask & (1 << d)) != 0;
        if (canHit && !isLocked) PushHit(HIT_SCH_DAY_BASE + d, dr);
        D2DUI::DrawRoundCard(rt, br, dr, 6.0f, D2DUI::WithAlpha(on ? D2DUI::COL_ACCENT : D2DUI::COL_SURFACE_LIGHT, (on ? 0.28f : 0.8f) * cAlpha), D2DUI::WithAlpha(on ? D2DUI::COL_ACCENT : D2DUI::COL_BORDER, cAlpha), 1.0f);
        D2DUI::DrawTextBox(rt, g_fmtCenterSmall.Get(), br, dayLabels[d], dr, D2DUI::WithAlpha(on ? D2DUI::COL_TEXT : D2DUI::COL_TEXT_MUTED, cAlpha));
    }
    D2DUI::DrawTextBox(rt, g_fmtSmall.Get(), br, L"Gõ trực tiếp giờ (vd: 08:45, 1430) • Chờ 15s hoàn tác khi bật", D2D1::RectF(352.0f + ox, 248, 708.0f + ox, 270), D2DUI::WithAlpha(D2DUI::COL_TEXT_MUTED, cAlpha));

    // 3. Saved Schedules List
    D2D1_RECT_F listClip = D2D1::RectF(36.0f + ox, 286, 724.0f + ox, 540);
    float totalH = (float)g_schedules.size() * 52.0f;
    g_maxScrollSchedY = (std::max)(0.0f, totalH - (listClip.bottom - listClip.top));
    g_targetScrollSchedY = std::clamp(g_targetScrollSchedY, 0.0f, g_maxScrollSchedY);
    float curScrollY = std::clamp(g_spScrollSched.value, 0.0f, g_maxScrollSchedY);

    rt->PushAxisAlignedClip(listClip, D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
    if (g_schedules.empty()) {
        D2DUI::DrawRoundCard(rt, br, D2D1::RectF(36.0f + ox, 296, 724.0f + ox, 396), 12.0f, D2DUI::WithAlpha(D2DUI::COL_SURFACE, 0.6f * alpha), D2DUI::WithAlpha(D2DUI::COL_BORDER, alpha), 1.0f);
        D2DUI::DrawTextBox(rt, g_fmtCenterBold.Get(), br, L"Chưa có khung giờ khóa nào.\nHãy thêm khung giờ ở trên (ví dụ: 07:30 → 21:30 hoặc 22:30 → 07:00).", D2D1::RectF(56.0f + ox, 306, 704.0f + ox, 386), D2DUI::WithAlpha(D2DUI::COL_TEXT_MUTED, alpha));
    } else {
        for (int i = 0; i < (int)g_schedules.size(); ++i) {
            const auto& s = g_schedules[i];
            float ry = 286.0f + i * 52.0f - curScrollY;
            if (ry + 46.0f < 286.0f || ry > 540.0f) continue;

            float rightPad = (g_maxScrollSchedY > 0.0f) ? 10.0f : 0.0f;
            D2D1_RECT_F rowRc = D2D1::RectF(36.0f + ox, ry, 724.0f - rightPad + ox, ry + 46.0f);
            D2DUI::DrawRoundCard(rt, br, rowRc, 10.0f, D2DUI::WithAlpha(D2DUI::COL_SURFACE, alpha), D2DUI::WithAlpha(s.enabled ? D2DUI::COL_ACCENT : D2DUI::COL_BORDER, (s.enabled ? 0.45f : 1.0f) * alpha), 1.0f);

            int togId = HIT_SCH_TOGGLE_BASE + i;
            int delId = HIT_SCH_DEL_BASE + i;
            D2D1_RECT_F rTog = D2D1::RectF(rowRc.left + 14.0f, ry + 12.0f, rowRc.left + 58.0f, ry + 34.0f);
            if (canHit && !isLocked) PushHit(togId, rTog);
            D2DUI::DrawToggleSwitch(rt, br, rTog.left, rTog.top, s.enabled ? 1.0f : 0.0f, isLocked ? alpha * 0.55f : alpha);

            std::wstring timeStr = Storage::FormatMinutesHHMM(s.startMin) + L"  →  " + Storage::FormatMinutesHHMM(s.endMin);
            D2DUI::DrawTextBox(rt, g_fmtBold.Get(), br, timeStr, D2D1::RectF(rowRc.left + 72.0f, ry, rowRc.left + 216.0f, ry + 46.0f), D2DUI::WithAlpha(s.enabled ? D2DUI::COL_TEXT : D2DUI::COL_TEXT_MUTED, alpha));

            if (s.startMin > s.endMin) {
                D2D1_RECT_F ovPill = D2D1::RectF(rowRc.left + 218.0f, ry + 12.0f, rowRc.left + 320.0f, ry + 34.0f);
                D2DUI::DrawRoundCard(rt, br, ovPill, 11.0f, D2DUI::WithAlpha(D2DUI::COL_AMBER, 0.14f * alpha), D2DUI::WithAlpha(D2DUI::COL_AMBER, 0.45f * alpha), 1.0f);
                D2DUI::DrawTextBox(rt, g_fmtCenterSmall.Get(), br, L"🌙 Xuyên đêm", ovPill, D2DUI::WithAlpha(D2DUI::COL_AMBER, alpha));
            }

            D2DUI::DrawTextBox(rt, g_fmtSmall.Get(), br, Storage::FormatDayMask(s.dayMask), D2D1::RectF(rowRc.left + 332.0f, ry, rowRc.right - 96.0f, ry + 46.0f), D2DUI::WithAlpha(D2DUI::COL_TEXT_MUTED, alpha));

            if (!isLocked) {
                D2D1_RECT_F rDel = D2D1::RectF(rowRc.right - 40.0f, ry + 9.0f, rowRc.right - 10.0f, ry + 37.0f);
                if (canHit) PushHit(delId, rDel);
                D2DUI::DrawRoundCard(rt, br, rDel, 7.0f, D2DUI::WithAlpha(D2DUI::COL_SURFACE_LIGHT, (0.4f + 0.6f * GetHover(delId)) * alpha), D2D1::ColorF(0, 0, 0, 0), 0.0f);
                D2DUI::DrawTextBox(rt, g_fmtCenterSmall.Get(), br, L"✕", rDel, D2DUI::WithAlpha(D2DUI::COL_RED, alpha));
            } else {
                D2DUI::DrawTextBox(rt, g_fmtCenterSmall.Get(), br, L"🔒", D2D1::RectF(rowRc.right - 40.0f, ry + 9.0f, rowRc.right - 10.0f, ry + 37.0f), D2DUI::WithAlpha(D2DUI::COL_TEXT_MUTED, alpha));
            }
        }
    }
    rt->PopAxisAlignedClip();

    // 4. Bottom 2-Tier Safety & Extension Folder Bar
    D2D1_RECT_F rSafe = D2D1::RectF(36.0f + ox, 554, 372.0f + ox, 598);
    D2D1_RECT_F rRight = D2D1::RectF(388.0f + ox, 554, 724.0f + ox, 598);
    if (canHit) {
        PushHit(HIT_BTN_TECH_SAFE, rSafe);
        PushHit(isLocked ? HIT_BTN_EMERGENCY_TIER2 : HIT_BTN_OPEN_EXT_DIR, rRight);
    }

    D2D1_COLOR_F safeCol = g_techSafeMode ? D2DUI::COL_AMBER : D2DUI::COL_TEAL;
    D2DUI::DrawRoundCard(rt, br, rSafe, 10.0f, D2DUI::WithAlpha(D2DUI::LerpColor(D2DUI::WithAlpha(safeCol, 0.16f), safeCol, GetHover(HIT_BTN_TECH_SAFE) * 0.45f), alpha), D2DUI::WithAlpha(safeCol, 0.65f * alpha), 1.1f);
    D2DUI::DrawTextBox(rt, g_fmtCenterBold.Get(), br, g_techSafeMode ? L"🛠️ An Toàn Kỹ Thuật: ĐANG BẬT (Nhấn để tắt)" : L"🛠️ An Toàn Kỹ Thuật (Ngắt phím/hook tức thì)", rSafe, D2DUI::WithAlpha(D2DUI::COL_TEXT, alpha));

    if (isLocked) {
        D2DUI::DrawRoundCard(rt, br, rRight, 10.0f, D2DUI::WithAlpha(D2DUI::LerpColor(D2DUI::WithAlpha(D2DUI::COL_RED, 0.16f), D2DUI::COL_RED, GetHover(HIT_BTN_EMERGENCY_TIER2) * 0.65f), alpha), D2DUI::WithAlpha(D2DUI::COL_RED, 0.65f * alpha), 1.1f);
        D2DUI::DrawTextBox(rt, g_fmtCenterBold.Get(), br, L"🔐 Tắt Khẩn Cấp Toàn Bộ (3p + 64 ký tự)", rRight, D2DUI::WithAlpha(D2DUI::COL_TEXT, alpha));
    } else {
        D2DUI::DrawRoundCard(rt, br, rRight, 10.0f, D2DUI::WithAlpha(D2DUI::LerpColor(D2DUI::COL_SURFACE_LIGHT, D2DUI::COL_ACCENT, GetHover(HIT_BTN_OPEN_EXT_DIR) * 0.45f), alpha), D2DUI::WithAlpha(D2DUI::COL_BORDER, alpha), 1.0f);
        D2DUI::DrawTextBox(rt, g_fmtCenterBold.Get(), br, L"📂 Mở thư mục Extension (Chrome / Cốc Cốc)", rRight, D2DUI::WithAlpha(D2DUI::COL_TEXT, alpha));
    }
}

void RenderTab3(ID2D1RenderTarget* rt, ID2D1SolidColorBrush* br, float ox, float alpha, bool canHit) {
    bool isLocked = IsHardcoreLockActive();
    WCHAR bufToday[64], bufStreak[64], bufVio[64];
    int todayMin = g_stats.todayFocusSeconds / 60;
    swprintf_s(bufToday, L"⏱ Hôm nay: %d giờ %d phút", todayMin / 60, todayMin % 60);
    swprintf_s(bufStreak, L"🔥 Chuỗi: %d ngày  •  %d phiên", g_stats.streakDays, g_stats.sessionsCompleted);
    swprintf_s(bufVio, L"🛡️ Đã chặn: %d lần", g_settings.totalViolations);

    D2D1_RECT_F s1 = D2D1::RectF(36.0f + ox, 110, 256.0f + ox, 162);
    D2D1_RECT_F s2 = D2D1::RectF(268.0f + ox, 110, 488.0f + ox, 162);
    D2D1_RECT_F s3 = D2D1::RectF(500.0f + ox, 110, 724.0f + ox, 162);
    D2DUI::DrawRoundCard(rt, br, s1, 10.0f, D2DUI::WithAlpha(D2DUI::COL_SURFACE, alpha), D2DUI::WithAlpha(D2DUI::COL_BORDER, alpha), 1.0f);
    D2DUI::DrawRoundCard(rt, br, s2, 10.0f, D2DUI::WithAlpha(D2DUI::COL_SURFACE, alpha), D2DUI::WithAlpha(D2DUI::COL_BORDER, alpha), 1.0f);
    D2DUI::DrawRoundCard(rt, br, s3, 10.0f, D2DUI::WithAlpha(D2DUI::COL_SURFACE, alpha), D2DUI::WithAlpha(D2DUI::COL_BORDER, alpha), 1.0f);

    D2DUI::DrawTextBox(rt, g_fmtCenterBold.Get(), br, bufToday, s1, D2DUI::WithAlpha(D2DUI::COL_GREEN, alpha));
    D2DUI::DrawTextBox(rt, g_fmtCenterBold.Get(), br, bufStreak, s2, D2DUI::WithAlpha(D2DUI::COL_AMBER, alpha));
    D2DUI::DrawTextBox(rt, g_fmtBold.Get(), br, bufVio, D2D1::RectF(514.0f + ox, 110, 650.0f + ox, 162), D2DUI::WithAlpha(D2DUI::COL_RED, alpha));

    D2D1_RECT_F rLog = D2D1::RectF(654.0f + ox, 122, 714.0f + ox, 150);
    if (canHit) PushHit(HIT_BTN_OPEN_LOG, rLog);
    D2DUI::DrawRoundCard(rt, br, rLog, 7.0f, D2DUI::WithAlpha(D2DUI::LerpColor(D2DUI::COL_SURFACE_LIGHT, D2DUI::COL_ACCENT, GetHover(HIT_BTN_OPEN_LOG) * 0.5f), alpha), D2DUI::WithAlpha(D2DUI::COL_BORDER, alpha), 1.0f);
    D2DUI::DrawTextBox(rt, g_fmtCenterSmall.Get(), br, L"📋 Log", rLog, D2DUI::WithAlpha(D2DUI::COL_TEXT, alpha));

    D2D1_RECT_F kwCard = D2D1::RectF(36.0f + ox, 174, 724.0f + ox, 364);
    D2DUI::DrawRoundCard(rt, br, kwCard, 12.0f, D2DUI::WithAlpha(D2DUI::COL_SURFACE, alpha), D2DUI::WithAlpha(D2DUI::COL_BORDER, alpha), 1.0f);

    D2D1_RECT_F sub0 = D2D1::RectF(48.0f + ox, 183, 240.0f + ox, 211);
    D2D1_RECT_F sub1 = D2D1::RectF(248.0f + ox, 183, 456.0f + ox, 211);
    D2D1_RECT_F rRst = D2D1::RectF(612.0f + ox, 183, 712.0f + ox, 211);
    if (canHit) {
        PushHit(HIT_SUBTAB_BLACKLIST, sub0);
        PushHit(HIT_SUBTAB_WHITELIST, sub1);
        if (!isLocked) PushHit(HIT_BTN_RESET_KW, rRst);
    }

    D2DUI::DrawRoundCard(rt, br, sub0, 8.0f, D2DUI::WithAlpha(g_keywordSubTab == 0 ? D2DUI::COL_RED : D2DUI::COL_SURFACE_LIGHT, (g_keywordSubTab == 0 ? 0.25f : 0.7f) * alpha), D2DUI::WithAlpha(g_keywordSubTab == 0 ? D2DUI::COL_RED : D2DUI::COL_BORDER, alpha), 1.0f);
    D2DUI::DrawTextBox(rt, g_fmtCenterSmall.Get(), br, L"🚫 Từ khóa Cấm (Blacklist)", sub0, D2DUI::WithAlpha(g_keywordSubTab == 0 ? D2DUI::COL_TEXT : D2DUI::COL_TEXT_MUTED, alpha));
    D2DUI::DrawRoundCard(rt, br, sub1, 8.0f, D2DUI::WithAlpha(g_keywordSubTab == 1 ? D2DUI::COL_GREEN : D2DUI::COL_SURFACE_LIGHT, (g_keywordSubTab == 1 ? 0.25f : 0.7f) * alpha), D2DUI::WithAlpha(g_keywordSubTab == 1 ? D2DUI::COL_GREEN : D2DUI::COL_BORDER, alpha), 1.0f);
    D2DUI::DrawTextBox(rt, g_fmtCenterSmall.Get(), br, L"✅ Ngoại lệ Cho phép (Whitelist)", sub1, D2DUI::WithAlpha(g_keywordSubTab == 1 ? D2DUI::COL_TEXT : D2DUI::COL_TEXT_MUTED, alpha));
    D2DUI::DrawRoundCard(rt, br, rRst, 8.0f, D2DUI::WithAlpha(D2DUI::COL_SURFACE_LIGHT, isLocked ? 0.4f * alpha : alpha), D2DUI::WithAlpha(D2DUI::COL_BORDER, alpha), 1.0f);
    D2DUI::DrawTextBox(rt, g_fmtCenterSmall.Get(), br, isLocked ? L"🔒 Đang khóa" : L"↺ Mặc định", rRst, D2DUI::WithAlpha(D2DUI::COL_TEXT_MUTED, alpha));

    // Pure Direct2D Text Input Box for Keywords (in locked mode, only allow ADDING to Blacklist!)
    bool allowAddKw = !(isLocked && g_keywordSubTab == 1);
    D2D1_RECT_F kwInputCard = D2D1::RectF(44.0f + ox, 218, 602.0f + ox, 254);
    if (canHit && allowAddKw) PushHit(HIT_INPUT_KW_BOX, kwInputCard);
    const wchar_t* cue = !allowAddKw
        ? L"🔒 Đang khóa thêm Whitelist trong Khung Giờ Khóa"
        : ((g_keywordSubTab == 0) ? L"Nhập từ khóa cấm (vd: facebook, bilibili) rồi nhấn Enter..."
                                  : L"Nhập từ khóa ngoại lệ (vd: tutorial, github) rồi nhấn Enter...");
    DrawD2DTextInput(rt, br, g_fmtSmall.Get(), kwInputCard, g_inputKwText, cue, g_inputKwFocused && allowAddKw, g_kwCaret, g_kwCaretBlink, allowAddKw ? alpha : alpha * 0.5f);

    D2D1_RECT_F rAddKw = D2D1::RectF(612.0f + ox, 218, 712.0f + ox, 254);
    if (canHit && allowAddKw) PushHit(HIT_BTN_ADD_KW, rAddKw);
    D2DUI::DrawRoundCard(rt, br, rAddKw, 8.0f, D2DUI::WithAlpha(D2DUI::LerpColor(D2DUI::COL_ACCENT, D2D1::ColorF(1, 1, 1, 1), GetHover(HIT_BTN_ADD_KW) * 0.15f), allowAddKw ? alpha : alpha * 0.35f), D2D1::ColorF(0, 0, 0, 0), 0.0f);
    D2DUI::DrawTextBox(rt, g_fmtCenterBold.Get(), br, L"➕ Thêm", rAddKw, D2DUI::WithAlpha(D2DUI::COL_TEXT, allowAddKw ? alpha : alpha * 0.5f));

    D2D1_RECT_F chipClip = D2D1::RectF(44.0f + ox, 262, 716.0f + ox, 356);
    float curChipsY = g_spScrollChips.value;
    rt->PushAxisAlignedClip(chipClip, D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
    const auto& curList = (g_keywordSubTab == 0) ? g_blacklist : g_whitelist;
    float chipX = 48.0f, chipY = 264.0f - curChipsY, maxY = 264.0f;
    bool canDelChip = !(isLocked && g_keywordSubTab == 0);
    for (int i = 0; i < (int)curList.size(); ++i) {
        float w = (std::max)(66.0f, (float)curList[i].size() * 7.6f + 36.0f);
        if (chipX + w > 708.0f) { chipX = 48.0f; chipY += 32.0f; }
        maxY = (std::max)(maxY, chipY + 28.0f);
        if (chipY + 26.0f >= 262.0f && chipY <= 356.0f) {
            D2D1_RECT_F chipRc = D2D1::RectF(chipX + ox, chipY, chipX + w + ox, chipY + 26.0f);
            int hid = HIT_KW_DEL_BASE + i;
            if (canHit && canDelChip) PushHit(hid, chipRc);
            D2D1_COLOR_F accent = (g_keywordSubTab == 0) ? D2DUI::COL_RED : D2DUI::COL_GREEN;
            D2DUI::DrawRoundCard(rt, br, chipRc, 13.0f, D2DUI::WithAlpha(D2DUI::LerpColor(D2DUI::COL_SURFACE_LIGHT, accent, canDelChip ? GetHover(hid) * 0.35f : 0.0f), alpha), D2DUI::WithAlpha(accent, 0.5f * alpha), 1.0f);
            std::wstring label = canDelChip ? (curList[i] + L"  ✕") : (curList[i] + L"  🔒");
            D2DUI::DrawTextBox(rt, g_fmtSmall.Get(), br, label, D2D1::RectF(chipRc.left + 10.0f, chipRc.top, chipRc.right - 6.0f, chipRc.bottom), D2DUI::WithAlpha(D2DUI::COL_TEXT, alpha));
        }
        chipX += w + 8.0f;
    }
    rt->PopAxisAlignedClip();

    float chipViewH = 356.0f - 262.0f;
    g_maxScrollChipsY = (std::max)(0.0f, (maxY - 264.0f) - chipViewH + 32.0f);
    g_targetScrollChipsY = std::clamp(g_targetScrollChipsY, 0.0f, g_maxScrollChipsY);

    D2D1_RECT_F setCard = D2D1::RectF(36.0f + ox, 376, 724.0f + ox, 544);
    D2DUI::DrawRoundCard(rt, br, setCard, 12.0f, D2DUI::WithAlpha(D2DUI::COL_SURFACE, alpha), D2DUI::WithAlpha(D2DUI::COL_BORDER, alpha), 1.0f);

    struct TogDef { int id; float y; std::wstring title; std::wstring desc; float val; bool lockedOff; };
    TogDef togs[4] = {
        { HIT_TOGGLE_AUTOSTART,  386.0f, L"🪟 Khởi động ngầm cùng Windows", L"Tự động chạy bảo vệ lịch khóa dưới khay hệ thống", g_spAutoStart.value, isLocked && g_autoStartEnabled },
        { HIT_TOGGLE_MOTIVATION, 424.0f, L"💬 Lời động viên tinh thần mỗi 30 phút", L"Cổ vũ & tạo động lực tiếp tục hoàn thành mục tiêu", g_spMoti.value, false },
        { HIT_TOGGLE_STRICT,     462.0f, L"⚡ Chế độ Chặn Nghiêm Khắc", L"Đóng tab ngay lập tức (trong giờ khóa luôn bật)", g_spStrict.value, isLocked },
        { HIT_TOGGLE_EYECARE,    500.0f, L"👁️ Quy tắc 20-20-20 bảo vệ mắt", L"Mỗi 20 phút nhắc nhìn ra xa 6m trong 20s", g_spEye.value, false },
    };

    for (const auto& tg : togs) {
        D2D1_RECT_F tr = D2D1::RectF(52.0f + ox, tg.y, 708.0f + ox, tg.y + 32.0f);
        if (canHit && !tg.lockedOff) PushHit(tg.id, tr);
        D2DUI::DrawToggleSwitch(rt, br, 52.0f + ox, tg.y + 4.0f, tg.val, tg.lockedOff ? alpha * 0.55f : alpha);
        D2DUI::DrawTextBox(rt, g_fmtBold.Get(), br, tg.title, D2D1::RectF(104.0f + ox, tg.y, 380.0f + ox, tg.y + 32.0f), D2DUI::WithAlpha(D2DUI::COL_TEXT, tg.lockedOff ? alpha * 0.7f : alpha));
        D2DUI::DrawTextBox(rt, g_fmtSmall.Get(), br, tg.desc, D2D1::RectF(384.0f + ox, tg.y, 590.0f + ox, tg.y + 32.0f), D2DUI::WithAlpha(D2DUI::COL_TEXT_MUTED, alpha));

        if (tg.id == HIT_TOGGLE_AUTOSTART) {
            D2D1_RECT_F badgeRect = D2D1::RectF(594.0f + ox, tg.y + 3.0f, 708.0f + ox, tg.y + 29.0f);
            bool isOn = (tg.val > 0.5f);
            float hov = GetHover(HIT_TOGGLE_AUTOSTART);
            D2D1_COLOR_F bgCol = isOn ? D2DUI::WithAlpha(D2DUI::COL_GREEN, (0.16f + 0.10f * hov) * alpha)
                                      : D2DUI::WithAlpha(D2DUI::COL_SURFACE_LIGHT, (0.4f + 0.3f * hov) * alpha);
            D2D1_COLOR_F borderCol = isOn ? D2DUI::WithAlpha(D2DUI::COL_GREEN, (0.8f + 0.2f * hov) * alpha)
                                          : D2DUI::WithAlpha(D2DUI::COL_BORDER, (0.6f + 0.3f * hov) * alpha);
            D2D1_COLOR_F txtCol = isOn ? D2DUI::WithAlpha(D2DUI::COL_GREEN, alpha)
                                       : D2DUI::WithAlpha(D2DUI::COL_TEXT_MUTED, alpha);
            D2DUI::DrawRoundCard(rt, br, badgeRect, 6.0f, bgCol, borderCol, 1.0f);
            D2DUI::DrawTextBox(rt, g_fmtCenterBold.Get(), br, isOn ? (tg.lockedOff ? L"🔒 BẬT" : L"🚀 BẬT") : L"⏸ TẮT", badgeRect, txtCol);
        }
    }

    D2D1_RECT_F pRow = D2D1::RectF(36.0f + ox, 554, 724.0f + ox, 598);
    if (canHit) PushHit(isLocked ? HIT_BTN_EMERGENCY_TIER2 : HIT_BTN_PANIC_TAB3, pRow);
    D2DUI::DrawRoundCard(rt, br, pRow, 10.0f, D2DUI::WithAlpha(D2DUI::LerpColor(D2DUI::WithAlpha(D2DUI::COL_RED, 0.16f), D2DUI::COL_RED, GetHover(isLocked ? HIT_BTN_EMERGENCY_TIER2 : HIT_BTN_PANIC_TAB3) * 0.7f), alpha), D2DUI::WithAlpha(D2DUI::COL_RED, 0.6f * alpha), 1.0f);
    D2DUI::DrawTextBox(rt, g_fmtCenterBold.Get(), br,
        isLocked ? L"🔐 Đang trong Giờ Khóa — Tắt Khẩn Cấp (Chờ 3 phút + gõ 64 ký tự)"
                 : L"🚨 THOÁT KHẨN CẤP TOÀN BỘ (Dừng tức thì - Ctrl+Shift+F12)",
        pRow, D2DUI::WithAlpha(D2DUI::COL_TEXT, alpha));
}

void RenderOverlays(ID2D1RenderTarget* rt, ID2D1SolidColorBrush* br) {
    float a = g_spOverlayAlpha.value;
    if (a <= 0.005f) return;

    D2D1_RECT_F full = D2D1::RectF(0, 0, LOGICAL_W, LOGICAL_H);
    br->SetColor(D2D1::ColorF(0, 0, 0, 0.78f * a));
    rt->FillRectangle(full, br);

    D2D1_RECT_F box = D2D1::RectF(110, 80, 650, 540);
    D2DUI::DrawRoundCard(rt, br, box, 18.0f, D2DUI::WithAlpha(D2DUI::COL_SURFACE, a), D2DUI::WithAlpha(D2DUI::COL_ACCENT, a), 1.5f);

    if (g_showStartupOverlay) {
        D2DUI::DrawTextBox(rt, g_fmtTitle.Get(), br, L"🌅 Chào ngày mới! Kế hoạch hôm nay", D2D1::RectF(130, 96, 630, 134), D2DUI::WithAlpha(D2DUI::COL_ACCENT, a));
        D2DUI::DrawTextBox(rt, g_fmtSmall.Get(), br, L"Đây là những việc bạn đã ghi lại trước khi tắt máy. Hãy sẵn sàng chinh phục!", D2D1::RectF(130, 134, 630, 156), D2DUI::WithAlpha(D2DUI::COL_TEXT_MUTED, a));

        D2D1_RECT_F tClip = D2D1::RectF(130, 166, 630, 440);
        rt->PushAxisAlignedClip(tClip, D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
        int shown = 0;
        for (int i = 0; i < (int)g_tasks.size(); ++i) {
            if (g_tasks[i].completed) continue;
            float ry = 166.0f + shown * 46.0f;
            if (ry + 40.0f > 440.0f) break;
            D2D1_RECT_F rc = D2D1::RectF(130, ry, 630, ry + 40.0f);
            int hid = HIT_STARTUP_TASK_BASE + i;
            PushHit(hid, rc);
            D2DUI::DrawRoundCard(rt, br, rc, 8.0f, D2DUI::WithAlpha(D2DUI::COL_SURFACE_LIGHT, a), D2DUI::WithAlpha(D2DUI::COL_BORDER, a), 1.0f);
            D2DUI::DrawTextBox(rt, g_fmtBold.Get(), br, L"📌 " + g_tasks[i].text, D2D1::RectF(rc.left + 14, rc.top, rc.right - 14, rc.bottom), D2DUI::WithAlpha(D2DUI::COL_TEXT, a));
            shown++;
        }
        if (shown == 0) {
            D2DUI::DrawTextBox(rt, g_fmtCenterBold.Get(), br, L"✨ Bạn đã hoàn thành hết mục tiêu trước đó!", tClip, D2DUI::WithAlpha(D2DUI::COL_GREEN, a));
        }
        rt->PopAxisAlignedClip();

        D2D1_RECT_F bStart = D2D1::RectF(130, 464, 390, 510);
        D2D1_RECT_F bEdit  = D2D1::RectF(406, 464, 630, 510);
        PushHit(HIT_STARTUP_START_NOW, bStart);
        PushHit(HIT_STARTUP_EDIT_TASKS, bEdit);

        D2DUI::DrawRoundCard(rt, br, bStart, 10.0f, D2DUI::WithAlpha(D2DUI::COL_GREEN, a), D2D1::ColorF(0, 0, 0, 0), 0.0f);
        D2DUI::DrawTextBox(rt, g_fmtCenterBold.Get(), br, L"🚀 Bắt đầu tập trung ngay", bStart, D2DUI::WithAlpha(D2DUI::COL_TEXT, a));
        D2DUI::DrawRoundCard(rt, br, bEdit, 10.0f, D2DUI::WithAlpha(D2DUI::COL_SURFACE_LIGHT, a), D2DUI::WithAlpha(D2DUI::COL_BORDER, a), 1.0f);
        D2DUI::DrawTextBox(rt, g_fmtCenterBold.Get(), br, L"📝 Xem / Sửa kế hoạch", bEdit, D2DUI::WithAlpha(D2DUI::COL_TEXT, a));
    } else if (g_showExitOverlay) {
        D2DUI::DrawTextBox(rt, g_fmtTitle.Get(), br, L"🌙 Chuẩn bị nghỉ & Ghi việc lần sau", D2D1::RectF(130, 96, 630, 134), D2DUI::WithAlpha(D2DUI::COL_AMBER, a));
        D2DUI::DrawTextBox(rt, g_fmtSmall.Get(), br, L"Bạn có muốn ghi lại việc cần làm cho lần mở máy sau để không quên không?", D2D1::RectF(130, 134, 630, 156), D2DUI::WithAlpha(D2DUI::COL_TEXT_MUTED, a));

        int leftTasks = 0;
        for (const auto& t : g_tasks) if (!t.completed) leftTasks++;
        WCHAR statBuf[128];
        swprintf_s(statBuf, L"📊 Thống kê hôm nay:\n• Thời gian tập trung: %d phút\n• Phiên hoàn thành: %d\n• Việc còn dang dở: %d",
            g_stats.todayFocusSeconds / 60, g_stats.sessionsCompleted, leftTasks);
        D2DUI::DrawRoundCard(rt, br, D2D1::RectF(130, 172, 630, 290), 12.0f, D2DUI::WithAlpha(D2DUI::COL_SURFACE_LIGHT, a), D2DUI::WithAlpha(D2DUI::COL_BORDER, a), 1.0f);
        D2DUI::DrawTextBox(rt, g_fmtNormal.Get(), br, statBuf, D2D1::RectF(150, 182, 610, 280), D2DUI::WithAlpha(D2DUI::COL_TEXT, a));

        D2D1_RECT_F bWrite = D2D1::RectF(130, 316, 630, 360);
        D2D1_RECT_F bIsl   = D2D1::RectF(130, 372, 630, 416);
        D2D1_RECT_F bQuit  = D2D1::RectF(130, 428, 370, 472);
        D2D1_RECT_F bCanc  = D2D1::RectF(386, 428, 630, 472);

        PushHit(HIT_EXIT_WRITE_PLAN, bWrite);
        PushHit(HIT_EXIT_ISLAND_MODE, bIsl);
        PushHit(HIT_EXIT_QUIT_NOW, bQuit);
        PushHit(HIT_EXIT_CANCEL, bCanc);

        D2DUI::DrawRoundCard(rt, br, bWrite, 10.0f, D2DUI::WithAlpha(D2DUI::COL_ACCENT, a), D2D1::ColorF(0, 0, 0, 0), 0.0f);
        D2DUI::DrawTextBox(rt, g_fmtCenterBold.Get(), br, L"📝 Ghi kế hoạch lần sau", bWrite, D2DUI::WithAlpha(D2DUI::COL_TEXT, a));
        D2DUI::DrawRoundCard(rt, br, bIsl, 10.0f, D2DUI::WithAlpha(D2DUI::COL_SURFACE_LIGHT, a), D2DUI::WithAlpha(D2DUI::COL_BORDER, a), 1.0f);
        D2DUI::DrawTextBox(rt, g_fmtCenterBold.Get(), br, L"🏝️ Chạy Dynamic Island", bIsl, D2DUI::WithAlpha(D2DUI::COL_TEXT, a));
        D2DUI::DrawRoundCard(rt, br, bQuit, 10.0f, D2DUI::WithAlpha(D2DUI::COL_RED, 0.85f * a), D2D1::ColorF(0, 0, 0, 0), 0.0f);
        D2DUI::DrawTextBox(rt, g_fmtCenterBold.Get(), br, L"🚪 Lưu & Thoát hẳn", bQuit, D2DUI::WithAlpha(D2DUI::COL_TEXT, a));
        D2DUI::DrawRoundCard(rt, br, bCanc, 10.0f, D2DUI::WithAlpha(D2DUI::COL_SURFACE_LIGHT, a), D2DUI::WithAlpha(D2DUI::COL_BORDER, a), 1.0f);
        D2DUI::DrawTextBox(rt, g_fmtCenterBold.Get(), br, L"Hủy bỏ", bCanc, D2DUI::WithAlpha(D2DUI::COL_TEXT_MUTED, a));
    } else if (g_showEmergencyOverlay) {
        auto now = std::chrono::steady_clock::now();
        int elapsedSec = (int)std::chrono::duration_cast<std::chrono::seconds>(now - g_emergStart).count();
        int waitRemain = (std::max)(0, 180 - elapsedSec);

        D2DUI::DrawTextBox(rt, g_fmtTitle.Get(), br, L"🔐 Tắt Khẩn Cấp Toàn Bộ", D2D1::RectF(130, 96, 630, 134), D2DUI::WithAlpha(D2DUI::COL_RED, a));
        D2DUI::DrawTextBox(rt, g_fmtSmall.Get(), br, L"Để xử lý xung đột phần mềm ngay mà vẫn giữ khóa phim AI/TikTok, hãy dùng An Toàn Kỹ Thuật.", D2D1::RectF(130, 132, 630, 156), D2DUI::WithAlpha(D2DUI::COL_TEXT_MUTED, a));

        if (waitRemain > 0) {
            WCHAR cBuf[32];
            swprintf_s(cBuf, L"%02d:%02d", waitRemain / 60, waitRemain % 60);
            D2DUI::DrawRoundCard(rt, br, D2D1::RectF(130, 190, 630, 390), 14.0f, D2DUI::WithAlpha(D2DUI::COL_SURFACE_LIGHT, a), D2DUI::WithAlpha(D2DUI::COL_RED, 0.5f * a), 1.2f);
            D2DUI::DrawTextBox(rt, g_fmtTimer.Get(), br, cBuf, D2D1::RectF(150, 224, 610, 304), D2DUI::WithAlpha(D2DUI::COL_RED, a));
            D2DUI::DrawTextBox(rt, g_fmtCenterBold.Get(), br, L"Vui lòng chờ hết thời gian làm nguội 3 phút\ntrước khi mã xác nhận 64 ký tự xuất hiện.", D2D1::RectF(150, 308, 610, 368), D2DUI::WithAlpha(D2DUI::COL_TEXT, a));
        } else {
            D2D1_RECT_F codeCard = D2D1::RectF(130, 174, 630, 256);
            D2DUI::DrawRoundCard(rt, br, codeCard, 12.0f, D2DUI::WithAlpha(D2DUI::COL_BG, a), D2DUI::WithAlpha(D2DUI::COL_BORDER, a), 1.2f);
            std::wstring row1 = g_emergChallenge.substr(0, 32);
            std::wstring row2 = g_emergChallenge.size() > 32 ? g_emergChallenge.substr(32, 32) : L"";
            D2DUI::DrawTextBox(rt, g_fmtMono.Get(), br, row1, D2D1::RectF(140, 184, 620, 214), D2DUI::WithAlpha(D2DUI::COL_AMBER, a));
            D2DUI::DrawTextBox(rt, g_fmtMono.Get(), br, row2, D2D1::RectF(140, 218, 620, 248), D2DUI::WithAlpha(D2DUI::COL_AMBER, a));

            D2DUI::DrawTextBox(rt, g_fmtSmall.Get(), br, L"Gõ tay chính xác 64 ký tự bên trên (đã khóa Ctrl+V):", D2D1::RectF(130, 268, 520, 290), D2DUI::WithAlpha(D2DUI::COL_TEXT, a));
            WCHAR pBuf[32];
            swprintf_s(pBuf, L"%d / 64 ký tự", (int)g_emergInput.size());
            D2DUI::DrawTextBox(rt, g_fmtSmall.Get(), br, pBuf, D2D1::RectF(530, 268, 630, 290), D2DUI::WithAlpha(g_emergInput == g_emergChallenge ? D2DUI::COL_GREEN : D2DUI::COL_TEXT_MUTED, a));

            D2D1_RECT_F inpRc = D2D1::RectF(130, 296, 630, 342);
            PushHit(HIT_EMERG_INPUT_BOX, inpRc);
            DrawD2DTextInput(rt, br, g_fmtSmall.Get(), inpRc, g_emergInput, L"Nhấn vào đây và gõ tay mã xác nhận...", g_emergInputFocused, g_emergCaret, g_emergCaretBlink, a);

            bool matched = (g_emergInput == g_emergChallenge && !g_emergChallenge.empty());
            D2D1_RECT_F bConf = D2D1::RectF(130, 368, 630, 412);
            if (matched) PushHit(HIT_EMERG_CONFIRM, bConf);
            D2DUI::DrawRoundCard(rt, br, bConf, 10.0f, D2DUI::WithAlpha(matched ? D2DUI::COL_RED : D2DUI::COL_SURFACE_LIGHT, matched ? a : a * 0.55f), D2DUI::WithAlpha(matched ? D2DUI::COL_RED : D2DUI::COL_BORDER, a), 1.0f);
            D2DUI::DrawTextBox(rt, g_fmtCenterBold.Get(), br, matched ? L"✓ Mã khớp — Tắt hẳn toàn bộ ngay" : L"Chưa khớp mã 64 ký tự", bConf, D2DUI::WithAlpha(matched ? D2DUI::COL_TEXT : D2DUI::COL_TEXT_MUTED, a));
        }

        D2D1_RECT_F bCanc = D2D1::RectF(130, 464, 630, 508);
        PushHit(HIT_EMERG_CANCEL, bCanc);
        D2DUI::DrawRoundCard(rt, br, bCanc, 10.0f, D2DUI::WithAlpha(D2DUI::COL_GREEN, 0.22f * a), D2DUI::WithAlpha(D2DUI::COL_GREEN, 0.65f * a), 1.0f);
        D2DUI::DrawTextBox(rt, g_fmtCenterBold.Get(), br, L"← Hủy bỏ & Quay lại tập trung", bCanc, D2DUI::WithAlpha(D2DUI::COL_TEXT, a));
    }
}

void RenderMainScene(ID2D1RenderTarget* rt, ID2D1SolidColorBrush* br) {
    g_hitItems.clear();
    rt->BeginDraw();
    rt->Clear(D2DUI::COL_BG);

    // Minimal Calm Header (no Panic button clutter)
    D2DUI::DrawTextBox(rt, g_fmtTitle.Get(), br, L"🎯 Focus Pro", D2D1::RectF(28, 12, 176, 44), D2DUI::COL_TEXT);

    bool isSchedLock = IsHardcoreLockActive();
    D2D1_COLOR_F stCol = g_techSafeMode ? D2DUI::COL_AMBER : (isSchedLock ? D2DUI::COL_RED : (g_isFocusing ? (g_pomodoroState == PomodoroState::Break ? D2DUI::COL_ACCENT : D2DUI::COL_GREEN) : D2DUI::COL_TEXT_MUTED));
    std::wstring stText = g_techSafeMode ? L"🛠️ An toàn KT" : (isSchedLock ? L"🔒 Giờ Khóa" : (g_isFocusing ? (g_pomodoroState == PomodoroState::Break ? L"☕ Nghỉ ngơi" : L"● Tập trung") : L"🔓 Tự do"));
    D2DUI::DrawRoundCard(rt, br, D2D1::RectF(176, 16, 294, 42), 13.0f, D2DUI::WithAlpha(stCol, 0.14f), D2DUI::WithAlpha(stCol, 0.45f), 1.0f);
    D2DUI::DrawTextBox(rt, g_fmtCenterSmall.Get(), br, stText, D2D1::RectF(176, 16, 294, 42), stCol);

    WCHAR statMini[64];
    swprintf_s(statMini, L"🔥 %d ngày  •  ⏱ %dp hôm nay", g_stats.streakDays, g_stats.todayFocusSeconds / 60);
    D2DUI::DrawTextBox(rt, g_fmtCenterSmall.Get(), br, statMini, D2D1::RectF(304, 16, 584, 42), D2DUI::COL_TEXT_MUTED);

    D2D1_RECT_F rIslandBtn = D2D1::RectF(592, 15, 732, 43);
    PushHit(HIT_BTN_ISLAND_TOGGLE, rIslandBtn);
    D2D1_COLOR_F islBtnBg = g_islandDocked ? D2DUI::WithAlpha(D2DUI::COL_ACCENT, 0.22f) : D2DUI::LerpColor(D2DUI::COL_SURFACE, D2DUI::COL_SURFACE_LIGHT, GetHover(HIT_BTN_ISLAND_TOGGLE));
    D2DUI::DrawRoundCard(rt, br, rIslandBtn, 14.0f, islBtnBg, g_islandDocked ? D2DUI::COL_ACCENT : D2DUI::COL_BORDER, 1.0f);
    D2DUI::DrawTextBox(rt, g_fmtCenterSmall.Get(), br, g_islandDocked ? L"🏝️ Island: BẬT" : L"🏝️ Island: TẮT", rIslandBtn, D2DUI::COL_TEXT);

    // 4-Tab Navigation Bar (evenly spaced across 28..732)
    float tabW = 170.0f, tabGap = 8.0f, tabStride = tabW + tabGap;
    float pillX = 28.0f + g_spTabPos.value * tabStride;
    D2DUI::DrawRoundCard(rt, br, D2D1::RectF(pillX, 56, pillX + tabW, 88), 10.0f, D2DUI::WithAlpha(D2DUI::COL_ACCENT, 0.20f), D2DUI::WithAlpha(D2DUI::COL_ACCENT, 0.85f), 1.0f);

    int pendingTasks = 0;
    for (const auto& t : g_tasks) if (!t.completed) pendingTasks++;
    std::wstring tab1Lbl = pendingTasks > 0 ? (L"📝 Kế Hoạch (" + std::to_wstring(pendingTasks) + L")") : L"📝 Kế Hoạch";
    std::wstring tab2Lbl = isSchedLock ? L"🔒 Giờ Khóa" : L"📅 Giờ Khóa";
    std::wstring tabLabels[4] = { L"⏱ Tập Trung", tab1Lbl, tab2Lbl, L"🛡️ Chặn & Cài Đặt" };
    int tabIds[4] = { HIT_TAB_0, HIT_TAB_1, HIT_TAB_2, HIT_TAB_3 };
    for (int i = 0; i < 4; ++i) {
        D2D1_RECT_F tr = D2D1::RectF(28.0f + i * tabStride, 56, 28.0f + i * tabStride + tabW, 88);
        PushHit(tabIds[i], tr);
        D2DUI::DrawTextBox(rt, g_fmtCenterBold.Get(), br, tabLabels[i], tr, (i == g_currentTab) ? D2DUI::COL_TEXT : D2DUI::COL_TEXT_MUTED);
    }

    br->SetColor(D2DUI::COL_BORDER);
    rt->DrawLine(D2D1::Point2F(28, 98), D2D1::Point2F(732, 98), br, 1.0f);

    // ================= SINGLE-PAGE DIRECT2D CONTENT (NO OVERDRAW) =================
    D2D1_RECT_F pageClip = D2D1::RectF(24.0f, 100.0f, 736.0f, 612.0f);
    rt->PushAxisAlignedClip(pageClip, D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);

    if (g_currentTab == 0) RenderTab0(rt, br, 0.0f, 1.0f, true);
    else if (g_currentTab == 1) RenderTab1(rt, br, 0.0f, 1.0f, true);
    else if (g_currentTab == 2) RenderTab2(rt, br, 0.0f, 1.0f, true);
    else if (g_currentTab == 3) RenderTab3(rt, br, 0.0f, 1.0f, true);

    rt->PopAxisAlignedClip();

    if (g_showStartupOverlay || g_showExitOverlay || g_showEmergencyOverlay || g_spOverlayAlpha.value > 0.01f) {
        if (g_showStartupOverlay || g_showExitOverlay || g_showEmergencyOverlay) g_hitItems.clear();
        RenderOverlays(rt, br);
    }
}

void RenderMainWindow() {
    if (!g_hWnd || !IsWindowVisible(g_hWnd) || IsIconic(g_hWnd)) return;
    EnsureMainRenderTarget();
    if (!g_mainRT || !g_mainBrush) return;
    RenderMainScene(g_mainRT.Get(), g_mainBrush.Get());
    if (g_mainRT->EndDraw() == D2DERR_RECREATE_TARGET) {
        g_mainRT.Reset();
        g_mainBrush.Reset();
    }
}

// ================= CLICK HANDLER =================
void HandleHitClick(int id) {
    if (id == HIT_NONE) return;
    bool isSchedLock = IsHardcoreLockActive();

    if (id == HIT_SCH_COMMIT_NOW) {
        g_lockCommitDeadline = 0;
        SyncBridgePolicy();
        TriggerIslandAlert(AlertKind::Blocked, L"🔒 Đã vào Khung Giờ Khóa", g_schedStatus.activeLabel + L" • TikTok & phim AI đã khóa!", 4000);
        WakeAnimations();
        return;
    }

    // Emergency Tier-2 Modal Actions
    if (id == HIT_EMERG_CANCEL) { g_showEmergencyOverlay = false; g_emergInputFocused = false; WakeAnimations(); return; }
    if (id == HIT_EMERG_CONFIRM) {
        if (g_emergInput == g_emergChallenge && !g_emergChallenge.empty()) {
            g_emergencyAuthorized = true;
            Storage::LogEvent(L"TAT KHAN CAP TOAN BO", L"Nguoi dung da hoan thanh thu thach 3 phut + 64 ky tu.");
            SyncBridgePolicy();
            PanicEmergencyStop();
        }
        return;
    }

    if (id == HIT_BTN_PANIC_TAB3) {
        if (isSchedLock) OpenEmergencyOverlay();
        else PanicEmergencyStop();
        return;
    }
    if (id == HIT_BTN_TECH_SAFE) { ToggleTechSafeMode(); return; }
    if (id == HIT_BTN_EMERGENCY_TIER2) { OpenEmergencyOverlay(); return; }
    if (id == HIT_BTN_OPEN_EXT_DIR) {
        std::wstring extDir = Storage::GetAppDirectory() + L"\\..\\..\\FocusExtension";
        if (GetFileAttributesW(extDir.c_str()) == INVALID_FILE_ATTRIBUTES) {
            extDir = Storage::GetAppDirectory() + L"\\FocusExtension";
        }
        ShellExecuteW(g_hWnd, L"open", extDir.c_str(), NULL, NULL, SW_SHOWNORMAL);
        return;
    }

    if (id == HIT_TAB_0) { SwitchTab(0); return; }
    if (id == HIT_TAB_1) { SwitchTab(1); return; }
    if (id == HIT_TAB_2) { SwitchTab(2); return; }
    if (id == HIT_TAB_3) { SwitchTab(3); return; }
    if (id == HIT_BTN_ISLAND_TOGGLE) { SetIslandDocked(!g_islandDocked); return; }

    // Tab 2 Schedule Composer & List Actions (blocked during active lock)
    if (!isSchedLock) {
        auto syncDraftTexts = []() {
            g_draftStartText = Storage::FormatMinutesHHMM(g_draftStartMin);
            g_draftStartCaret = (int)g_draftStartText.size();
            g_draftEndText = Storage::FormatMinutesHHMM(g_draftEndMin);
            g_draftEndCaret = (int)g_draftEndText.size();
        };
        if (id == HIT_SCH_START_MINUS) { CommitScheduleTimeInputs(); g_draftStartMin = (g_draftStartMin + 1440 - 15) % 1440; syncDraftTexts(); WakeAnimations(); return; }
        if (id == HIT_SCH_START_PLUS)  { CommitScheduleTimeInputs(); g_draftStartMin = (g_draftStartMin + 15) % 1440; syncDraftTexts(); WakeAnimations(); return; }
        if (id == HIT_SCH_START_BOX)   { g_draftStartFocused = true; g_draftEndFocused = false; g_draftStartCaret = (int)g_draftStartText.size(); g_draftCaretBlink = 0.5f; WakeAnimations(); return; }
        if (id == HIT_SCH_END_MINUS)   { CommitScheduleTimeInputs(); g_draftEndMin = (g_draftEndMin + 1440 - 15) % 1440; syncDraftTexts(); WakeAnimations(); return; }
        if (id == HIT_SCH_END_PLUS)    { CommitScheduleTimeInputs(); g_draftEndMin = (g_draftEndMin + 15) % 1440; syncDraftTexts(); WakeAnimations(); return; }
        if (id == HIT_SCH_END_BOX)     { g_draftEndFocused = true; g_draftStartFocused = false; g_draftEndCaret = (int)g_draftEndText.size(); g_draftCaretBlink = 0.5f; WakeAnimations(); return; }
        if (id >= HIT_SCH_DAY_BASE && id < HIT_SCH_DAY_BASE + 7) {
            int bit = id - HIT_SCH_DAY_BASE;
            uint8_t next = g_draftDayMask ^ (uint8_t)(1 << bit);
            if (next != 0) g_draftDayMask = next;
            WakeAnimations();
            return;
        }
        if (id == HIT_SCH_ADD) {
            CommitScheduleTimeInputs();
            g_draftStartFocused = false;
            g_draftEndFocused = false;
            if (g_draftDayMask == 0) g_draftDayMask = 0x7F;
            g_schedules.push_back({ g_draftStartMin, g_draftEndMin, g_draftDayMask, true });
            Storage::SaveSchedules(g_schedules);
            ScheduleStatus nowSt = Storage::IsScheduleLockedNow(g_schedules);
            if (!IsHardcoreLockActive() && nowSt.locked) {
                g_lockCommitDeadline = GetTickCount64() + 15000;
            }
            SyncBridgePolicy();
            PlaySound(TEXT("SystemAsterisk"), NULL, SND_ALIAS | SND_ASYNC);
            if (g_lockCommitDeadline != 0) {
                TriggerIslandAlert(AlertKind::Motivation, L"⏳ Sắp kích hoạt Khóa cứng (15s)", L"Gạt tắt hoặc xóa ngay ở tab Giờ Khóa nếu bạn bấm nhầm.", 4500);
            } else {
                TriggerIslandAlert(AlertKind::SessionComplete, L"📅 Đã lưu khung giờ khóa", Storage::FormatMinutesHHMM(g_draftStartMin) + L" → " + Storage::FormatMinutesHHMM(g_draftEndMin) + L" (" + Storage::FormatDayMask(g_draftDayMask) + L")", 4000);
            }
            WakeAnimations();
            return;
        }
        if (id >= HIT_SCH_TOGGLE_BASE && id < HIT_SCH_DEL_BASE) {
            int idx = id - HIT_SCH_TOGGLE_BASE;
            if (idx >= 0 && idx < (int)g_schedules.size()) {
                g_schedules[idx].enabled = !g_schedules[idx].enabled;
                Storage::SaveSchedules(g_schedules);
                ScheduleStatus nowSt = Storage::IsScheduleLockedNow(g_schedules);
                if (!IsHardcoreLockActive() && nowSt.locked) {
                    g_lockCommitDeadline = GetTickCount64() + 15000;
                    TriggerIslandAlert(AlertKind::Motivation, L"⏳ Sắp kích hoạt Khóa cứng (15s)", L"Gạt tắt ngay nếu bạn bấm nhầm khung giờ.", 4500);
                } else if (!nowSt.locked) {
                    g_lockCommitDeadline = 0;
                    if (g_islandAlertActive && g_alertKind == AlertKind::Motivation) g_islandAlertActive = false;
                }
                SyncBridgePolicy();
                WakeAnimations();
            }
            return;
        }
        if (id >= HIT_SCH_DEL_BASE && id < HIT_SCH_DEL_BASE + 200) {
            int idx = id - HIT_SCH_DEL_BASE;
            if (idx >= 0 && idx < (int)g_schedules.size()) {
                g_schedules.erase(g_schedules.begin() + idx);
                Storage::SaveSchedules(g_schedules);
                SyncBridgePolicy();
                if (!g_schedStatus.locked && g_islandAlertActive && g_alertKind == AlertKind::Motivation) g_islandAlertActive = false;
                WakeAnimations();
            }
            return;
        }
    }

    if (id == HIT_MODE_POMODORO) { g_settings.timerMode = TimerMode::Pomodoro; ResetTimer(); Storage::SaveConfig(g_settings, g_stats); return; }
    if (id == HIT_MODE_CONTINUOUS) { g_settings.timerMode = TimerMode::Continuous; ResetTimer(); Storage::SaveConfig(g_settings, g_stats); return; }
    if (id == HIT_MODE_CUSTOM) { g_settings.timerMode = TimerMode::Custom; ResetTimer(); Storage::SaveConfig(g_settings, g_stats); return; }

    if (id == HIT_CUSTOM_MIN_MINUS) {
        g_settings.customMinutes = (std::max)(1, g_settings.customMinutes - 5);
        ResetTimer();
        Storage::SaveConfig(g_settings, g_stats);
        WakeAnimations();
        return;
    }
    if (id == HIT_CUSTOM_MIN_PLUS) {
        g_settings.customMinutes = (std::min)(240, g_settings.customMinutes + 5);
        ResetTimer();
        Storage::SaveConfig(g_settings, g_stats);
        WakeAnimations();
        return;
    }
    if (id == HIT_CUSTOM_MIN_BOX) {
        if (g_settings.customMinutes < 25) g_settings.customMinutes = 25;
        else if (g_settings.customMinutes < 45) g_settings.customMinutes = 45;
        else if (g_settings.customMinutes < 60) g_settings.customMinutes = 60;
        else if (g_settings.customMinutes < 90) g_settings.customMinutes = 90;
        else g_settings.customMinutes = 15;
        ResetTimer();
        Storage::SaveConfig(g_settings, g_stats);
        WakeAnimations();
        return;
    }

    if (id == HIT_BTN_ACTIVE_TASK_DONE) {
        for (auto& t : g_tasks) if (!t.completed) { t.completed = true; break; }
        Storage::SaveTasks(g_tasks);
        PlaySound(TEXT("SystemAsterisk"), NULL, SND_ALIAS | SND_ASYNC);
        WakeAnimations();
        return;
    }
    if (id == HIT_BTN_ACTIVE_TASK_GOTO) { SwitchTab(1); return; }
    if (id == HIT_BTN_START_PAUSE) { ToggleFocus(); return; }
    if (id == HIT_BTN_RESET) { ResetTimer(); return; }
    if (id == HIT_BTN_BREATHE) { g_isBreathing = !g_isBreathing; g_breathCycleSec = 0.0f; WakeAnimations(); return; }
    if (id == HIT_BTN_SOUND) { CycleAmbientSound(); return; }
    if (id == HIT_BTN_RANDOM_QUOTE) { g_currentQuote = GetRandomQuote(); WakeAnimations(); return; }

    if (id == HIT_INPUT_TASK_BOX) {
        g_inputTaskFocused = true;
        g_inputKwFocused = false;
        g_taskCaret = (int)g_inputTaskText.size();
        g_caretBlink = 0.5f;
        WakeAnimations();
        return;
    }
    if (id == HIT_BTN_ADD_TASK) { AddTaskFromInput(); return; }

    if (id == HIT_BTN_CLEAR_DONE) {
        std::vector<TaskItem> rem;
        for (const auto& t : g_tasks) if (!t.completed) rem.push_back(t);
        g_tasks = std::move(rem);
        Storage::SaveTasks(g_tasks);
        WakeAnimations();
        return;
    }
    if (id == HIT_BTN_SAVE_TASKS) {
        Storage::SaveTasks(g_tasks);
        TriggerIslandAlert(AlertKind::SessionComplete, L"💾 Đã lưu kế hoạch", L"Danh sách việc sẽ tự động hiện lại khi bạn mở máy lần tới!", 4500);
        return;
    }
    if (id == HIT_TOGGLE_ASK_ON_EXIT) {
        g_settings.askTasksOnExit = !g_settings.askTasksOnExit;
        Storage::SaveConfig(g_settings, g_stats);
        WakeAnimations();
        return;
    }
    if (id == HIT_BTN_PREPARE_SHUTDOWN) {
        Storage::SaveTasks(g_tasks);
        Storage::SaveConfig(g_settings, g_stats);
        g_showExitOverlay = true;
        WakeAnimations();
        return;
    }
    if (id >= HIT_TASK_TOGGLE_BASE && id < HIT_TASK_PIN_BASE) {
        int idx = id - HIT_TASK_TOGGLE_BASE;
        if (idx >= 0 && idx < (int)g_tasks.size()) {
            g_tasks[idx].completed = !g_tasks[idx].completed;
            Storage::SaveTasks(g_tasks);
            WakeAnimations();
        }
        return;
    }
    if (id >= HIT_TASK_PIN_BASE && id < HIT_TASK_DEL_BASE) {
        int idx = id - HIT_TASK_PIN_BASE;
        if (idx > 0 && idx < (int)g_tasks.size()) {
            TaskItem item = g_tasks[idx];
            g_tasks.erase(g_tasks.begin() + idx);
            g_tasks.insert(g_tasks.begin(), item);
            Storage::SaveTasks(g_tasks);
            WakeAnimations();
        }
        return;
    }
    if (id >= HIT_TASK_DEL_BASE && id < HIT_KW_DEL_BASE) {
        int idx = id - HIT_TASK_DEL_BASE;
        if (idx >= 0 && idx < (int)g_tasks.size()) {
            g_tasks.erase(g_tasks.begin() + idx);
            Storage::SaveTasks(g_tasks);
            WakeAnimations();
        }
        return;
    }

    if (id == HIT_BTN_OPEN_LOG) {
        std::wstring logPath = Storage::GetAppDirectory() + L"\\log.txt";
        ShellExecuteW(g_hWnd, L"open", logPath.c_str(), NULL, NULL, SW_SHOWNORMAL);
        return;
    }
    if (id == HIT_SUBTAB_BLACKLIST) { g_keywordSubTab = 0; WakeAnimations(); return; }
    if (id == HIT_SUBTAB_WHITELIST) { g_keywordSubTab = 1; WakeAnimations(); return; }
    if (id == HIT_INPUT_KW_BOX) {
        g_inputKwFocused = true;
        g_inputTaskFocused = false;
        g_kwCaret = (int)g_inputKwText.size();
        g_kwCaretBlink = 0.5f;
        WakeAnimations();
        return;
    }
    if (id == HIT_BTN_ADD_KW) {
        if (!(isSchedLock && g_keywordSubTab == 1)) AddKeywordFromInput();
        return;
    }
    if (id == HIT_BTN_RESET_KW) {
        if (isSchedLock) return;
        if (g_keywordSubTab == 0) {
            DeleteFileW((Storage::GetAppDirectory() + L"\\blacklist.txt").c_str());
            g_blacklist = Storage::LoadBlacklist();
        } else {
            DeleteFileW((Storage::GetAppDirectory() + L"\\whitelist.txt").c_str());
            g_whitelist = Storage::LoadWhitelist();
        }
        g_blocker.UpdateLists(g_blacklist, g_whitelist);
        SyncBridgePolicy();
        WakeAnimations();
        return;
    }
    if (id >= HIT_KW_DEL_BASE && id < HIT_STARTUP_TASK_BASE) {
        if (isSchedLock && g_keywordSubTab == 0) return;
        int idx = id - HIT_KW_DEL_BASE;
        auto& list = (g_keywordSubTab == 0) ? g_blacklist : g_whitelist;
        if (idx >= 0 && idx < (int)list.size()) {
            list.erase(list.begin() + idx);
            if (g_keywordSubTab == 0) Storage::SaveBlacklist(g_blacklist);
            else Storage::SaveWhitelist(g_whitelist);
            g_blocker.UpdateLists(g_blacklist, g_whitelist);
            SyncBridgePolicy();
            WakeAnimations();
        }
        return;
    }
    if (id == HIT_TOGGLE_AUTOSTART) {
        if (isSchedLock && g_autoStartEnabled) return;
        ToggleAutoStart();
        return;
    }
    if (id == HIT_TOGGLE_MOTIVATION) { g_settings.motivationEnabled = !g_settings.motivationEnabled; Storage::SaveConfig(g_settings, g_stats); WakeAnimations(); return; }
    if (id == HIT_TOGGLE_STRICT) {
        if (isSchedLock) return;
        g_settings.strictBlock = !g_settings.strictBlock;
        Storage::SaveConfig(g_settings, g_stats);
        WakeAnimations();
        return;
    }
    if (id == HIT_TOGGLE_EYECARE) { g_settings.eyeCareEnabled = !g_settings.eyeCareEnabled; Storage::SaveConfig(g_settings, g_stats); WakeAnimations(); return; }

    if (id >= HIT_STARTUP_TASK_BASE) {
        int idx = id - HIT_STARTUP_TASK_BASE;
        if (idx >= 0 && idx < (int)g_tasks.size()) {
            g_tasks[idx].completed = !g_tasks[idx].completed;
            Storage::SaveTasks(g_tasks);
            WakeAnimations();
        }
        return;
    }
    if (id == HIT_STARTUP_START_NOW) {
        g_showStartupOverlay = false;
        if (!g_isFocusing) ToggleFocus();
        WakeAnimations();
        return;
    }
    if (id == HIT_STARTUP_EDIT_TASKS) {
        g_showStartupOverlay = false;
        SwitchTab(1);
        WakeAnimations();
        return;
    }

    if (id == HIT_EXIT_WRITE_PLAN) {
        g_showExitOverlay = false;
        SwitchTab(1);
        g_inputTaskFocused = true;
        g_taskCaret = (int)g_inputTaskText.size();
        WakeAnimations();
        return;
    }
    if (id == HIT_EXIT_ISLAND_MODE) {
        g_showExitOverlay = false;
        AddTrayIcon(g_hWnd);
        SetIslandDocked(true);
        ShowWindow(g_hWnd, SW_HIDE);
        return;
    }
    if (id == HIT_EXIT_QUIT_NOW) {
        Storage::SaveConfig(g_settings, g_stats);
        Storage::SaveTasks(g_tasks);
        Storage::SaveBlacklist(g_blacklist);
        Storage::SaveWhitelist(g_whitelist);
        DestroyWindow(g_hWnd);
        return;
    }
    if (id == HIT_EXIT_CANCEL) {
        g_showExitOverlay = false;
        WakeAnimations();
        return;
    }
}

// ================= MAIN WINDOW PROCEDURE =================
LRESULT CALLBACK MainWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_RESTORE_EXISTING:
        RestoreMainWindow();
        return 0;

    case WM_BRIDGE_VIOLATION:
        g_settings.totalViolations++;
        WakeAnimations();
        return 0;

    case WM_CREATE: {
        g_dpi = GetDpiForWindow(hwnd);
        BOOL darkMode = TRUE;
        DwmSetWindowAttribute(hwnd, DWMWA_USE_IMMERSIVE_DARK_MODE, &darkMode, sizeof(darkMode));

        RegisterHotKey(hwnd, HOTKEY_PAUSE_ID,  MOD_ALT | MOD_SHIFT, 0x50);       // Alt + Shift + P
        RegisterHotKey(hwnd, HOTKEY_ISLAND_ID, MOD_ALT | MOD_SHIFT, 0x46);       // Alt + Shift + F
        RegisterHotKey(hwnd, HOTKEY_PANIC_ID,  MOD_CONTROL | MOD_SHIFT, VK_F12); // Ctrl + Shift + F12

        g_hHookFg = SetWinEventHook(EVENT_SYSTEM_FOREGROUND, EVENT_SYSTEM_FOREGROUND, NULL, WinEventProc, 0, 0, WINEVENT_OUTOFCONTEXT | WINEVENT_SKIPOWNPROCESS);
        g_hHookTitle = SetWinEventHook(EVENT_OBJECT_NAMECHANGE, EVENT_OBJECT_NAMECHANGE, NULL, WinEventProc, 0, 0, WINEVENT_OUTOFCONTEXT | WINEVENT_SKIPOWNPROCESS);

        g_lastTickTime = std::chrono::steady_clock::now();
        SetTimer(hwnd, IDT_CLOCK_TIMER, 500, NULL);
        SetTimer(hwnd, IDT_BLOCKER_TIMER, 1000, NULL);

        AddTrayIcon(hwnd);

        if (!g_startupSilent) {
            for (const auto& t : g_tasks) {
                if (!t.completed) {
                    g_showStartupOverlay = true;
                    g_spOverlayAlpha.Snap(0.0f);
                    break;
                }
            }
        }
        SetIslandDocked(true);
        WakeAnimations();
        return 0;
    }

    case WM_ERASEBKGND:
        return 1;

    case WM_DPICHANGED: {
        g_dpi = HIWORD(wParam);
        RECT* prc = (RECT*)lParam;
        SetWindowPos(hwnd, NULL, prc->left, prc->top, prc->right - prc->left, prc->bottom - prc->top, SWP_NOZORDER | SWP_NOACTIVATE);
        if (g_mainRT) g_mainRT->SetDpi((float)g_dpi, (float)g_dpi);
        CleanupIslandResources();
        PositionIslandWindow();
        WakeAnimations();
        return 0;
    }

    case WM_SETTINGCHANGE: {
        if (wParam == SPI_SETWORKAREA || wParam == 0) {
            PositionIslandWindow();
            WakeAnimations();
        }
        return 0;
    }

    case WM_DISPLAYCHANGE: {
        CleanupIslandResources();
        PositionIslandWindow();
        WakeAnimations();
        return 0;
    }

    case WM_SIZE: {
        if (g_mainRT && wParam != SIZE_MINIMIZED) {
            g_mainRT->Resize(D2D1::SizeU(LOWORD(lParam), HIWORD(lParam)));
        }
        return 0;
    }

    case WM_HOTKEY: {
        if (wParam == HOTKEY_PAUSE_ID) ToggleFocus();
        else if (wParam == HOTKEY_ISLAND_ID) SetIslandDocked(!g_islandDocked);
        else if (wParam == HOTKEY_PANIC_ID) {
            if (IsHardcoreLockActive()) {
                RestoreMainWindow();
                SwitchTab(2);
                TriggerIslandAlert(AlertKind::Blocked, L"🔒 Đang trong Giờ Khóa cứng", L"Dùng An Toàn Kỹ Thuật hoặc Tắt Khẩn Cấp (3p + 64 ký tự) ở tab Giờ Khóa.", 5000);
            } else {
                PanicEmergencyStop();
            }
        }
        return 0;
    }

    case WM_TRAYICON: {
        if (lParam == WM_LBUTTONUP) RestoreMainWindow();
        else if (lParam == WM_RBUTTONUP) {
            POINT pt; GetCursorPos(&pt);
            bool isSchedLock = IsHardcoreLockActive();
            HMENU hMenu = CreatePopupMenu();
            AppendMenuW(hMenu, MF_STRING, ID_TRAY_OPEN, L"🏠 Mở Focus Pro");
            AppendMenuW(hMenu, MF_STRING, ID_TRAY_TOGGLE, g_isFocusing ? L"⏸ Tạm dừng (Alt+Shift+P)" : L"▶ Bắt đầu tập trung (Alt+Shift+P)");
            AppendMenuW(hMenu, MF_STRING, ID_TRAY_ISLAND, g_islandDocked ? L"🏝️ Ẩn Dynamic Island (Alt+Shift+F)" : L"🏝️ Hiện Dynamic Island (Alt+Shift+F)");
            AppendMenuW(hMenu, MF_STRING, ID_TRAY_TECH_SAFE, g_techSafeMode ? L"🛠️ An Toàn Kỹ Thuật: [ĐANG BẬT]" : L"🛠️ An Toàn Kỹ Thuật (Ngắt phím/hook)");
            if (!isSchedLock) {
                AppendMenuW(hMenu, MF_STRING, ID_TRAY_AUTOSTART, g_autoStartEnabled ? L"🪟 Khởi động cùng Windows: [ĐANG BẬT]" : L"🪟 Khởi động cùng Windows: [ĐANG TẮT]");
            }
            AppendMenuW(hMenu, MF_SEPARATOR, 0, NULL);
            if (isSchedLock) {
                AppendMenuW(hMenu, MF_STRING, ID_TRAY_EMERGENCY, L"🔐 Tắt Khẩn Cấp Toàn Bộ (3p + 64 ký tự)...");
            } else {
                AppendMenuW(hMenu, MF_STRING, ID_TRAY_PANIC, L"🚨 Thoát Khẩn Cấp (Ctrl+Shift+F12)");
            }
            SetForegroundWindow(hwnd);
            TrackPopupMenu(hMenu, TPM_RIGHTBUTTON, pt.x, pt.y, 0, hwnd, NULL);
            DestroyMenu(hMenu);
        }
        return 0;
    }

    case WM_COMMAND: {
        int id = LOWORD(wParam);
        if (id == ID_TRAY_OPEN) RestoreMainWindow();
        else if (id == ID_TRAY_TOGGLE) ToggleFocus();
        else if (id == ID_TRAY_ISLAND) SetIslandDocked(!g_islandDocked);
        else if (id == ID_TRAY_TECH_SAFE) ToggleTechSafeMode();
        else if (id == ID_TRAY_AUTOSTART) { if (!(IsHardcoreLockActive() && g_autoStartEnabled)) ToggleAutoStart(); }
        else if (id == ID_TRAY_EMERGENCY) OpenEmergencyOverlay();
        else if (id == ID_TRAY_PANIC) { if (!IsHardcoreLockActive()) PanicEmergencyStop(); }
        return 0;
    }

    case WM_TIMER: {
        if (wParam == IDT_CLOCK_TIMER) {
            auto now = std::chrono::steady_clock::now();
            long long deltaMs = std::chrono::duration_cast<std::chrono::milliseconds>(now - g_lastTickTime).count();
            g_lastTickTime = now;
            if (deltaMs < 0 || deltaMs > 5000) deltaMs = 500;

            if (g_isFocusing) {
                bool isWorking = (g_settings.timerMode != TimerMode::Pomodoro || g_pomodoroState == PomodoroState::Work);
                if (isWorking) {
                    g_focusActiveRealMs += deltaMs;
                    g_todaySecAccMs += deltaMs;
                    if (g_todaySecAccMs >= 1000) {
                        int addSec = (int)(g_todaySecAccMs / 1000);
                        g_todaySecAccMs %= 1000;
                        std::wstring today = Storage::GetTodayDateString();
                        if (g_stats.lastDate != today) {
                            g_stats.lastDate = today;
                            g_stats.todayFocusSeconds = 0;
                            g_stats.sessionsCompleted = 0;
                        }
                        if (g_stats.streakDays == 0) g_stats.streakDays = 1;
                        g_stats.todayFocusSeconds += addSec;
                    }
                }

                int activeSec = (int)(g_focusActiveRealMs / 1000);
                if (g_settings.motivationEnabled && activeSec >= 1800 && (activeSec / 1800) > (g_lastMotiSecTriggered / 1800)) {
                    g_lastMotiSecTriggered = activeSec;
                    g_currentQuote = GetRandomQuote();
                    TriggerIslandAlert(AlertKind::Motivation, L"🌟 Lời động viên tinh thần (30p)", g_currentQuote, 10000);
                } else if (g_settings.eyeCareEnabled && activeSec >= 1200 && (activeSec / 1200) > (g_lastEyeSecTriggered / 1200)) {
                    g_lastEyeSecTriggered = activeSec;
                    TriggerIslandAlert(AlertKind::EyeCare, L"👁️ Bảo vệ mắt 20-20-20", L"Hãy nhìn ra xa 6 mét và chớp mắt thư giãn 20 giây nhé!", 8000);
                }

                int elapsed = GetCurrentElapsedSeconds();
                int target = GetCurrentTargetSeconds();
                if (g_settings.timerMode == TimerMode::Pomodoro && elapsed >= target) {
                    if (g_pomodoroState == PomodoroState::Work) {
                        g_stats.sessionsCompleted++;
                        g_pomodoroState = PomodoroState::Break;
                        TriggerIslandAlert(AlertKind::SessionComplete, L"🍅 Hoàn thành phiên làm việc!", L"Tuyệt vời! Nghỉ ngơi thư giãn 5 phút nào ☕", 9000);
                    } else {
                        g_pomodoroState = PomodoroState::Work;
                        TriggerIslandAlert(AlertKind::SessionComplete, L"☕ Hết giờ nghỉ ngơi!", L"Đã nạp đủ năng lượng — quay lại tập trung thôi! 🚀", 8000);
                    }
                    g_elapsedBeforePause = 0;
                    g_sessionStartTime = now;
                } else if (g_settings.timerMode == TimerMode::Custom && elapsed >= target) {
                    g_isFocusing = false;
                    g_stats.sessionsCompleted++;
                    g_audio.SetMode(AmbientSoundType::None, g_settings.ambientVolume);
                    TriggerIslandAlert(AlertKind::SessionComplete, L"🎯 Hoàn thành mục tiêu!", L"Chúc mừng bạn đã hoàn thành trọn vẹn phiên hẹn giờ!", 9000);
                }

                if (activeSec - g_lastStatsSaveSec >= 30) {
                    g_lastStatsSaveSec = activeSec;
                    Storage::SaveConfig(g_settings, g_stats);
                }

                WakeAnimations();
            }

            // Refresh schedule lock status & push updated policy to LocalBridge every ~1s
            static ULONGLONG s_lastBridgeSync = 0;
            ULONGLONG tickNow = GetTickCount64();
            if (tickNow - s_lastBridgeSync >= 1000) {
                s_lastBridgeSync = tickNow;
                bool prevHard = IsHardcoreLockActive();
                SyncBridgePolicy();
                bool nowHard = IsHardcoreLockActive();
                if (prevHard != nowHard) {
                    if (nowHard) {
                        TriggerIslandAlert(AlertKind::Blocked, L"🔒 Đã vào Khung Giờ Khóa", g_schedStatus.activeLabel + L" • TikTok & phim AI đã khóa!", 4500);
                    } else {
                        TriggerIslandAlert(AlertKind::SessionComplete, L"🔓 Đã hết Khung Giờ Khóa", L"Chào mừng giờ nghỉ! Bạn có thể chỉnh lại lịch nếu cần.", 4500);
                    }
                    WakeAnimations();
                } else if (g_currentTab == 2) {
                    WakeAnimations();
                }
            }

            // Adaptive Taskbar Work-Area & Topmost Z-Order check for Dynamic Island
            if (g_hIslandWnd && IsWindowVisible(g_hIslandWnd) && !g_islandDragging) {
                RECT curWork = {};
                POINT defPos = {};
                ComputeSafeIslandWorkBounds(POINT{ 0, 0 }, DipToPx(ISLAND_CANVAS_W, g_dpi), curWork, defPos);
                if (memcmp(&curWork, &g_lastWorkRect, sizeof(RECT)) != 0) {
                    PositionIslandWindow();
                } else if (IsTaskbarAboveIsland()) {
                    ReassertIslandTopmost();
                }
            }
            return 0;
        }
        if (wParam == IDT_ISLAND_ZORDER_TIMER) {
            KillTimer(hwnd, IDT_ISLAND_ZORDER_TIMER);
            ReassertIslandTopmost();
            return 0;
        }
        if (wParam == IDT_BLOCKER_TIMER) {
        if (g_graceActive) {
            auto now = std::chrono::steady_clock::now();
            if (std::chrono::duration_cast<std::chrono::milliseconds>(now - g_graceStart).count() >= 3000) {
                g_graceActive = false;
                ULONGLONG lastBeatMs = 9999999ULL, titleAgeMs = 9999999ULL;
                std::wstring extTitle;
                bool extWorkProfile = false;
                g_bridge.GetExtensionHealth(lastBeatMs, extTitle, titleAgeMs, extWorkProfile);
                bool extAlive = (lastBeatMs < 75000);
                SafeBlocker::BlockEvaluation cur = g_blocker.EvaluateForegroundWindow(g_hWnd, g_hIslandWnd, IsHardcoreLockActive(), extAlive, extTitle, titleAgeMs, extWorkProfile);
                if (cur.matched) {
                    if (g_blocker.DispatchBlock(cur, g_settings.totalViolations + 1)) {
                        g_settings.totalViolations++;
                        TriggerIslandAlert(AlertKind::Blocked, L"🛡️ Đã đóng tab sao nhãng", L"Đã chặn \"" + cur.matchedKeyword + L"\" sau cảnh báo.", 3500);
                        WakeAnimations();
                    }
                }
            }
        } else {
            EvaluateDistractionNow();
        }
            return 0;
        }
        return 0;
    }

    case WM_MOUSEMOVE: {
        if (!g_trackingMouse) {
            TRACKMOUSEEVENT tme = { sizeof(tme), TME_LEAVE, hwnd, 0 };
            TrackMouseEvent(&tme);
            g_trackingMouse = true;
        }
        float x = PxToDip(GET_X_LPARAM(lParam), g_dpi);
        float y = PxToDip(GET_Y_LPARAM(lParam), g_dpi);
        int found = HIT_NONE;
        for (int i = (int)g_hitItems.size() - 1; i >= 0; --i) {
            if (D2DUI::PtInRectF(g_hitItems[i].rect, x, y)) { found = g_hitItems[i].id; break; }
        }
        if (found != g_hoverId) {
            g_hoverId = found;
            if (found == HIT_INPUT_TASK_BOX || found == HIT_INPUT_KW_BOX || found == HIT_EMERG_INPUT_BOX || found == HIT_SCH_START_BOX || found == HIT_SCH_END_BOX) {
                SetCursor(LoadCursorW(NULL, IDC_IBEAM));
            } else {
                SetCursor(LoadCursorW(NULL, (found != HIT_NONE) ? IDC_HAND : IDC_ARROW));
            }
            WakeAnimations();
        }
        return 0;
    }

    case WM_MOUSELEAVE:
        g_trackingMouse = false;
        if (g_hoverId != HIT_NONE) {
            g_hoverId = HIT_NONE;
            WakeAnimations();
        }
        return 0;

    case WM_LBUTTONDOWN: {
        SetFocus(hwnd);
        float x = PxToDip(GET_X_LPARAM(lParam), g_dpi);
        float y = PxToDip(GET_Y_LPARAM(lParam), g_dpi);
        g_pressedId = HIT_NONE;
        for (int i = (int)g_hitItems.size() - 1; i >= 0; --i) {
            if (D2DUI::PtInRectF(g_hitItems[i].rect, x, y)) { g_pressedId = g_hitItems[i].id; break; }
        }

        if (g_pressedId == HIT_INPUT_TASK_BOX) {
            if (g_draftStartFocused || g_draftEndFocused) CommitScheduleTimeInputs();
            g_draftStartFocused = false; g_draftEndFocused = false;
            g_inputTaskFocused = true;
            g_inputKwFocused = false;
            g_emergInputFocused = false;
            g_taskCaret = (int)g_inputTaskText.size();
            g_caretBlink = 0.5f;
            WakeAnimations();
        } else if (g_pressedId == HIT_INPUT_KW_BOX) {
            if (g_draftStartFocused || g_draftEndFocused) CommitScheduleTimeInputs();
            g_draftStartFocused = false; g_draftEndFocused = false;
            g_inputKwFocused = true;
            g_inputTaskFocused = false;
            g_emergInputFocused = false;
            g_kwCaret = (int)g_inputKwText.size();
            g_kwCaretBlink = 0.5f;
            WakeAnimations();
        } else if (g_pressedId == HIT_EMERG_INPUT_BOX) {
            if (g_draftStartFocused || g_draftEndFocused) CommitScheduleTimeInputs();
            g_draftStartFocused = false; g_draftEndFocused = false;
            g_emergInputFocused = true;
            g_inputTaskFocused = false;
            g_inputKwFocused = false;
            g_emergCaret = (int)g_emergInput.size();
            g_emergCaretBlink = 0.5f;
            WakeAnimations();
        } else if (g_pressedId == HIT_SCH_START_BOX) {
            if (g_draftEndFocused) CommitScheduleTimeInputs();
            g_draftStartFocused = true; g_draftEndFocused = false;
            g_inputTaskFocused = false; g_inputKwFocused = false; g_emergInputFocused = false;
            g_draftStartCaret = (int)g_draftStartText.size();
            g_draftCaretBlink = 0.5f;
            WakeAnimations();
        } else if (g_pressedId == HIT_SCH_END_BOX) {
            if (g_draftStartFocused) CommitScheduleTimeInputs();
            g_draftEndFocused = true; g_draftStartFocused = false;
            g_inputTaskFocused = false; g_inputKwFocused = false; g_emergInputFocused = false;
            g_draftEndCaret = (int)g_draftEndText.size();
            g_draftCaretBlink = 0.5f;
            WakeAnimations();
        } else {
            if (g_inputTaskFocused || g_inputKwFocused || g_emergInputFocused || g_draftStartFocused || g_draftEndFocused) {
                if (g_draftStartFocused || g_draftEndFocused) CommitScheduleTimeInputs();
                g_inputTaskFocused = false;
                g_inputKwFocused = false;
                g_emergInputFocused = false;
                g_draftStartFocused = false;
                g_draftEndFocused = false;
                WakeAnimations();
            }
        }
        return 0;
    }

    case WM_LBUTTONUP: {
        float x = PxToDip(GET_X_LPARAM(lParam), g_dpi);
        float y = PxToDip(GET_Y_LPARAM(lParam), g_dpi);
        int rel = HIT_NONE;
        for (int i = (int)g_hitItems.size() - 1; i >= 0; --i) {
            if (D2DUI::PtInRectF(g_hitItems[i].rect, x, y)) { rel = g_hitItems[i].id; break; }
        }
        if (rel != HIT_NONE && rel == g_pressedId) HandleHitClick(rel);
        g_pressedId = HIT_NONE;
        return 0;
    }

    case WM_CHAR: {
        WCHAR ch = (WCHAR)wParam;
        if (g_inputTaskFocused) {
            if (ch == VK_BACK) {
                if (!g_inputTaskText.empty() && g_taskCaret > 0) {
                    g_inputTaskText.erase(g_taskCaret - 1, 1);
                    g_taskCaret--;
                    g_caretBlink = 0.5f;
                    WakeAnimations();
                }
            } else if (ch == VK_RETURN) {
                AddTaskFromInput();
            } else if (ch >= 32) {
                g_inputTaskText.insert(g_taskCaret, 1, ch);
                g_taskCaret++;
                g_caretBlink = 0.5f;
                WakeAnimations();
            }
            return 0;
        } else if (g_inputKwFocused) {
            if (ch == VK_BACK) {
                if (!g_inputKwText.empty() && g_kwCaret > 0) {
                    g_inputKwText.erase(g_kwCaret - 1, 1);
                    g_kwCaret--;
                    g_kwCaretBlink = 0.5f;
                    WakeAnimations();
                }
            } else if (ch == VK_RETURN) {
                AddKeywordFromInput();
            } else if (ch >= 32) {
                g_inputKwText.insert(g_kwCaret, 1, ch);
                g_kwCaret++;
                g_kwCaretBlink = 0.5f;
                WakeAnimations();
            }
            return 0;
        } else if (g_emergInputFocused) {
            if (ch == VK_BACK) {
                if (!g_emergInput.empty() && g_emergCaret > 0) {
                    g_emergInput.erase(g_emergCaret - 1, 1);
                    g_emergCaret--;
                    g_emergCaretBlink = 0.5f;
                    WakeAnimations();
                }
            } else if (ch == VK_RETURN) {
                if (g_emergInput == g_emergChallenge && !g_emergChallenge.empty()) HandleHitClick(HIT_EMERG_CONFIRM);
            } else if (ch >= 32 && g_emergInput.size() < 64) {
                g_emergInput.insert(g_emergCaret, 1, ch);
                g_emergCaret++;
                g_emergCaretBlink = 0.5f;
                WakeAnimations();
            }
            return 0;
        } else if (g_draftStartFocused || g_draftEndFocused) {
            std::wstring& txt = g_draftStartFocused ? g_draftStartText : g_draftEndText;
            int& caret = g_draftStartFocused ? g_draftStartCaret : g_draftEndCaret;
            if (ch == VK_BACK) {
                if (!txt.empty() && caret > 0) {
                    txt.erase(caret - 1, 1);
                    caret--;
                    g_draftCaretBlink = 0.5f;
                    WakeAnimations();
                }
            } else if (ch == VK_RETURN) {
                CommitScheduleTimeInputs();
                g_draftStartFocused = false;
                g_draftEndFocused = false;
                WakeAnimations();
            } else if (ch == VK_TAB) {
                CommitScheduleTimeInputs();
                if (g_draftStartFocused) { g_draftStartFocused = false; g_draftEndFocused = true; g_draftEndCaret = (int)g_draftEndText.size(); }
                else { g_draftEndFocused = false; g_draftStartFocused = true; g_draftStartCaret = (int)g_draftStartText.size(); }
                g_draftCaretBlink = 0.5f;
                WakeAnimations();
            } else if (((ch >= L'0' && ch <= L'9') || ch == L':') && txt.size() < 5) {
                txt.insert(caret, 1, ch);
                caret++;
                g_draftCaretBlink = 0.5f;
                WakeAnimations();
            }
            return 0;
        }
        break;
    }

    case WM_KEYDOWN: {
        if (g_draftStartFocused || g_draftEndFocused) {
            std::wstring& txt = g_draftStartFocused ? g_draftStartText : g_draftEndText;
            int& caret = g_draftStartFocused ? g_draftStartCaret : g_draftEndCaret;
            if (wParam == VK_LEFT && caret > 0) { caret--; g_draftCaretBlink = 0.5f; WakeAnimations(); return 0; }
            if (wParam == VK_RIGHT && caret < (int)txt.size()) { caret++; g_draftCaretBlink = 0.5f; WakeAnimations(); return 0; }
            if (wParam == VK_DELETE && caret < (int)txt.size()) { txt.erase(caret, 1); g_draftCaretBlink = 0.5f; WakeAnimations(); return 0; }
            if (wParam == VK_HOME) { caret = 0; g_draftCaretBlink = 0.5f; WakeAnimations(); return 0; }
            if (wParam == VK_END) { caret = (int)txt.size(); g_draftCaretBlink = 0.5f; WakeAnimations(); return 0; }
            if (wParam == VK_ESCAPE) { CommitScheduleTimeInputs(); g_draftStartFocused = false; g_draftEndFocused = false; WakeAnimations(); return 0; }
        }
        if (g_emergInputFocused) {
            if (wParam == VK_LEFT && g_emergCaret > 0) { g_emergCaret--; g_emergCaretBlink = 0.5f; WakeAnimations(); return 0; }
            if (wParam == VK_RIGHT && g_emergCaret < (int)g_emergInput.size()) { g_emergCaret++; g_emergCaretBlink = 0.5f; WakeAnimations(); return 0; }
            if (wParam == VK_DELETE && g_emergCaret < (int)g_emergInput.size()) { g_emergInput.erase(g_emergCaret, 1); g_emergCaretBlink = 0.5f; WakeAnimations(); return 0; }
            if (wParam == VK_HOME) { g_emergCaret = 0; g_emergCaretBlink = 0.5f; WakeAnimations(); return 0; }
            if (wParam == VK_END) { g_emergCaret = (int)g_emergInput.size(); g_emergCaretBlink = 0.5f; WakeAnimations(); return 0; }
            if (wParam == VK_ESCAPE) { g_showEmergencyOverlay = false; g_emergInputFocused = false; WakeAnimations(); return 0; }
            // Strictly block Ctrl+V paste in emergency 64-char challenge
            if (wParam == 'V' && (GetKeyState(VK_CONTROL) & 0x8000)) return 0;
        }
        if (g_inputTaskFocused) {
            if (wParam == VK_LEFT && g_taskCaret > 0) { g_taskCaret--; g_caretBlink = 0.5f; WakeAnimations(); return 0; }
            if (wParam == VK_RIGHT && g_taskCaret < (int)g_inputTaskText.size()) { g_taskCaret++; g_caretBlink = 0.5f; WakeAnimations(); return 0; }
            if (wParam == VK_DELETE && g_taskCaret < (int)g_inputTaskText.size()) { g_inputTaskText.erase(g_taskCaret, 1); g_caretBlink = 0.5f; WakeAnimations(); return 0; }
            if (wParam == VK_HOME) { g_taskCaret = 0; g_caretBlink = 0.5f; WakeAnimations(); return 0; }
            if (wParam == VK_END) { g_taskCaret = (int)g_inputTaskText.size(); g_caretBlink = 0.5f; WakeAnimations(); return 0; }
            if (wParam == VK_ESCAPE) { g_inputTaskFocused = false; WakeAnimations(); return 0; }
            if (wParam == 'V' && (GetKeyState(VK_CONTROL) & 0x8000)) {
                if (OpenClipboard(hwnd)) {
                    HANDLE hData = GetClipboardData(CF_UNICODETEXT);
                    if (hData) {
                        WCHAR* pText = (WCHAR*)GlobalLock(hData);
                        if (pText) {
                            std::wstring clip(pText);
                            for (WCHAR c : clip) {
                                if (c != L'\r' && c != L'\n') g_inputTaskText.insert(g_taskCaret++, 1, c);
                            }
                            GlobalUnlock(hData);
                            g_caretBlink = 0.5f;
                            WakeAnimations();
                        }
                    }
                    CloseClipboard();
                }
                return 0;
            }
        }
        if (g_inputKwFocused) {
            if (wParam == VK_LEFT && g_kwCaret > 0) { g_kwCaret--; g_kwCaretBlink = 0.5f; WakeAnimations(); return 0; }
            if (wParam == VK_RIGHT && g_kwCaret < (int)g_inputKwText.size()) { g_kwCaret++; g_kwCaretBlink = 0.5f; WakeAnimations(); return 0; }
            if (wParam == VK_DELETE && g_kwCaret < (int)g_inputKwText.size()) { g_inputKwText.erase(g_kwCaret, 1); g_kwCaretBlink = 0.5f; WakeAnimations(); return 0; }
            if (wParam == VK_HOME) { g_kwCaret = 0; g_kwCaretBlink = 0.5f; WakeAnimations(); return 0; }
            if (wParam == VK_END) { g_kwCaret = (int)g_inputKwText.size(); g_kwCaretBlink = 0.5f; WakeAnimations(); return 0; }
            if (wParam == VK_ESCAPE) { g_inputKwFocused = false; WakeAnimations(); return 0; }
            if (wParam == 'V' && (GetKeyState(VK_CONTROL) & 0x8000)) {
                if (OpenClipboard(hwnd)) {
                    HANDLE hData = GetClipboardData(CF_UNICODETEXT);
                    if (hData) {
                        WCHAR* pText = (WCHAR*)GlobalLock(hData);
                        if (pText) {
                            std::wstring clip(pText);
                            for (WCHAR c : clip) {
                                if (c != L'\r' && c != L'\n') g_inputKwText.insert(g_kwCaret++, 1, c);
                            }
                            GlobalUnlock(hData);
                            g_kwCaretBlink = 0.5f;
                            WakeAnimations();
                        }
                    }
                    CloseClipboard();
                }
                return 0;
            }
        }
        break;
    }

    case WM_MOUSEWHEEL: {
        short delta = GET_WHEEL_DELTA_WPARAM(wParam);
        float step = -(float)delta * 0.35f;
        if (g_currentTab == 1) {
            g_targetScrollTasksY = std::clamp(g_targetScrollTasksY + step, 0.0f, g_maxScrollTasksY);
            WakeAnimations();
        } else if (g_currentTab == 2) {
            g_targetScrollSchedY = std::clamp(g_targetScrollSchedY + step, 0.0f, g_maxScrollSchedY);
            WakeAnimations();
        } else if (g_currentTab == 3) {
            g_targetScrollChipsY = std::clamp(g_targetScrollChipsY + step, 0.0f, g_maxScrollChipsY);
            WakeAnimations();
        }
        return 0;
    }

    case WM_PAINT: {
        PAINTSTRUCT ps;
        BeginPaint(hwnd, &ps);
        RenderMainWindow();
        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_QUERYENDSESSION:
    case WM_ENDSESSION: {
        // OS shutdown/restart must NEVER be blocked.
        Storage::SaveConfig(g_settings, g_stats);
        Storage::SaveTasks(g_tasks);
        Storage::SaveSchedules(g_schedules);
        Storage::SaveBlacklist(g_blacklist);
        Storage::SaveWhitelist(g_whitelist);
        SafeBlocker::EmergencyReleaseAllKeys();
        g_bridge.Shutdown();
        g_blocker.Shutdown();
        return TRUE;
    }

    case WM_CLOSE: {
        if (IsHardcoreLockActive()) {
            // Hardcore lock mode: clicking X hides to System Tray + Dynamic Island.
            AddTrayIcon(g_hWnd);
            if (!g_techSafeMode) SetIslandDocked(true);
            ShowWindow(g_hWnd, SW_HIDE);
            TriggerIslandAlert(AlertKind::Blocked, L"🔒 Đang giữ bảo vệ nền", L"Focus Pro vẫn đang khóa TikTok & YouTube AI trong Giờ Khóa.", 3500);
            return 0;
        }
        if (g_settings.askTasksOnExit && !g_showExitOverlay) {
            g_showExitOverlay = true;
            WakeAnimations();
            return 0;
        }
        Storage::SaveConfig(g_settings, g_stats);
        Storage::SaveTasks(g_tasks);
        Storage::SaveSchedules(g_schedules);
        Storage::SaveBlacklist(g_blacklist);
        Storage::SaveWhitelist(g_whitelist);
        DestroyWindow(hwnd);
        return 0;
    }

    case WM_DESTROY: {
        if (g_hHookFg) { UnhookWinEvent(g_hHookFg); g_hHookFg = NULL; }
        if (g_hHookTitle) { UnhookWinEvent(g_hHookTitle); g_hHookTitle = NULL; }
        g_audio.StopImmediate();
        g_bridge.Shutdown();
        g_blocker.Shutdown();
        RemoveTrayIcon();
        KillTimer(hwnd, IDT_CLOCK_TIMER);
        KillTimer(hwnd, IDT_BLOCKER_TIMER);
        KillTimer(hwnd, IDT_ISLAND_ZORDER_TIMER);
        UnregisterHotKey(hwnd, HOTKEY_PAUSE_ID);
        UnregisterHotKey(hwnd, HOTKEY_ISLAND_ID);
        UnregisterHotKey(hwnd, HOTKEY_PANIC_ID);
        SafeBlocker::EmergencyReleaseAllKeys();

        if (g_hIslandWnd && IsWindow(g_hIslandWnd)) DestroyWindow(g_hIslandWnd);
        g_mainRT.Reset();
        g_mainBrush.Reset();
        if (g_singleInstanceMutex) { CloseHandle(g_singleInstanceMutex); g_singleInstanceMutex = NULL; }
        PostQuitMessage(0);
        return 0;
    }
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

// ================= AUTOMATED SELF-TEST (--self-test) =================
int RunSelfTests() {
    auto fail = [](const char* msg) {
        OutputDebugStringA(msg);
        HANDLE hOut = GetStdHandle(STD_ERROR_HANDLE);
        if (hOut && hOut != INVALID_HANDLE_VALUE) {
            DWORD w = 0;
            WriteFile(hOut, msg, (DWORD)strlen(msg), &w, NULL);
        }
        return 1;
    };

    // 1. Daytime slot Mon-Fri 07:30-11:30
    std::vector<ScheduleSlot> daySlots = { { 7 * 60 + 30, 11 * 60 + 30, 0x1F, true } };
    if (!Storage::EvaluateScheduleAt(daySlots, 1, 9 * 60).locked) return fail("FAIL: Mon 09:00 should be locked\n");
    if (Storage::EvaluateScheduleAt(daySlots, 1, 9 * 60).remainMinutes != 150) return fail("FAIL: Mon 09:00 remain != 150\n");
    if (Storage::EvaluateScheduleAt(daySlots, 1, 11 * 60 + 30).locked) return fail("FAIL: Mon 11:30 should be unlocked\n");
    if (Storage::EvaluateScheduleAt(daySlots, 0, 9 * 60).locked) return fail("FAIL: Sun 09:00 should be unlocked\n");

    // 2. Overnight slot Fri 22:30 -> Sat 07:00 (mask bit 4 = Fri = 0x10)
    std::vector<ScheduleSlot> nightSlots = { { 22 * 60 + 30, 7 * 60, 0x10, true } };
    if (!Storage::EvaluateScheduleAt(nightSlots, 5, 23 * 60 + 15).locked) return fail("FAIL: Fri 23:15 should be locked\n");
    if (Storage::EvaluateScheduleAt(nightSlots, 5, 23 * 60 + 15).remainMinutes != 45 + 420) return fail("FAIL: Fri 23:15 remain wrong\n");
    if (!Storage::EvaluateScheduleAt(nightSlots, 6, 2 * 60 + 30).locked) return fail("FAIL: Sat 02:30 should be locked\n");
    if (Storage::EvaluateScheduleAt(nightSlots, 6, 2 * 60 + 30).remainMinutes != 270) return fail("FAIL: Sat 02:30 remain wrong\n");
    if (Storage::EvaluateScheduleAt(nightSlots, 6, 7 * 60).locked) return fail("FAIL: Sat 07:00 should be unlocked\n");
    if (Storage::EvaluateScheduleAt(nightSlots, 6, 23 * 60).locked) return fail("FAIL: Sat 23:00 should be unlocked\n");

    // 3. Disabled slot must never lock
    std::vector<ScheduleSlot> offSlots = { { 0, 1439, 0x7F, false } };
    if (Storage::EvaluateScheduleAt(offSlots, 3, 12 * 60).locked) return fail("FAIL: disabled slot locked\n");

    // 4. Title normalization & strict extension management check
    if (SafeBlocker::NormalizeTabTitle(L"(3) Blender Rigging Tutorial - YouTube - Google Chrome") != L"blender rigging tutorial")
        return fail("FAIL: NormalizeTabTitle chrome\n");
    if (SafeBlocker::NormalizeTabTitle(L"Tiện ích - Cốc Cốc") != L"tiện ích")
        return fail("FAIL: NormalizeTabTitle coccoc\n");
    if (!SafeBlocker::IsExtensionMgmtTitle(L"Extensions - Google Chrome")) return fail("FAIL: ext mgmt EN\n");
    if (!SafeBlocker::IsExtensionMgmtTitle(L"Tiện ích - Cốc Cốc")) return fail("FAIL: ext mgmt VI\n");
    if (SafeBlocker::IsExtensionMgmtTitle(L"VS Code Extensions Tutorial - YouTube - Google Chrome"))
        return fail("FAIL: false positive on VS Code Extensions Tutorial\n");
    if (!SafeBlocker::IsYouTubeTabTitle(L"(2) Blender Tutorial - YouTube - Cốc Cốc"))
        return fail("FAIL: IsYouTubeTabTitle coccoc\n");
    if (SafeBlocker::IsYouTubeTabTitle(L"How YouTube Algorithm Works - Google Chrome"))
        return fail("FAIL: false positive on blog mentioning YouTube\n");
    if (!SafeBlocker::IsYouTubeStudioTitle(L"Channel dashboard - YouTube Studio - Google Chrome"))
        return fail("FAIL: IsYouTubeStudioTitle\n");
    std::wstring plat;
    if (!SafeBlocker::IsWorkSocialTabTitle(L"Meta Business Suite - Google Chrome", plat) || plat != L"Facebook")
        return fail("FAIL: IsWorkSocialTabTitle Meta Business Suite\n");
    if (!SafeBlocker::IsWorkSocialTabTitle(L"TikTok Studio - Google Chrome", plat) || plat != L"TikTok")
        return fail("FAIL: IsWorkSocialTabTitle TikTok Studio\n");
    if (!LocalBridge::ExtractJsonBool("{\"workProfile\":true}", "workProfile"))
        return fail("FAIL: ExtractJsonBool true\n");
    if (LocalBridge::ExtractJsonBool("{\"workProfile\":false}", "workProfile"))
        return fail("FAIL: ExtractJsonBool false\n");

    // 8. ParseHHMMInput flexible keyboard time entry
    int pm = -1;
    if (!ParseHHMMInput(L"08:45", pm) || pm != 8 * 60 + 45) return fail("FAIL: ParseHHMMInput 08:45\n");
    if (!ParseHHMMInput(L"8:05", pm) || pm != 8 * 60 + 5) return fail("FAIL: ParseHHMMInput 8:05\n");
    if (!ParseHHMMInput(L"1430", pm) || pm != 14 * 60 + 30) return fail("FAIL: ParseHHMMInput 1430\n");
    if (!ParseHHMMInput(L"845", pm) || pm != 8 * 60 + 45) return fail("FAIL: ParseHHMMInput 845\n");
    if (!ParseHHMMInput(L"14", pm) || pm != 14 * 60) return fail("FAIL: ParseHHMMInput 14\n");
    if (ParseHHMMInput(L"25:00", pm) || ParseHHMMInput(L"12:99", pm) || ParseHHMMInput(L"abc", pm))
        return fail("FAIL: ParseHHMMInput should reject invalid input\n");

    // 5. Tier-1 hard block keywords
    std::wstring matched;
    if (!SafeBlocker::IsHardBlockedTitle(SafeBlocker::ToLowerW(L"Hoạt Hình 3D Tu Tiên Full Bộ"), matched))
        return fail("FAIL: hard block Vietnamese uppercase\n");

    // 6. JSON escaping & parsing roundtrip
    std::string esc = LocalBridge::JsonEscapeUtf8("a\"b\\c\nd");
    if (esc != "a\\\"b\\\\c\\nd") return fail("FAIL: JsonEscapeUtf8\n");
    std::string parsed = LocalBridge::ExtractJsonString("{\"visibleTitle\":\"H\\u1ecdc C++ \\\"pro\\\"\"}", "visibleTitle");
    if (parsed != Storage::WideToUtf8(L"Học C++ \"pro\"")) return fail("FAIL: ExtractJsonString unicode\n");

    // 7. 64-char emergency code length
    if (GenerateEmergencyCode64().size() != 64) return fail("FAIL: emergency code len != 64\n");

    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hOut && hOut != INVALID_HANDLE_VALUE) {
        const char* ok = "ALL C++ SELF-TESTS PASSED\n";
        DWORD w = 0;
        WriteFile(hOut, ok, (DWORD)strlen(ok), &w, NULL);
    }
    return 0;
}

// ================= ENTRY POINT (144Hz High-Precision Loop) =================
int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, PWSTR lpCmdLine, int nCmdShow) {
    if (lpCmdLine && wcsstr(lpCmdLine, L"--self-test") != nullptr) {
        return RunSelfTests();
    }

    // Never interfere with Windows Safe Mode recovery.
    if (GetSystemMetrics(SM_CLEANBOOT) != 0) {
        return 0;
    }

    g_startupSilent = (lpCmdLine && wcsstr(lpCmdLine, L"--startup") != nullptr);

    g_singleInstanceMutex = CreateMutexW(NULL, TRUE, L"Local\\FocusPro_SingleInstance_Mutex");
    if (g_singleInstanceMutex && GetLastError() == ERROR_ALREADY_EXISTS) {
        HWND existing = FindWindowW(L"FocusProMainClass", NULL);
        if (existing) PostMessageW(existing, WM_RESTORE_EXISTING, 0, 0);
        CloseHandle(g_singleInstanceMutex);
        return 0;
    }

    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    timeBeginPeriod(1);
    g_hInstance = hInstance;
    g_targetRefreshHz = DetectTargetRefreshHz();

    INITCOMMONCONTROLSEX icex = { sizeof(icex), ICC_STANDARD_CLASSES };
    InitCommonControlsEx(&icex);

    if (!InitD2DFactories()) {
        MessageBoxW(NULL, L"Không thể khởi tạo Direct2D trên hệ thống này.", L"Lỗi", MB_OK | MB_ICONERROR);
        timeEndPeriod(1);
        return 1;
    }

    Storage::LoadConfig(g_settings, g_stats);
    g_blacklist = Storage::LoadBlacklist();
    g_whitelist = Storage::LoadWhitelist();
    g_tasks = Storage::LoadTasks();
    g_schedules = Storage::LoadSchedules();
    g_currentQuote = GetRandomQuote();
    g_blocker.UpdateLists(g_blacklist, g_whitelist);
    SyncBridgePolicy();
    g_bridge.SetViolationCallback([]() {
        if (g_hWnd && IsWindow(g_hWnd)) PostMessageW(g_hWnd, WM_BRIDGE_VIOLATION, 0, 0);
    });
    g_bridge.Start();

    g_sessionStartTime = std::chrono::steady_clock::now();
    g_lastTickTime = g_sessionStartTime;

    // Initialize Springs to settle values
    g_spTabPos.Snap((float)g_currentTab);
    int modeIdx = (g_settings.timerMode == TimerMode::Pomodoro) ? 0 : (g_settings.timerMode == TimerMode::Continuous ? 1 : 2);
    g_spModeX.Snap(166.0f + modeIdx * 142.0f);
    g_spRingProgress.Snap(ComputeTargetRingProgress());
    g_autoStartEnabled = Storage::IsAutoStartEnabled();
    g_spAutoStart.Snap(g_autoStartEnabled ? 1.0f : 0.0f);
    g_spMoti.Snap(g_settings.motivationEnabled ? 1.0f : 0.0f);
    g_spStrict.Snap(g_settings.strictBlock ? 1.0f : 0.0f);
    g_spEye.Snap(g_settings.eyeCareEnabled ? 1.0f : 0.0f);
    g_spAskExit.Snap(g_settings.askTasksOnExit ? 1.0f : 0.0f);

    g_spIslW.Snap(140.0f);
    g_spIslH.Snap(26.0f);
    g_spIslR.Snap(13.0f);
    g_spIslYOffset.Snap(-44.0f);
    g_spIslOpacity.Snap(0.0f);

    WNDCLASSEXW wcMain = { sizeof(wcMain), CS_HREDRAW | CS_VREDRAW, MainWndProc, 0, 0, hInstance, LoadIconW(NULL, IDI_SHIELD), LoadCursorW(NULL, IDC_ARROW), NULL, NULL, L"FocusProMainClass", NULL };
    RegisterClassExW(&wcMain);

    WNDCLASSEXW wcIsl = { sizeof(wcIsl), CS_DBLCLKS, IslandWndProc, 0, 0, hInstance, NULL, LoadCursorW(NULL, IDC_ARROW), NULL, NULL, L"FocusIslandClass", NULL };
    RegisterClassExW(&wcIsl);

    UINT sysDpi = GetDpiForSystem();
    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    RECT rcWin = { 0, 0, DipToPx(LOGICAL_W, sysDpi), DipToPx(LOGICAL_H, sysDpi) };
    AdjustWindowRectExForDpi(&rcWin, style, FALSE, 0, sysDpi);

    int w = rcWin.right - rcWin.left;
    int h = rcWin.bottom - rcWin.top;
    int x = (GetSystemMetrics(SM_CXSCREEN) - w) / 2;
    int y = (GetSystemMetrics(SM_CYSCREEN) - h) / 2;

    g_hWnd = CreateWindowExW(
        0, L"FocusProMainClass",
        L"Focus Pro 🎯",
        style, x, y, w, h, NULL, NULL, hInstance, NULL
    );

    if (!g_hWnd) {
        g_bridge.Shutdown();
        timeEndPeriod(1);
        return 1;
    }

    ShowWindow(g_hWnd, g_startupSilent ? SW_HIDE : nCmdShow);
    if (!g_startupSilent) UpdateWindow(g_hWnd);

    // High-Resolution Waitable Timer (~6.94ms @ 144Hz)
    HANDLE hFrameTimer = CreateWaitableTimerExW(NULL, NULL, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS);
    if (!hFrameTimer) {
        hFrameTimer = CreateWaitableTimerW(NULL, FALSE, NULL);
    }

    const long long frameIntervalUs = 1000000LL / (long long)g_targetRefreshHz;
    g_lastFrameTime = std::chrono::steady_clock::now();

    int exitCode = 0;
    MSG msg;
    while (true) {
        while (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) {
                exitCode = (int)msg.wParam;
                goto exit_loop;
            }
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }

        if (g_animActive) {
            auto now = std::chrono::steady_clock::now();
            long long us = std::chrono::duration_cast<std::chrono::microseconds>(now - g_lastFrameTime).count();
            if (us >= frameIntervalUs) {
                float dt = std::clamp((float)us / 1000000.0f, 0.0005f, 0.04f);
                g_lastFrameTime = now;

                bool mainDirty = false, islDirty = false;
                g_animActive = StepAllAnimations(dt, mainDirty, islDirty);
                if (mainDirty || g_forceMainRender) {
                    g_forceMainRender = false;
                    RenderMainWindow();
                }
                if (islDirty || g_forceIslRender) {
                    g_forceIslRender = false;
                    RenderIslandWindow();
                }
            } else if (hFrameTimer) {
                long long waitUs = frameIntervalUs - us;
                LARGE_INTEGER li;
                li.QuadPart = -(waitUs * 10LL);
                SetWaitableTimer(hFrameTimer, &li, 0, NULL, NULL, FALSE);
                MsgWaitForMultipleObjects(1, &hFrameTimer, FALSE, 8, QS_ALLINPUT);
            }
        } else {
            WaitMessage();
            g_lastFrameTime = std::chrono::steady_clock::now();
        }
    }

exit_loop:
    if (hFrameTimer) CloseHandle(hFrameTimer);
    timeEndPeriod(1);
    return exitCode;
}
