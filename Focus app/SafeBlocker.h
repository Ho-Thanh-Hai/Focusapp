#pragma once
#include <windows.h>
#include <psapi.h>
#include <shlwapi.h>
#include <mmsystem.h>
#include <string>
#include <vector>
#include <unordered_map>
#include <algorithm>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <queue>
#include <atomic>
#include "Storage.h"

#pragma comment(lib, "winmm.lib")

namespace SafeBlocker {

inline std::wstring ToLowerW(std::wstring s) {
    if (!s.empty()) {
        CharLowerBuffW(&s[0], static_cast<DWORD>(s.size()));
    }
    return s;
}

inline std::wstring TrimW(std::wstring s) {
    size_t start = s.find_first_not_of(L" \t\r\n");
    if (start == std::wstring::npos) return L"";
    size_t end = s.find_last_not_of(L" \t\r\n");
    return s.substr(start, end - start + 1);
}

inline std::wstring NormalizeTabTitle(std::wstring title) {
    title = TrimW(ToLowerW(std::move(title)));
    // Strip leading notification count like "(3) "
    if (title.size() > 3 && title[0] == L'(') {
        size_t close = title.find(L')');
        if (close != std::wstring::npos && close <= 5) {
            bool allDigits = true;
            for (size_t i = 1; i < close; ++i) {
                if (title[i] < L'0' || title[i] > L'9') { allDigits = false; break; }
            }
            if (allDigits) title = TrimW(title.substr(close + 1));
        }
    }
    static const wchar_t* suffixes[] = {
        L" - google chrome", L" - cốc cốc", L" - coc coc",
        L" - microsoft edge", L" - mozilla firefox", L" - brave",
        L" - opera gx", L" - opera", L" - vivaldi",
        L" - cá nhân - microsoft​ edge", L" - youtube"
    };
    bool stripped = true;
    while (stripped) {
        stripped = false;
        for (const wchar_t* suf : suffixes) {
            size_t len = wcslen(suf);
            if (title.size() >= len && title.compare(title.size() - len, len, suf) == 0) {
                title = TrimW(title.substr(0, title.size() - len));
                stripped = true;
                break;
            }
        }
    }
    return title;
}

inline bool IsYouTubeTabTitle(const std::wstring& rawTitle) {
    std::wstring t = TrimW(ToLowerW(rawTitle));
    // Strip leading notification count like "(3) "
    if (t.size() > 3 && t[0] == L'(') {
        size_t close = t.find(L')');
        if (close != std::wstring::npos && close <= 5) {
            bool allDigits = true;
            for (size_t i = 1; i < close; ++i) {
                if (t[i] < L'0' || t[i] > L'9') { allDigits = false; break; }
            }
            if (allDigits) t = TrimW(t.substr(close + 1));
        }
    }
    static const wchar_t* browserSuffixes[] = {
        L" - google chrome", L" - cốc cốc", L" - coc coc",
        L" - microsoft edge", L" - mozilla firefox", L" - brave",
        L" - opera gx", L" - opera", L" - vivaldi",
        L" - cá nhân - microsoft\u200b edge"
    };
    for (const wchar_t* suf : browserSuffixes) {
        size_t len = wcslen(suf);
        if (t.size() >= len && t.compare(t.size() - len, len, suf) == 0) {
            t = TrimW(t.substr(0, t.size() - len));
            break;
        }
    }
    if (t == L"youtube") return true;
    const wchar_t* ytSuf = L" - youtube";
    size_t ytLen = wcslen(ytSuf);
    return t.size() >= ytLen && t.compare(t.size() - ytLen, ytLen, ytSuf) == 0;
}

inline bool IsExtensionMgmtTitle(const std::wstring& rawTitle) {
    std::wstring lower = ToLowerW(rawTitle);
    if (lower.find(L"chrome://extensions") != std::wstring::npos ||
        lower.find(L"coccoc://extensions") != std::wstring::npos ||
        lower.find(L"edge://extensions") != std::wstring::npos ||
        lower.find(L"brave://extensions") != std::wstring::npos ||
        lower.find(L"about:addons") != std::wstring::npos) {
        return true;
    }
    std::wstring norm = NormalizeTabTitle(rawTitle);
    return norm == L"extensions" || norm == L"tiện ích" || norm == L"tiện ích mở rộng" || norm == L"add-ons manager";
}

inline bool IsYouTubeStudioTitle(const std::wstring& rawTitle) {
    return ToLowerW(rawTitle).find(L"youtube studio") != std::wstring::npos;
}

inline bool IsWorkSocialTabTitle(const std::wstring& rawTitle, std::wstring& outPlatform) {
    std::wstring lower = ToLowerW(rawTitle);
    if (lower.find(L"tiktok") != std::wstring::npos) {
        outPlatform = L"TikTok";
        return true;
    }
    if (lower.find(L"meta business suite") != std::wstring::npos || lower.find(L"facebook") != std::wstring::npos) {
        outPlatform = L"Facebook";
        return true;
    }
    return false;
}

inline bool IsHardBlockedTitle(const std::wstring& lowerTitle, std::wstring& outMatched) {
    static const wchar_t* hardTerms[] = {
        L"tu tiên", L"xuyên không", L"trọng sinh", L"mạt thế",
        L"tóm tắt phim", L"review phim", L"thuyết minh", L"hoạt hình ai",
        L"hoạt hình 3d", L"mèo ai", L"cổ tích ai", L"full bộ", L"trọn bộ",
        L"donghua", L"#shorts", L"brainrot", L"movie recap", L"anime recap"
    };
    for (const wchar_t* term : hardTerms) {
        if (lowerTitle.find(term) != std::wstring::npos) {
            outMatched = term;
            return true;
        }
    }
    return false;
}

// Giải phóng khẩn cấp toàn bộ phím bổ trợ để tuyệt đối không bị kẹt phím
inline void EmergencyReleaseAllKeys() {
    INPUT inputs[6] = {};
    inputs[0].type = INPUT_KEYBOARD; inputs[0].ki.wVk = VK_CONTROL; inputs[0].ki.dwFlags = KEYEVENTF_KEYUP;
    inputs[1].type = INPUT_KEYBOARD; inputs[1].ki.wVk = VK_SHIFT;   inputs[1].ki.dwFlags = KEYEVENTF_KEYUP;
    inputs[2].type = INPUT_KEYBOARD; inputs[2].ki.wVk = VK_MENU;    inputs[2].ki.dwFlags = KEYEVENTF_KEYUP;
    inputs[3].type = INPUT_KEYBOARD; inputs[3].ki.wVk = VK_LWIN;    inputs[3].ki.dwFlags = KEYEVENTF_KEYUP;
    inputs[4].type = INPUT_KEYBOARD; inputs[4].ki.wVk = VK_RWIN;    inputs[4].ki.dwFlags = KEYEVENTF_KEYUP;
    inputs[5].type = INPUT_KEYBOARD; inputs[5].ki.wVk = 'W';        inputs[5].ki.dwFlags = KEYEVENTF_KEYUP;
    SendInput(6, inputs, sizeof(INPUT));
}

// Gửi Ctrl + W nguyên tử bằng SendInput
inline void SendSafeCtrlW() {
    EmergencyReleaseAllKeys();
    Sleep(15);

    INPUT inputs[4] = {};
    inputs[0].type = INPUT_KEYBOARD; inputs[0].ki.wVk = VK_CONTROL;
    inputs[1].type = INPUT_KEYBOARD; inputs[1].ki.wVk = 'W';
    inputs[2].type = INPUT_KEYBOARD; inputs[2].ki.wVk = 'W';        inputs[2].ki.dwFlags = KEYEVENTF_KEYUP;
    inputs[3].type = INPUT_KEYBOARD; inputs[3].ki.wVk = VK_CONTROL; inputs[3].ki.dwFlags = KEYEVENTF_KEYUP;

    SendInput(4, inputs, sizeof(INPUT));
    Sleep(15);
    EmergencyReleaseAllKeys();
}

inline bool IsBrowserName(const std::wstring& lowerName) {
    static const std::vector<std::wstring> browsers = {
        L"chrome.exe", L"msedge.exe", L"firefox.exe", L"brave.exe",
        L"opera.exe", L"opera_gx.exe", L"vivaldi.exe", L"coccoc.exe",
        L"arc.exe", L"tor.exe", L"waterfox.exe", L"yandex.exe"
    };
    for (const auto& b : browsers) {
        if (lowerName == b) return true;
    }
    return false;
}

struct BlockEvaluation {
    bool matched = false;
    bool isBrowser = false;
    HWND targetHwnd = NULL;
    std::wstring matchedKeyword;
    std::wstring windowTitle;
    std::wstring processName;
};

struct BlockActionTask {
    HWND targetHwnd = NULL;
    bool isBrowser = false;
    int totalViolations = 0;
    std::wstring keyword;
    std::wstring windowTitle;
    std::wstring processName;
};

// Bộ máy chặn hiệu năng cao:
// - Pre-lowercased blacklist & whitelist (0 cấp phát lại mỗi lần kiểm tra)
// - Cache PID -> processName/isBrowser (giảm >95% syscall OpenProcess)
// - Worker thread bất đồng bộ thực thi SendInput + ghi log (0ms đứng giao diện!)
class BlockerEngine {
public:
    BlockerEngine() {
        m_workerRunning = true;
        m_worker = std::thread(&BlockerEngine::WorkerLoop, this);
    }

