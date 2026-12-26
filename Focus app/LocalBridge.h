#pragma once
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <atomic>
#include <cstdio>
#include <functional>
#include <mutex>
#include <sstream>
#include <string>
#include <vector>
#include "AppTypes.h"
#include "Storage.h"

#pragma comment(lib, "ws2_32.lib")

namespace LocalBridge {

constexpr unsigned short BRIDGE_PORT = 38471;

inline std::string JsonEscapeUtf8(const std::string& in) {
    std::string out;
    out.reserve(in.size() + 8);
    for (unsigned char c : in) {
        switch (c) {
        case '"':  out += "\\\""; break;
        case '\\': out += "\\\\"; break;
        case '\b': out += "\\b"; break;
        case '\f': out += "\\f"; break;
        case '\n': out += "\\n"; break;
        case '\r': out += "\\r"; break;
        case '\t': out += "\\t"; break;
        default:
            if (c < 0x20) {
                char hex[8];
                sprintf_s(hex, "\\u%04x", c);
                out += hex;
            } else {
                out.push_back((char)c);
            }
        }
    }
    return out;
}

inline void AppendUtf8Codepoint(std::string& out, unsigned int cp) {
    if (cp <= 0x7F) {
        out.push_back((char)cp);
    } else if (cp <= 0x7FF) {
        out.push_back((char)(0xC0 | (cp >> 6)));
        out.push_back((char)(0x80 | (cp & 0x3F)));
    } else if (cp <= 0xFFFF) {
        out.push_back((char)(0xE0 | (cp >> 12)));
        out.push_back((char)(0x80 | ((cp >> 6) & 0x3F)));
        out.push_back((char)(0x80 | (cp & 0x3F)));
    } else if (cp <= 0x10FFFF) {
        out.push_back((char)(0xF0 | (cp >> 18)));
        out.push_back((char)(0x80 | ((cp >> 12) & 0x3F)));
        out.push_back((char)(0x80 | ((cp >> 6) & 0x3F)));
        out.push_back((char)(0x80 | (cp & 0x3F)));
    }
}

inline bool ParseHex4(const std::string& s, size_t pos, unsigned int& out) {
    if (pos + 4 > s.size()) return false;
    unsigned int val = 0;
    for (int i = 0; i < 4; ++i) {
        char c = s[pos + i];
        val <<= 4;
        if (c >= '0' && c <= '9') val |= (unsigned int)(c - '0');
        else if (c >= 'a' && c <= 'f') val |= (unsigned int)(10 + c - 'a');
        else if (c >= 'A' && c <= 'F') val |= (unsigned int)(10 + c - 'A');
        else return false;
    }
    out = val;
    return true;
}

// Lightweight JSON string extractor for flat objects sent by FocusExtension.
inline std::string ExtractJsonString(const std::string& json, const char* key) {
    std::string needle = std::string("\"") + key + "\"";
    size_t pos = json.find(needle);
    if (pos == std::string::npos) return {};
    pos = json.find(':', pos + needle.size());
    if (pos == std::string::npos) return {};
    pos = json.find_first_not_of(" \t\r\n", pos + 1);
    if (pos == std::string::npos || json[pos] != '"') return {};
    ++pos;

    std::string out;
    while (pos < json.size()) {
        char c = json[pos++];
        if (c == '"') break;
        if (c == '\\' && pos < json.size()) {
            char e = json[pos++];
            switch (e) {
            case '"':  out.push_back('"'); break;
            case '\\': out.push_back('\\'); break;
            case '/':  out.push_back('/'); break;
            case 'b':  out.push_back('\b'); break;
            case 'f':  out.push_back('\f'); break;
            case 'n':  out.push_back('\n'); break;
            case 'r':  out.push_back('\r'); break;
            case 't':  out.push_back('\t'); break;
            case 'u': {
                unsigned int cp = 0;
                if (ParseHex4(json, pos, cp)) {
                    pos += 4;
                    if (cp >= 0xD800 && cp <= 0xDBFF && pos + 6 <= json.size() && json[pos] == '\\' && json[pos + 1] == 'u') {
                        unsigned int low = 0;
                        if (ParseHex4(json, pos + 2, low) && low >= 0xDC00 && low <= 0xDFFF) {
                            pos += 6;
                            cp = 0x10000 + (((cp - 0xD800) << 10) | (low - 0xDC00));
                        }
                    }
                    AppendUtf8Codepoint(out, cp);
                }
                break;
            }
            default: out.push_back(e); break;
            }
        } else {
            out.push_back(c);
        }
    }
    return out;
}

inline bool ExtractJsonBool(const std::string& json, const char* key) {
    std::string needle = std::string("\"") + key + "\"";
    size_t pos = json.find(needle);
    if (pos == std::string::npos) return false;
    pos = json.find(':', pos + needle.size());
    if (pos == std::string::npos) return false;
    pos = json.find_first_not_of(" \t\r\n", pos + 1);
    if (pos == std::string::npos) return false;
    return json.compare(pos, 4, "true") == 0;
}

class BridgeServer {
public:
    using ViolationCallback = std::function<void()>;

