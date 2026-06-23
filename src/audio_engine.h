#pragma once

#include "master_bus.h"
#include "source_synth.h"
#include "spatial_audio.h"
#include "wav_source.h"

#include <array>
#include <mutex>
#include <string>

struct ma_device;

class AudioEngine {
public:
    AudioEngine();
    ~AudioEngine();

    AudioEngine(const AudioEngine&) = delete;
    AudioEngine& operator=(const AudioEngine&) = delete;

    bool start();
    void stop();

    void setListener(const SpatialListener& listener);
    void setSource(int index, const SpatialSourceState& source);
    void snapSource(int index);
    bool loadWav(int index, const char* path, std::string* errorOut = nullptr);
    bool isWavLoaded(int index) const;

    StereoGains getDisplayGains(int sourceIndex) const;

    float sampleRate() const { return sampleRate_; }
    bool isRunning() const { return running_; }

private:
    static void dataCallback(struct ma_device* device, void* output, const void* input, unsigned int frameCount);

    void render(float* output, unsigned int frameCount);

    SpatialAudioProcessor processor_{};
    std::mutex mutex_;
    SpatialListener listener_{};
    std::array<SpatialSourceState, 2> sources_{};

    void* device_ = nullptr;
    float sampleRate_ = 48000.f;
    bool running_ = false;

    MasterBus masterBus_{};
    std::array<SoftTone, 2> synths_{};
    std::array<WavSource, 2> wavs_{};
};
