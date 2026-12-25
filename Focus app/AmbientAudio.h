#pragma once
#include <windows.h>
#include <mmsystem.h>
#include <thread>
#include <atomic>
#include <vector>
#include <cmath>
#include <cstdint>
#include "AppTypes.h"

#pragma comment(lib, "winmm.lib")

// Bộ tổng hợp âm thanh tập trung cục bộ (Procedural Ambient Audio Engine)
// 100% thuần C++, không cần file MP3 ngoài, siêu nhẹ (~0.1% CPU)
class AmbientAudioEngine {
public:
    AmbientAudioEngine() = default;
    ~AmbientAudioEngine() {
        StopImmediate();
    }

    void SetMode(AmbientSoundType mode, float volume) {
        m_volume.store(volume);
        AmbientSoundType prev = m_mode.exchange(mode);
        if (mode == AmbientSoundType::None) {
            StopThread();
        } else if (prev == AmbientSoundType::None) {
            StartThread();
        }
    }

    void SetVolume(float volume) {
        m_volume.store(volume);
    }

    AmbientSoundType GetMode() const {
        return m_mode.load();
    }

    // Dùng khi thoát khẩn cấp để dừng tức thì
    void StopImmediate() {
        m_mode.store(AmbientSoundType::None);
        m_running.store(false);
        if (m_hWaveOut) {
            waveOutReset(m_hWaveOut);
        }
        if (m_thread.joinable()) {
            m_thread.join();
        }
    }

private:
    void StartThread() {
        StopThread();
        m_running.store(true);
        m_thread = std::thread(&AmbientAudioEngine::AudioLoop, this);
    }

    void StopThread() {
        m_running.store(false);
        if (m_thread.joinable()) {
            m_thread.join();
        }
    }

    static inline uint32_t XorShift32(uint32_t& state) {
        state ^= state << 13;
        state ^= state >> 17;
        state ^= state << 5;
        return state;
    }