    BridgeServer() = default;
    ~BridgeServer() { Shutdown(); }

    void SetViolationCallback(ViolationCallback cb) {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_onViolation = std::move(cb);
    }

    bool Start() {
        if (m_running.exchange(true)) return true;

        WSADATA wsa = {};
        if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
            m_running = false;
            return false;
        }
        m_wsaStarted = true;

        SOCKET ls = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        if (ls == INVALID_SOCKET) {
            Shutdown();
            return false;
        }

        int opt = 1;
        setsockopt(ls, SOL_SOCKET, SO_REUSEADDR, (const char*)&opt, sizeof(opt));

        sockaddr_in addr = {};
        addr.sin_family = AF_INET;
        addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        addr.sin_port = htons(BRIDGE_PORT);

        if (bind(ls, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR || listen(ls, 8) == SOCKET_ERROR) {
            int err = WSAGetLastError();
            Storage::LogEvent(L"LOCALBRIDGE ERROR", L"Khong the mo cong " + std::to_wstring(BRIDGE_PORT) + L" (WSAError=" + std::to_wstring(err) + L")");
            closesocket(ls);
            Shutdown();
            return false;
        }

        m_listenSock = ls;
        m_thread = std::thread(&BridgeServer::ServerLoop, this);
        return true;
    }

    void Shutdown() {
        m_running = false;
        if (m_listenSock != INVALID_SOCKET) {
            closesocket(m_listenSock);
            m_listenSock = INVALID_SOCKET;
        }
        if (m_thread.joinable()) m_thread.join();
        if (m_wsaStarted) {
            WSACleanup();
            m_wsaStarted = false;
        }
    }

    void UpdatePolicySnapshot(
        bool locked,
        bool inSchedule,
        bool isFocusing,
        int remainMin,
        bool techSafe,
        bool emergencyOverride,
        const std::vector<ScheduleSlot>& schedules,
        const std::vector<std::wstring>& blacklist,
        const std::vector<std::wstring>& whitelist)
    {
        std::ostringstream os;
        os << "{"
           << "\"locked\":" << (locked ? "true" : "false") << ","
           << "\"inSchedule\":" << (inSchedule ? "true" : "false") << ","
           << "\"isFocusing\":" << (isFocusing ? "true" : "false") << ","
           << "\"remainMin\":" << remainMin << ","
           << "\"techSafe\":" << (techSafe ? "true" : "false") << ","
           << "\"emergencyOverride\":" << (emergencyOverride ? "true" : "false") << ","
           << "\"schedules\":[";
        for (size_t i = 0; i < schedules.size(); ++i) {
            const auto& s = schedules[i];
            if (i) os << ",";
            os << "{\"startMin\":" << s.startMin
               << ",\"endMin\":" << s.endMin
               << ",\"dayMask\":" << (int)(s.dayMask & 0x7F)
               << ",\"enabled\":" << (s.enabled ? "true" : "false") << "}";
        }
        os << "],\"blacklist\":[";
        for (size_t i = 0; i < blacklist.size(); ++i) {
            if (i) os << ",";
            os << "\"" << JsonEscapeUtf8(Storage::WideToUtf8(blacklist[i])) << "\"";
        }
        os << "],\"whitelist\":[";
        for (size_t i = 0; i < whitelist.size(); ++i) {
            if (i) os << ",";
            os << "\"" << JsonEscapeUtf8(Storage::WideToUtf8(whitelist[i])) << "\"";
        }
        os << "]}";

        std::lock_guard<std::mutex> lock(m_mutex);
        m_policyJson = os.str();
    }

