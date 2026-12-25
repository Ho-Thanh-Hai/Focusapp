#pragma once
#include <windows.h>
#include <cstdint>
#include <string>
#include <vector>
#include <chrono>

enum class TimerMode {
    Continuous = 1,  // Chế độ đếm liên tục
    Pomodoro = 2,    // Chế độ Pomodoro (25p làm - 5p nghỉ)
    Custom = 3       // Hẹn giờ tùy chỉnh
};

enum class PomodoroState {
    Work,
    Break
};

enum class AmbientSoundType {
    None = 0,
    Rain = 1,       // Tiếng mưa rơi êm dịu
    Ocean = 2,      // Tiếng sóng biển thư giãn
    DeepFocus = 3   // Âm thanh tập trung sâu (Warm Drone + Brown Noise)
};

struct TaskItem {
    std::wstring text;
    bool completed = false;
};

struct DailyStats {
    std::wstring lastDate;      // YYYY-MM-DD
    int todayFocusSeconds = 0;  // Số giây tập trung hôm nay
    int streakDays = 0;         // Chuỗi ngày tập trung liên tiếp
    int sessionsCompleted = 0;  // Số phiên hoàn thành hôm nay
};

struct ScheduleSlot {
    int startMin = 450;         // 0..1439 (vd: 450 = 07:30)
    int endMin = 1290;          // 0..1439 (hỗ trợ xuyên đêm khi startMin > endMin)
    uint8_t dayMask = 0x7F;     // bit 0 = T2 .. bit 6 = CN
    bool enabled = true;
};

struct ScheduleStatus {
    bool locked = false;
    int remainMinutes = 0;
    std::wstring activeLabel;
};

struct AppSettings {
    TimerMode timerMode = TimerMode::Pomodoro;
    int customMinutes = 30;
    int pomodoroWorkMinutes = 25;
    int pomodoroBreakMinutes = 5;
    bool autoStartWindows = false;
    bool motivationEnabled = true;
    bool askTasksOnExit = true;
    bool strictBlock = true;           // true: Chặn ngay tức thì; false: Cảnh báo 3 giây trước khi đóng
    bool eyeCareEnabled = true;        // Nhắc nhở chớp mắt 20-20-20 mỗi 20 phút
    AmbientSoundType ambientSound = AmbientSoundType::None;
    float ambientVolume = 0.35f;       // 0.0 -> 1.0
    int totalViolations = 0;
};