    void AudioLoop() {
        constexpr DWORD SAMPLE_RATE = 22050;
        constexpr int CHANNELS = 2;
        constexpr int FRAMES = 2048;
        constexpr int NUM_BUFS = 3;

        WAVEFORMATEX wfx = {};
        wfx.wFormatTag = WAVE_FORMAT_PCM;
        wfx.nChannels = CHANNELS;
        wfx.nSamplesPerSec = SAMPLE_RATE;
        wfx.wBitsPerSample = 16;
        wfx.nBlockAlign = (wfx.nChannels * wfx.wBitsPerSample) / 8;
        wfx.nAvgBytesPerSec = wfx.nSamplesPerSec * wfx.nBlockAlign;

        HANDLE hEvent = CreateEventW(NULL, FALSE, FALSE, NULL);
        HWAVEOUT hWaveOut = NULL;
        if (waveOutOpen(&hWaveOut, WAVE_MAPPER, &wfx, (DWORD_PTR)hEvent, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) {
            if (hEvent) CloseHandle(hEvent);
            return;
        }
        m_hWaveOut = hWaveOut;

        std::vector<int16_t> buffers[NUM_BUFS];
        WAVEHDR headers[NUM_BUFS] = {};
        for (int i = 0; i < NUM_BUFS; ++i) {
            buffers[i].resize(FRAMES * CHANNELS, 0);
            headers[i].lpData = reinterpret_cast<LPSTR>(buffers[i].data());
            headers[i].dwBufferLength = (DWORD)(buffers[i].size() * sizeof(int16_t));
            waveOutPrepareHeader(hWaveOut, &headers[i], sizeof(WAVEHDR));
            headers[i].dwFlags |= WHDR_DONE;
        }

        uint32_t rngL = 0x12345678u;
        uint32_t rngR = 0x87654321u;
        float lpL = 0.0f, lpR = 0.0f;
        float bpL = 0.0f, bpR = 0.0f;
        double phase1 = 0.0, phase2 = 0.0, waveModPhase = 0.0;

        while (m_running.load()) {
            bool queuedAny = false;
            for (int b = 0; b < NUM_BUFS; ++b) {
                if (headers[b].dwFlags & WHDR_DONE) {
                    AmbientSoundType curMode = m_mode.load();
                    float vol = m_volume.load();

                    for (int f = 0; f < FRAMES; ++f) {
                        float whiteL = ((int32_t)(XorShift32(rngL) & 0xFFFF) - 32768) / 32768.0f;
                        float whiteR = ((int32_t)(XorShift32(rngR) & 0xFFFF) - 32768) / 32768.0f;

                        float outL = 0.0f, outR = 0.0f;

                        if (curMode == AmbientSoundType::Rain) {
                            // Tiếng mưa ấm áp: lọc thông thấp mượt + hạt mưa nhẹ ngẫu nhiên
                            lpL = lpL * 0.92f + whiteL * 0.08f;
                            lpR = lpR * 0.92f + whiteR * 0.08f;
                            bpL = bpL * 0.65f + (whiteL - lpL) * 0.05f;
                            bpR = bpR * 0.65f + (whiteR - lpR) * 0.05f;
                            outL = (lpL * 1.4f + bpL * 0.9f) * 0.55f;
                            outR = (lpR * 1.4f + bpR * 0.9f) * 0.55f;
                        } else if (curMode == AmbientSoundType::Ocean) {
                            // Sóng biển vỗ nhịp chậm ~0.12 Hz (chu kỳ ~8 giây)
                            waveModPhase += 2.0 * 3.1415926535 * 0.12 / SAMPLE_RATE;
                            if (waveModPhase > 6.2831853) waveModPhase -= 6.2831853;
                            float swell = 0.35f + 0.65f * (0.5f + 0.5f * sinf((float)waveModPhase));
                            float alpha = 0.96f - 0.08f * swell;
                            lpL = lpL * alpha + whiteL * (1.0f - alpha);
                            lpR = lpR * alpha + whiteR * (1.0f - alpha);
                            outL = lpL * swell * 1.5f;
                            outR = lpR * swell * 1.5f;
                        } else if (curMode == AmbientSoundType::DeepFocus) {
                            // Brown noise nền êm + 110Hz/116Hz (6Hz Theta-Alpha harmonic drone siêu nhẹ)
                            lpL = lpL * 0.97f + whiteL * 0.03f;
                            lpR = lpR * 0.97f + whiteR * 0.03f;
                            phase1 += 2.0 * 3.1415926535 * 110.0 / SAMPLE_RATE;
                            phase2 += 2.0 * 3.1415926535 * 116.0 / SAMPLE_RATE;
                            if (phase1 > 6.2831853) phase1 -= 6.2831853;
                            if (phase2 > 6.2831853) phase2 -= 6.2831853;
                            float toneL = 0.08f * sinf((float)phase1);
                            float toneR = 0.08f * sinf((float)phase2);
                            outL = lpL * 1.6f + toneL;
                            outR = lpR * 1.6f + toneR;
                        }

                        outL = (std::max)(-0.95f, (std::min)(0.95f, outL * vol));
                        outR = (std::max)(-0.95f, (std::min)(0.95f, outR * vol));

                        buffers[b][f * 2]     = (int16_t)(outL * 32767.0f);
                        buffers[b][f * 2 + 1] = (int16_t)(outR * 32767.0f);
                    }

                    waveOutWrite(hWaveOut, &headers[b], sizeof(WAVEHDR));
                    queuedAny = true;
                }
            }
            if (!queuedAny) {
                WaitForSingleObject(hEvent, 50);
            }
        }

        waveOutReset(hWaveOut);
        for (int i = 0; i < NUM_BUFS; ++i) {
            waveOutUnprepareHeader(hWaveOut, &headers[i], sizeof(WAVEHDR));
        }
        waveOutClose(hWaveOut);
        m_hWaveOut = NULL;
        if (hEvent) CloseHandle(hEvent);
    }

    std::atomic<AmbientSoundType> m_mode{ AmbientSoundType::None };
    std::atomic<float> m_volume{ 0.35f };
    std::atomic<bool> m_running{ false };
    HWAVEOUT m_hWaveOut = NULL;
    std::thread m_thread;
};