    void GetExtensionHealth(ULONGLONG& outLastBeatMsAgo, std::wstring& outVisibleTitleRaw, ULONGLONG& outTitleAgeMs, bool& outWorkProfile) {
        ULONGLONG now = GetTickCount64();
        std::lock_guard<std::mutex> lock(m_mutex);
        outLastBeatMsAgo = (m_lastHeartbeatTick == 0) ? 9999999ULL : (now - m_lastHeartbeatTick);
        outVisibleTitleRaw = m_lastVisibleYtTitle;
        outTitleAgeMs = (m_lastVisibleTitleTick == 0) ? 9999999ULL : (now - m_lastVisibleTitleTick);
        outWorkProfile = (m_lastWorkProfileTick != 0 && (now - m_lastWorkProfileTick) < 5500) && m_lastWorkProfile;
    }

private:
    void ServerLoop() {
        while (m_running) {
            SOCKET ls = m_listenSock;
            if (ls == INVALID_SOCKET) break;

            fd_set readSet;
            FD_ZERO(&readSet);
            FD_SET(ls, &readSet);
            timeval tv = { 0, 200000 }; // 200ms poll for responsive clean shutdown
            int sel = select(0, &readSet, nullptr, nullptr, &tv);
            if (!m_running) break;
            if (sel <= 0 || !FD_ISSET(ls, &readSet)) continue;

            SOCKET client = accept(ls, nullptr, nullptr);
            if (client == INVALID_SOCKET) continue;

            DWORD timeoutMs = 400;
            setsockopt(client, SOL_SOCKET, SO_RCVTIMEO, (const char*)&timeoutMs, sizeof(timeoutMs));
            setsockopt(client, SOL_SOCKET, SO_SNDTIMEO, (const char*)&timeoutMs, sizeof(timeoutMs));

            HandleClient(client);
            closesocket(client);
        }
    }