    ~BlockerEngine() {
        Shutdown();
    }

    void Shutdown() {
        if (m_workerRunning.exchange(false)) {
            m_cv.notify_all();
            if (m_worker.joinable()) {
                m_worker.join();
            }
        }
    }

    void UpdateLists(const std::vector<std::wstring>& rawBlacklist, const std::vector<std::wstring>& rawWhitelist) {
        std::lock_guard<std::mutex> lock(m_listMutex);
        m_blacklistLower.clear();
        m_blacklistOrig.clear();
        for (const auto& w : rawBlacklist) {
            if (!w.empty()) {
                m_blacklistOrig.push_back(w);
                m_blacklistLower.push_back(ToLowerW(w));
            }
        }

        m_whitelistLower.clear();
        for (const auto& w : rawWhitelist) {
            if (!w.empty()) {
                m_whitelistLower.push_back(ToLowerW(w));
            }
        }
    }

    // Cho phép tạm thời 1 từ khóa trong 5 phút (khi người dùng bấm "Tha 5 phút")
    void AllowTemporarily(const std::wstring& keyword, ULONGLONG durationMs = 300000) {
        std::wstring lowerKw = ToLowerW(keyword);
        std::lock_guard<std::mutex> lock(m_listMutex);
        m_tempAllowed[lowerKw] = GetTickCount64() + durationMs;
    }

