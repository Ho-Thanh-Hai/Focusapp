#pragma once
#include <windows.h>
#include <shlwapi.h>
#include <string>
#include <vector>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <ctime>
#include "AppTypes.h"

#pragma comment(lib, "shlwapi.lib")

namespace Storage {

inline std::wstring GetAppDirectory() {
    WCHAR path[MAX_PATH] = {};
    GetModuleFileNameW(NULL, path, MAX_PATH);
    PathRemoveFileSpecW(path);
    return std::wstring(path);
}

inline std::wstring Utf8ToWide(const std::string& str) {
    if (str.empty()) return std::wstring();
    int size = MultiByteToWideChar(CP_UTF8, 0, str.c_str(), (int)str.size(), NULL, 0);
    std::wstring result(size, 0);
    MultiByteToWideChar(CP_UTF8, 0, str.c_str(), (int)str.size(), &result[0], size);
    return result;
}

inline std::string WideToUtf8(const std::wstring& wstr) {
    if (wstr.empty()) return std::string();
    int size = WideCharToMultiByte(CP_UTF8, 0, wstr.c_str(), (int)wstr.size(), NULL, 0, NULL, NULL);
    std::string result(size, 0);
    WideCharToMultiByte(CP_UTF8, 0, wstr.c_str(), (int)wstr.size(), &result[0], size, NULL, NULL);
    return result;
}

inline std::wstring GetTodayDateString() {
    auto now = std::chrono::system_clock::now();
    std::time_t nowTime = std::chrono::system_clock::to_time_t(now);
    std::tm ltm = {};
    localtime_s(&ltm, &nowTime);
    WCHAR buf[32] = {};
    wcsftime(buf, 32, L"%Y-%m-%d", &ltm);
    return std::wstring(buf);
}

inline std::wstring GetYesterdayDateString() {
    auto now = std::chrono::system_clock::now() - std::chrono::hours(24);
    std::time_t yTime = std::chrono::system_clock::to_time_t(now);
    std::tm ltm = {};
    localtime_s(&ltm, &yTime);
    WCHAR buf[32] = {};
    wcsftime(buf, 32, L"%Y-%m-%d", &ltm);
    return std::wstring(buf);
}

// ================= BLACKLIST =================
inline std::vector<std::wstring> LoadWordList(const std::wstring& filename, const std::vector<std::wstring>& defaults, const std::string& headerComment) {
    std::wstring filePath = GetAppDirectory() + L"\\" + filename;
    std::vector<std::wstring> list;

    std::ifstream file(filePath);
    if (file.is_open()) {
        std::string line;
        while (std::getline(file, line)) {
            size_t start = line.find_first_not_of(" \t\r\n");
            size_t end = line.find_last_not_of(" \t\r\n");
            if (start != std::string::npos && end != std::string::npos) {
                line = line.substr(start, end - start + 1);
                if (!line.empty() && line[0] != '#') {
                    list.push_back(Utf8ToWide(line));
                }
            }
        }
        file.close();
    } else if (!defaults.empty()) {
        list = defaults;
        std::ofstream outFile(filePath);
        if (outFile.is_open()) {
            outFile << headerComment << "\n";
            for (const auto& item : list) {
                outFile << WideToUtf8(item) << "\n";
            }
            outFile.close();
        }
    }
    return list;
}

inline void SaveWordList(const std::wstring& filename, const std::vector<std::wstring>& list, const std::string& headerComment) {
    std::wstring filePath = GetAppDirectory() + L"\\" + filename;
    std::ofstream outFile(filePath);
    if (outFile.is_open()) {
        outFile << headerComment << "\n";
        for (const auto& item : list) {
            outFile << WideToUtf8(item) << "\n";
        }
        outFile.close();
    }
}

inline std::vector<std::wstring> LoadBlacklist() {
    static const std::vector<std::wstring> defaults = {
        L"facebook", L"twitter", L"instagram", L"tiktok", L"youtube",
        L"xvideos", L"xvideo", L"rule34", L"r34video", L"r34 video",
        L"xhamster", L"xnhau", L"thread", L"threads", L"nude", L"18+",
        L"xnxx", L"vlxx", L"netflix", L"bilibili", L"reddit"
    };
    return LoadWordList(L"blacklist.txt", defaults, "# Danh sach tu khoa bi chan trong che do Focus (1 tu khoa/dong)");
}

inline void SaveBlacklist(const std::vector<std::wstring>& list) {
    SaveWordList(L"blacklist.txt", list, "# Danh sach tu khoa bi chan trong che do Focus (1 tu khoa/dong)");
}

// ================= WHITELIST (NGOẠI LỆ HỌC TẬP / LÀM VIỆC) =================
inline std::vector<std::wstring> LoadWhitelist() {
    static const std::vector<std::wstring> defaults = {
        L"tutorial", L"lập trình", L"bài giảng", L"học tập", L"documentation", L"c++", L"course",
        L"blender", L"unity", L"unreal", L"godot", L"python", L"c#", L"rigging", L"shader",
        L"ui/ux", L"hướng dẫn", L"english", L"ielts", L"toán", L"lecture"
    };
    return LoadWordList(L"whitelist.txt", defaults, "# Tu khoa ngoai le duoc phep mo ngay ca khi co tu khoa cam (VD: youtube tutorial)");
}

inline void SaveWhitelist(const std::vector<std::wstring>& list) {
    SaveWordList(L"whitelist.txt", list, "# Tu khoa ngoai le duoc phep mo ngay ca khi co tu khoa cam (VD: youtube tutorial)");
}

// ================= SCHEDULES (KHUNG GIỜ KHÓA CỐ ĐỊNH) =================
inline std::wstring FormatMinutesHHMM(int mins) {
    mins = ((mins % 1440) + 1440) % 1440;
    WCHAR buf[16] = {};
    swprintf_s(buf, L"%02d:%02d", mins / 60, mins % 60);
    return buf;
}

inline std::wstring FormatDayMask(uint8_t mask) {
    mask &= 0x7F;
    if (mask == 0x7F) return L"Cả tuần";
    if (mask == 0x1F) return L"T2–T6";
    if (mask == 0x60) return L"T7–CN";
    if (mask == 0) return L"Không ngày nào";
    static const wchar_t* names[7] = { L"T2", L"T3", L"T4", L"T5", L"T6", L"T7", L"CN" };
    std::wstring out;
    for (int i = 0; i < 7; ++i) {
        if (mask & (1 << i)) {
            if (!out.empty()) out += L", ";
            out += names[i];
        }
    }
    return out;
}

inline std::vector<ScheduleSlot> LoadSchedules() {
    std::wstring filePath = GetAppDirectory() + L"\\schedules.txt";
    std::vector<ScheduleSlot> slots;
    std::ifstream file(filePath);
    if (file.is_open()) {
        std::string line;
        while (std::getline(file, line)) {
            size_t start = line.find_first_not_of(" \t\r\n");
            size_t end = line.find_last_not_of(" \t\r\n");
            if (start == std::string::npos) continue;
            line = line.substr(start, end - start + 1);
            if (line.empty() || line[0] == '#') continue;
            int sh = 0, sm = 0, eh = 0, em = 0, mask = 0x7F, en = 1;
            if (sscanf_s(line.c_str(), "%d:%d-%d:%d|%d|%d", &sh, &sm, &eh, &em, &mask, &en) == 6) {
                if (sh >= 0 && sh < 24 && sm >= 0 && sm < 60 && eh >= 0 && eh < 24 && em >= 0 && em < 60) {
                    slots.push_back({ sh * 60 + sm, eh * 60 + em, static_cast<uint8_t>(mask & 0x7F), en != 0 });
                }
            }
        }
        return slots;
    }

    // Seed templates disabled so first launch lets the user pick exact hours before locking.
    slots.push_back({ 7 * 60 + 30, 21 * 60 + 30, 0x7F, false });
    slots.push_back({ 22 * 60 + 30, 7 * 60, 0x7F, false });
    std::ofstream outFile(filePath);
    if (outFile.is_open()) {
        outFile << "# Khung gio khoa co dinh: HH:MM-HH:MM|dayMask(T2=1..CN=64)|enabled(0/1)\n";
        for (const auto& s : slots) {
            outFile << WideToUtf8(FormatMinutesHHMM(s.startMin)) << "-"
                    << WideToUtf8(FormatMinutesHHMM(s.endMin)) << "|"
                    << (int)s.dayMask << "|" << (s.enabled ? 1 : 0) << "\n";
        }
    }
    return slots;
}

inline void SaveSchedules(const std::vector<ScheduleSlot>& slots) {
    std::wstring filePath = GetAppDirectory() + L"\\schedules.txt";
    std::ofstream outFile(filePath);
    if (outFile.is_open()) {
        outFile << "# Khung gio khoa co dinh: HH:MM-HH:MM|dayMask(T2=1..CN=64)|enabled(0/1)\n";
        for (const auto& s : slots) {
            outFile << WideToUtf8(FormatMinutesHHMM(s.startMin)) << "-"
                    << WideToUtf8(FormatMinutesHHMM(s.endMin)) << "|"
                    << (int)(s.dayMask & 0x7F) << "|" << (s.enabled ? 1 : 0) << "\n";
        }
    }
}

// Pure evaluator matching FocusExtension/schedule_logic.js. tmWday: 0=Sun..6=Sat.
inline ScheduleStatus EvaluateScheduleAt(const std::vector<ScheduleSlot>& slots, int tmWday, int nowMin) {
    ScheduleStatus st;
    int dayBit = (tmWday == 0) ? 6 : (tmWday - 1);
    int prevDayBit = (dayBit + 6) % 7;

    for (const auto& s : slots) {
        if (!s.enabled) continue;
        uint8_t mask = s.dayMask & 0x7F;
        if (mask == 0) continue;

        bool active = false;
        int remain = 0;
        if (s.startMin == s.endMin) {
            if (mask & (1 << dayBit)) {
                active = true;
                remain = 1440 - nowMin;
            }
        } else if (s.startMin < s.endMin) {
            if ((mask & (1 << dayBit)) && nowMin >= s.startMin && nowMin < s.endMin) {
                active = true;
                remain = s.endMin - nowMin;
            }
        } else {
            // Overnight slot: evening part uses today's mask; early morning uses yesterday's mask.
            if ((mask & (1 << dayBit)) && nowMin >= s.startMin) {
                active = true;
                remain = (1440 - nowMin) + s.endMin;
            } else if ((mask & (1 << prevDayBit)) && nowMin < s.endMin) {
                active = true;
                remain = s.endMin - nowMin;
            }
        }

        if (active && (!st.locked || remain > st.remainMinutes)) {
            st.locked = true;
            st.remainMinutes = remain;
            st.activeLabel = FormatMinutesHHMM(s.startMin) + L" → " + FormatMinutesHHMM(s.endMin);
        }
    }
    return st;
}

inline ScheduleStatus IsScheduleLockedNow(const std::vector<ScheduleSlot>& slots) {
    auto now = std::chrono::system_clock::now();
    std::time_t nowTime = std::chrono::system_clock::to_time_t(now);
    std::tm ltm = {};
    localtime_s(&ltm, &nowTime);
    return EvaluateScheduleAt(slots, ltm.tm_wday, ltm.tm_hour * 60 + ltm.tm_min);
}

// ================= TASKS (KẾ HOẠCH LẦN TỚI) =================
inline std::vector<TaskItem> LoadTasks() {
    std::wstring filePath = GetAppDirectory() + L"\\tasks.txt";
    std::vector<TaskItem> tasks;

    std::ifstream file(filePath);
    if (file.is_open()) {
        std::string line;
        while (std::getline(file, line)) {
            size_t start = line.find_first_not_of(" \t\r\n");
            size_t end = line.find_last_not_of(" \t\r\n");
            if (start != std::string::npos && end != std::string::npos) {
                line = line.substr(start, end - start + 1);
                if (line.size() >= 4 && line[0] == '[' && line[2] == ']') {
                    bool done = (line[1] == 'X' || line[1] == 'x' || line[1] == '1');
                    std::string taskContent = line.substr(4);
                    size_t cStart = taskContent.find_first_not_of(" \t");
                    if (cStart != std::string::npos) {
                        taskContent = taskContent.substr(cStart);
                    }
                    if (!taskContent.empty()) {
                        tasks.push_back({ Utf8ToWide(taskContent), done });
                    }
                } else if (!line.empty() && line[0] != '#') {
                    tasks.push_back({ Utf8ToWide(line), false });
                }
            }
        }
        file.close();
    }
    return tasks;
}

inline void SaveTasks(const std::vector<TaskItem>& tasks) {
    std::wstring filePath = GetAppDirectory() + L"\\tasks.txt";
    std::ofstream outFile(filePath);
    if (outFile.is_open()) {
        outFile << "# Danh sach ke hoach cho lan mo may tiep theo\n";
        for (const auto& item : tasks) {
            outFile << (item.completed ? "[X] " : "[ ] ") << WideToUtf8(item.text) << "\n";
        }
        outFile.close();
    }
}

// ================= CONFIG & STATS INI =================
inline void LoadConfig(AppSettings& settings, DailyStats& stats) {
    std::wstring iniPath = GetAppDirectory() + L"\\config.ini";
    settings.timerMode = static_cast<TimerMode>(GetPrivateProfileIntW(L"FocusApp", L"TimerMode", 2, iniPath.c_str()));
    settings.customMinutes = GetPrivateProfileIntW(L"FocusApp", L"CustomMinutes", 30, iniPath.c_str());
    if (settings.customMinutes <= 0) settings.customMinutes = 30;
    settings.pomodoroWorkMinutes = GetPrivateProfileIntW(L"FocusApp", L"PomodoroWork", 25, iniPath.c_str());
    settings.pomodoroBreakMinutes = GetPrivateProfileIntW(L"FocusApp", L"PomodoroBreak", 5, iniPath.c_str());
    settings.motivationEnabled = (GetPrivateProfileIntW(L"FocusApp", L"MotivationEnabled", 1, iniPath.c_str()) != 0);
    settings.askTasksOnExit = (GetPrivateProfileIntW(L"FocusApp", L"AskTasksOnExit", 1, iniPath.c_str()) != 0);
    settings.strictBlock = (GetPrivateProfileIntW(L"FocusApp", L"StrictBlock", 1, iniPath.c_str()) != 0);
    settings.eyeCareEnabled = (GetPrivateProfileIntW(L"FocusApp", L"EyeCareEnabled", 1, iniPath.c_str()) != 0);
    settings.ambientSound = static_cast<AmbientSoundType>(GetPrivateProfileIntW(L"FocusApp", L"AmbientSound", 0, iniPath.c_str()));
    int volPct = GetPrivateProfileIntW(L"FocusApp", L"AmbientVolume", 35, iniPath.c_str());
    settings.ambientVolume = (std::max)(0.05f, (std::min)(1.0f, volPct / 100.0f));

    // Đọc thống kê ngày
    WCHAR dateBuf[32] = {};
    GetPrivateProfileStringW(L"Stats", L"LastDate", L"", dateBuf, 32, iniPath.c_str());
    std::wstring today = GetTodayDateString();
    std::wstring yesterday = GetYesterdayDateString();
    int savedStreak = GetPrivateProfileIntW(L"Stats", L"StreakDays", 0, iniPath.c_str());

    stats.lastDate = today;
    if (std::wstring(dateBuf) == today) {
        stats.todayFocusSeconds = GetPrivateProfileIntW(L"Stats", L"TodayFocusSeconds", 0, iniPath.c_str());
        stats.sessionsCompleted = GetPrivateProfileIntW(L"Stats", L"SessionsCompleted", 0, iniPath.c_str());
        stats.streakDays = savedStreak > 0 ? savedStreak : 1;
    } else if (std::wstring(dateBuf) == yesterday) {
        stats.todayFocusSeconds = 0;
        stats.sessionsCompleted = 0;
        stats.streakDays = savedStreak; // Tiếp nối streak khi bắt đầu tập trung hôm nay
    } else {
        stats.todayFocusSeconds = 0;
        stats.sessionsCompleted = 0;
        stats.streakDays = 0;
    }

    // Đọc số lần vi phạm từ log.txt nếu có
    std::wstring logPath = GetAppDirectory() + L"\\log.txt";
    std::ifstream logFile(logPath);
    if (logFile.is_open()) {
        std::string line;
        while (std::getline(logFile, line)) {
            if (line.find("Tong so lan vi pham:") != std::string::npos) {
                size_t pos = line.find(":");
                if (pos != std::string::npos) {
                    try {
                        settings.totalViolations = std::stoi(line.substr(pos + 1));
                    } catch (...) {}
                }
            }
        }
        logFile.close();
    }
}

inline void SaveConfig(const AppSettings& settings, const DailyStats& stats) {
    std::wstring iniPath = GetAppDirectory() + L"\\config.ini";
    WritePrivateProfileStringW(L"FocusApp", L"TimerMode", std::to_wstring((int)settings.timerMode).c_str(), iniPath.c_str());
    WritePrivateProfileStringW(L"FocusApp", L"CustomMinutes", std::to_wstring(settings.customMinutes).c_str(), iniPath.c_str());
    WritePrivateProfileStringW(L"FocusApp", L"PomodoroWork", std::to_wstring(settings.pomodoroWorkMinutes).c_str(), iniPath.c_str());
    WritePrivateProfileStringW(L"FocusApp", L"PomodoroBreak", std::to_wstring(settings.pomodoroBreakMinutes).c_str(), iniPath.c_str());
    WritePrivateProfileStringW(L"FocusApp", L"MotivationEnabled", settings.motivationEnabled ? L"1" : L"0", iniPath.c_str());
    WritePrivateProfileStringW(L"FocusApp", L"AskTasksOnExit", settings.askTasksOnExit ? L"1" : L"0", iniPath.c_str());
    WritePrivateProfileStringW(L"FocusApp", L"StrictBlock", settings.strictBlock ? L"1" : L"0", iniPath.c_str());
    WritePrivateProfileStringW(L"FocusApp", L"EyeCareEnabled", settings.eyeCareEnabled ? L"1" : L"0", iniPath.c_str());
    WritePrivateProfileStringW(L"FocusApp", L"AmbientSound", std::to_wstring((int)settings.ambientSound).c_str(), iniPath.c_str());
    WritePrivateProfileStringW(L"FocusApp", L"AmbientVolume", std::to_wstring((int)(settings.ambientVolume * 100.0f)).c_str(), iniPath.c_str());

    WritePrivateProfileStringW(L"Stats", L"LastDate", stats.lastDate.c_str(), iniPath.c_str());
    WritePrivateProfileStringW(L"Stats", L"TodayFocusSeconds", std::to_wstring(stats.todayFocusSeconds).c_str(), iniPath.c_str());
    WritePrivateProfileStringW(L"Stats", L"StreakDays", std::to_wstring(stats.streakDays).c_str(), iniPath.c_str());
    WritePrivateProfileStringW(L"Stats", L"SessionsCompleted", std::to_wstring(stats.sessionsCompleted).c_str(), iniPath.c_str());
}

// ================= LOGGING =================
inline void LogViolation(int totalViolations, const std::wstring& keyword, const std::wstring& windowTitle, const std::wstring& processName) {
    std::wstring logPath = GetAppDirectory() + L"\\log.txt";

    auto now = std::chrono::system_clock::now();
    std::time_t nowTime = std::chrono::system_clock::to_time_t(now);
    std::tm ltm = {};
    localtime_s(&ltm, &nowTime);

    std::ofstream logFile(logPath, std::ios::app);
    if (logFile.is_open()) {
        char timeBuf[64];
        std::strftime(timeBuf, sizeof(timeBuf), "%Y-%m-%d %H:%M:%S", &ltm);

        logFile << "[" << timeBuf << "] BI CHAN! Tu khoa: \"" << WideToUtf8(keyword) << "\""
                << " | Cua so: \"" << WideToUtf8(windowTitle) << "\""
                << " | Tien trinh: " << WideToUtf8(processName) << "\n";
        logFile << "Tong so lan vi pham: " << totalViolations << "\n";
        logFile.close();
    }
}

inline void LogEvent(const std::wstring& category, const std::wstring& message) {
    std::wstring logPath = GetAppDirectory() + L"\\log.txt";
    auto now = std::chrono::system_clock::now();
    std::time_t nowTime = std::chrono::system_clock::to_time_t(now);
    std::tm ltm = {};
    localtime_s(&ltm, &nowTime);

    std::ofstream logFile(logPath, std::ios::app);
    if (logFile.is_open()) {
        char timeBuf[64];
        std::strftime(timeBuf, sizeof(timeBuf), "%Y-%m-%d %H:%M:%S", &ltm);
        logFile << "[" << timeBuf << "] [" << WideToUtf8(category) << "] " << WideToUtf8(message) << "\n";
    }
}

// ================= REGISTRY AUTOSTART =================
inline bool IsAutoStartEnabled() {
    HKEY hKey;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Run", 0, KEY_READ, &hKey) == ERROR_SUCCESS) {
        WCHAR value[MAX_PATH] = {};
        DWORD size = sizeof(value);
        LONG res = RegQueryValueExW(hKey, L"FocusApp", NULL, NULL, (LPBYTE)value, &size);
        RegCloseKey(hKey);
        return (res == ERROR_SUCCESS && size > sizeof(WCHAR));
    }
    return false;
}

inline bool SetAutoStart(bool enable) {
    HKEY hKey;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Run", 0, NULL, 0, KEY_SET_VALUE | KEY_QUERY_VALUE, NULL, &hKey, NULL) == ERROR_SUCCESS) {
        bool ok = false;
        if (enable) {
            WCHAR path[MAX_PATH] = {};
            GetModuleFileNameW(NULL, path, MAX_PATH);
            std::wstring quoted = L"\"" + std::wstring(path) + L"\" --startup";
            LONG res = RegSetValueExW(hKey, L"FocusApp", 0, REG_SZ, (const BYTE*)quoted.c_str(), (DWORD)((quoted.size() + 1) * sizeof(WCHAR)));
            ok = (res == ERROR_SUCCESS);
        } else {
            LONG res = RegDeleteValueW(hKey, L"FocusApp");
            ok = (res == ERROR_SUCCESS || res == ERROR_FILE_NOT_FOUND);
        }
        RegCloseKey(hKey);
        return ok;
    }
    return false;
}

} // namespace Storage