    void HandleClient(SOCKET client) {
        std::string req;
        req.reserve(1024);
        char buf[2048];
        int contentLen = -1;
        size_t headerEnd = std::string::npos;

        // Bound request size to 16KB for loopback safety.
        while (req.size() < 16384) {
            int n = recv(client, buf, sizeof(buf), 0);
            if (n <= 0) break;
            req.append(buf, n);
            if (headerEnd == std::string::npos) {
                headerEnd = req.find("\r\n\r\n");
                if (headerEnd != std::string::npos) {
                    std::string headers = req.substr(0, headerEnd);
                    size_t cl = headers.find("Content-Length:");
                    if (cl == std::string::npos) cl = headers.find("content-length:");
                    if (cl != std::string::npos) {
                        contentLen = atoi(headers.c_str() + cl + 15);
                        if (contentLen < 0) contentLen = 0;
                        if (contentLen > 12288) contentLen = 12288;
                    } else {
                        contentLen = 0;
                    }
                }
            }
            if (headerEnd != std::string::npos && (int)(req.size() - (headerEnd + 4)) >= contentLen) {
                break;
            }
        }
        if (req.empty()) return;

        if (req.rfind("OPTIONS ", 0) == 0) {
            SendResponse(client, "204 No Content", "");
            return;
        }

        bool isHeartbeat = (req.rfind("POST /heartbeat", 0) == 0);
        bool isStatus = (req.rfind("GET /status", 0) == 0);
        if (!isHeartbeat && !isStatus) {
            SendResponse(client, "404 Not Found", "{\"error\":\"not_found\"}");
            return;
        }

        std::string body = (headerEnd != std::string::npos && req.size() > headerEnd + 4)
            ? req.substr(headerEnd + 4) : "";

        ViolationCallback vioCb;
        std::string responseJson;
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            if (isHeartbeat) {
                ULONGLONG now = GetTickCount64();
                m_lastHeartbeatTick = now;

                std::string visTitle = ExtractJsonString(body, "visibleTitle");
                if (!visTitle.empty()) {
                    m_lastVisibleYtTitle = Storage::Utf8ToWide(visTitle);
                    m_lastVisibleTitleTick = now;
                }
                if (body.find("\"workProfile\"") != std::string::npos) {
                    m_lastWorkProfile = ExtractJsonBool(body, "workProfile");
                    m_lastWorkProfileTick = now;
                }

                std::string evt = ExtractJsonString(body, "event");
                if (!evt.empty()) {
                    std::wstring videoTitle = Storage::Utf8ToWide(ExtractJsonString(body, "videoTitle"));
                    std::wstring reason = Storage::Utf8ToWide(ExtractJsonString(body, "reason"));
                    std::wstring browser = Storage::Utf8ToWide(ExtractJsonString(body, "browser"));
                    if (evt == "gray_unlock") {
                        Storage::LogEvent(L"MO KHOA VUNG XAM", L"Video: \"" + videoTitle + L"\" | Ly do: \"" + reason + L"\" | Trinh duyet: " + browser);
                    } else if (evt == "blocked_video") {
                        Storage::LogEvent(L"EXT CHAN VIDEO", L"Video: \"" + videoTitle + L"\" | Ly do: \"" + reason + L"\"");
                        vioCb = m_onViolation;
                    }
                }
            }
            responseJson = m_policyJson;
        }

        if (vioCb) vioCb();
        SendResponse(client, "200 OK", responseJson);
    }

    static void SendResponse(SOCKET client, const char* status, const std::string& json) {
        std::ostringstream os;
        os << "HTTP/1.1 " << status << "\r\n"
           << "Content-Type: application/json; charset=utf-8\r\n"
           << "Access-Control-Allow-Origin: *\r\n"
           << "Access-Control-Allow-Methods: GET, POST, OPTIONS\r\n"
           << "Access-Control-Allow-Headers: Content-Type\r\n"
           << "Cache-Control: no-store\r\n"
           << "Content-Length: " << json.size() << "\r\n"
           << "Connection: close\r\n\r\n"
           << json;
        std::string resp = os.str();
        send(client, resp.c_str(), (int)resp.size(), 0);
    }

    std::atomic<bool> m_running{ false };
    bool m_wsaStarted = false;
    std::atomic<SOCKET> m_listenSock{ INVALID_SOCKET };
    std::thread m_thread;

    std::mutex m_mutex;
    std::string m_policyJson = "{\"locked\":false,\"inSchedule\":false,\"isFocusing\":false,\"remainMin\":0,\"techSafe\":false,\"emergencyOverride\":false,\"schedules\":[],\"blacklist\":[],\"whitelist\":[]}";
    ULONGLONG m_lastHeartbeatTick = 0;
    std::wstring m_lastVisibleYtTitle;
    ULONGLONG m_lastVisibleTitleTick = 0;
    bool m_lastWorkProfile = false;
    ULONGLONG m_lastWorkProfileTick = 0;
    ViolationCallback m_onViolation;
};

} // namespace LocalBridge