    // Kiểm tra cực nhanh cửa sổ đang active (gọi từ UI / WinEventHook)
    BlockEvaluation EvaluateForegroundWindow(
        HWND hMainWindow,
        HWND hMiniWindow,
        bool inLockedSchedule = false,
        bool extAlive = false,
        const std::wstring& extVisibleTitleRaw = L"",
        ULONGLONG extTitleAgeMs = 9999999ULL,
        bool extWorkProfile = false)
    {
        BlockEvaluation ev;
        // Đệm an toàn 25 giây đầu sau khi Windows boot để tuyệt đối không gửi phím lúc khởi động
        if (GetTickCount64() < 25000) return ev;

        HWND hForeground = GetForegroundWindow();
        if (!hForeground || hForeground == hMainWindow || hForeground == hMiniWindow) {
            return ev;
        }

        // Bỏ qua nhanh nếu không có tiêu đề
        WCHAR titleBuf[512] = {};
        int len = GetWindowTextW(hForeground, titleBuf, 512);
        if (len <= 0) return ev;

        std::wstring windowTitle(titleBuf, len);
        std::wstring lowerTitle = ToLowerW(windowTitle);

        std::wstring procName;
        bool isBrowser = false;
        {
            std::lock_guard<std::mutex> lock(m_listMutex);
            ResolveProcessCached(hForeground, procName, isBrowser);
        }

        // 1. Trong giờ khóa: chặn mở trang quản lý Extension trên trình duyệt
        if (isBrowser && inLockedSchedule && IsExtensionMgmtTitle(windowTitle)) {
            ev.matched = true;
            ev.isBrowser = true;
            ev.targetHwnd = hForeground;
            ev.matchedKeyword = L"Quản lý Tiện ích";
            ev.windowTitle = windowTitle;
            ev.processName = procName;
            return ev;
        }

        // 2. Từ khóa cứng Cấp 1 (hoạt hình AI / review phim) — chặn trước cả Whitelist
        std::wstring hardKw;
        if (IsHardBlockedTitle(lowerTitle, hardKw)) {
            ev.matched = true;
            ev.isBrowser = isBrowser;
            ev.targetHwnd = hForeground;
            ev.matchedKeyword = hardKw;
            ev.windowTitle = windowTitle;
            ev.processName = procName;
            return ev;
        }

        // Helper: kiểm tra tiêu đề tab có được Extension trên Chrome/Cốc Cốc xác thực hay không
        auto isVouchedByExt = [&](bool requireWorkProfile) -> bool {
            bool isSupportedBrowser = (procName == L"chrome.exe" || procName == L"coccoc.exe");
            if (!isSupportedBrowser || !extAlive || (requireWorkProfile && !extWorkProfile)) return false;

            std::wstring normWin = NormalizeTabTitle(windowTitle);
            std::wstring normExt = NormalizeTabTitle(extVisibleTitleRaw);
            bool titleMatched = !normExt.empty() && extTitleAgeMs < 5000 &&
                (normWin == normExt || (normExt.size() >= 4 && normWin.find(normExt) != std::wstring::npos) || (normWin.size() >= 4 && normExt.find(normWin) != std::wstring::npos));

            ULONGLONG now = GetTickCount64();
            std::lock_guard<std::mutex> lock(m_listMutex);
            if (titleMatched) {
                m_ytUnvouchedSince.erase(hForeground);
                return true;
            }
            auto it = m_ytUnvouchedSince.find(hForeground);
            if (it == m_ytUnvouchedSince.end()) {
                m_ytUnvouchedSince[hForeground] = now;
                return true; // Ân hạn 2.5s cho tab mới tải xong
            }
            return (now - it->second) < 2500;
        };

        // 3a. YouTube / YouTube Studio trên trình duyệt: cần Extension sống trên Chrome/Cốc Cốc
        bool isYouTubeTab = isBrowser && (IsYouTubeTabTitle(windowTitle) || IsYouTubeStudioTitle(windowTitle));
        if (isYouTubeTab) {
            if (isVouchedByExt(false)) return ev;
            ev.matched = true;
            ev.isBrowser = true;
            ev.targetHwnd = hForeground;
            ev.matchedKeyword = L"YouTube thiếu Extension bảo vệ";
            ev.windowTitle = windowTitle;
            ev.processName = procName;
            return ev;
        }

        // 3b. TikTok / Facebook / Meta Business Suite: CHỈ cho phép khi Extension báo đang ở Profile Công Việc
        std::wstring socialPlatform;
        if (isBrowser && IsWorkSocialTabTitle(windowTitle, socialPlatform)) {
            if (isVouchedByExt(true)) return ev;
            ev.matched = true;
            ev.isBrowser = true;
            ev.targetHwnd = hForeground;
            ev.matchedKeyword = socialPlatform;
            ev.windowTitle = windowTitle;
            ev.processName = procName;
            return ev;
        }

        std::lock_guard<std::mutex> lock(m_listMutex);

        // 4. Kiểm tra danh sách ngoại lệ (Whitelist) trước -> nếu khớp thì cho qua luôn!
        for (const auto& white : m_whitelistLower) {
            if (lowerTitle.find(white) != std::wstring::npos) {
                return ev;
            }
        }

        // 5. Kiểm tra danh sách từ khóa cấm
        ULONGLONG now = GetTickCount64();
        for (size_t i = 0; i < m_blacklistLower.size(); ++i) {
            const auto& kwLower = m_blacklistLower[i];
            if (isBrowser && (kwLower == L"youtube" || kwLower == L"tiktok" || kwLower == L"facebook")) continue; // Đã xử lý ở bước 3a/3b
            if (lowerTitle.find(kwLower) != std::wstring::npos) {
                // Không cho phép "Tha 5 phút" khi đang trong Khung Giờ Khóa cứng
                if (!inLockedSchedule) {
                    auto tempIt = m_tempAllowed.find(kwLower);
                    if (tempIt != m_tempAllowed.end()) {
                        if (now < tempIt->second) {
                            return ev;
                        } else {
                            m_tempAllowed.erase(tempIt);
                        }
                    }
                }

                ev.matched = true;
                ev.targetHwnd = hForeground;
                ev.matchedKeyword = m_blacklistOrig[i];
                ev.windowTitle = windowTitle;
                ev.processName = procName;
                ev.isBrowser = isBrowser;
                return ev;
            }
        }

        return ev;
    }

    // Thực thi hành động chặn ở background thread (không gây khựng UI)
    bool DispatchBlock(const BlockEvaluation& ev, int newViolationTotal) {
        ULONGLONG now = GetTickCount64();
        if (now - m_lastBlockTick < 1600) {
            return false; // Cooldown 1.6s chống đóng nhiều tab liên tiếp
        }
        m_lastBlockTick = now;

        {
            std::lock_guard<std::mutex> lock(m_queueMutex);
            m_actionQueue.push({ ev.targetHwnd, ev.isBrowser, newViolationTotal, ev.matchedKeyword, ev.windowTitle, ev.processName });
        }
        m_cv.notify_one();
        return true;
    }

private:
    struct ProcessCacheEntry {
        std::wstring name;
        bool isBrowser = false;
        ULONGLONG timestamp = 0;
    };

    void ResolveProcessCached(HWND hwnd, std::wstring& outName, bool& outIsBrowser) {
        DWORD pid = 0;
        GetWindowThreadProcessId(hwnd, &pid);
        if (pid == 0) {
            outName = L"";
            outIsBrowser = false;
            return;
        }

        ULONGLONG now = GetTickCount64();
        auto it = m_pidCache.find(pid);
        if (it != m_pidCache.end() && (now - it->second.timestamp) < 60000) {
            outName = it->second.name;
            outIsBrowser = it->second.isBrowser;
            return;
        }

        // Cache miss hoặc quá 60s -> truy vấn Win32
        std::wstring name;
        HANDLE hProcess = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
        if (hProcess) {
            WCHAR path[MAX_PATH] = {};
            DWORD size = MAX_PATH;
            if (QueryFullProcessImageNameW(hProcess, 0, path, &size)) {
                WCHAR* fileName = PathFindFileNameW(path);
                if (fileName) name = ToLowerW(fileName);
            }
            CloseHandle(hProcess);
        }

        bool isB = IsBrowserName(name);
        if (m_pidCache.size() > 64) {
            m_pidCache.clear();
        }
        m_pidCache[pid] = { name, isB, now };
        outName = name;
        outIsBrowser = isB;
    }

    void WorkerLoop() {
        while (m_workerRunning) {
            BlockActionTask task;
            {
                std::unique_lock<std::mutex> lock(m_queueMutex);
                m_cv.wait(lock, [this]() { return !m_workerRunning || !m_actionQueue.empty(); });
                if (!m_workerRunning && m_actionQueue.empty()) break;
                task = std::move(m_actionQueue.front());
                m_actionQueue.pop();
            }

            if (task.isBrowser) {
                ULONGLONG now = GetTickCount64();
                auto& guard = m_ctrlWGuard[task.targetHwnd];
                if (now < guard.cooldownUntil) {
                    continue; // Đang tạm nghỉ 5s cho tab bị kẹt để người dùng kịp đổi sang tab khác
                }
                if (task.windowTitle != guard.lastTitle || (now - guard.windowStart) > 6000) {
                    guard.lastTitle = task.windowTitle;
                    guard.windowStart = now;
                    guard.count = 0;
                }
                guard.count++;
                if (guard.count >= 3) {
                    // Tuyệt đối không SW_MINIMIZE cả trình duyệt: chỉ tạm ngưng Ctrl+W 5s cho tab kẹt này
                    guard.cooldownUntil = now + 5000;
                    guard.count = 0;
                    continue;
                }
                if (GetForegroundWindow() == task.targetHwnd) {
                    SendSafeCtrlW();
                }
                if (m_ctrlWGuard.size() > 64) m_ctrlWGuard.clear();
            } else if (IsWindow(task.targetHwnd)) {
                ShowWindow(task.targetHwnd, SW_MINIMIZE);
            }

            PlaySound(TEXT("SystemExclamation"), NULL, SND_ALIAS | SND_ASYNC);
            Storage::LogViolation(task.totalViolations, task.keyword, task.windowTitle, task.processName);
        }
    }

    struct CtrlWGuardEntry {
        std::wstring lastTitle;
        ULONGLONG windowStart = 0;
        ULONGLONG cooldownUntil = 0;
        int count = 0;
    };

    std::mutex m_listMutex;
    std::vector<std::wstring> m_blacklistOrig;
    std::vector<std::wstring> m_blacklistLower;
    std::vector<std::wstring> m_whitelistLower;
    std::unordered_map<std::wstring, ULONGLONG> m_tempAllowed;
    std::unordered_map<DWORD, ProcessCacheEntry> m_pidCache;
    std::unordered_map<HWND, ULONGLONG> m_ytUnvouchedSince;
    std::unordered_map<HWND, CtrlWGuardEntry> m_ctrlWGuard;

    std::atomic<ULONGLONG> m_lastBlockTick{ 0 };

    std::atomic<bool> m_workerRunning{ false };
    std::thread m_worker;
    std::mutex m_queueMutex;
    std::condition_variable m_cv;
    std::queue<BlockActionTask> m_actionQueue;
};

} // namespace SafeBlocker
