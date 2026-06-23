#include "audio_engine.h"

#include "spatial_defaults.h"

#define MINIAUDIO_IMPLEMENTATION
#include "miniaudio.h"

AudioEngine::AudioEngine() {
    sources_[0] = spatial_defaults::makeSourceA();
    sources_[1] = spatial_defaults::makeSourceB();
    listener_ = SpatialListener{};
    processor_.setListener(listener_);
    processor_.setSource(0, sources_[0]);
    processor_.setSource(1, sources_[1]);
    synths_[0].setVoice(0);
    synths_[1].setVoice(1);
}

AudioEngine::~AudioEngine() {
    stop();
}

bool AudioEngine::start() {
    if (running_) return true;

    auto* device = new ma_device;
    ma_device_config config = ma_device_config_init(ma_device_type_playback);
    config.playback.format = ma_format_f32;
    config.playback.channels = 2;
    config.sampleRate = 48000;
    config.dataCallback = dataCallback;
    config.pUserData = this;

    if (ma_device_init(nullptr, &config, device) != MA_SUCCESS) {
        delete device;
        return false;
    }

    if (ma_device_start(device) != MA_SUCCESS) {
        ma_device_uninit(device);
        delete device;
        return false;
    }

    device_ = device;
    sampleRate_ = static_cast<float>(config.sampleRate);
    processor_.setSampleRate(sampleRate_);
    masterBus_.setSampleRate(sampleRate_);
    synths_[0].setVoice(0);
    synths_[1].setVoice(1);
    for (auto& s : synths_) s.setSampleRate(sampleRate_);
    processor_.snapSource(0);
    processor_.snapSource(1);
    running_ = true;
    return true;
}

void AudioEngine::stop() {
    if (!running_ || !device_) return;

    auto* device = static_cast<ma_device*>(device_);
    ma_device_stop(device);
    ma_device_uninit(device);
    delete device;
    device_ = nullptr;
    running_ = false;
}

void AudioEngine::setListener(const SpatialListener& listener) {
    std::lock_guard<std::mutex> lock(mutex_);
    listener_ = listener;
    processor_.setListener(listener_);
}

void AudioEngine::setSource(int index, const SpatialSourceState& source) {
    if (index < 0 || index > 1) return;
    std::lock_guard<std::mutex> lock(mutex_);
    sources_[index] = source;
    processor_.setSource(index, source);
}

void AudioEngine::snapSource(int index) {
    if (index < 0 || index > 1) return;
    std::lock_guard<std::mutex> lock(mutex_);
    processor_.snapSource(index);
}

bool AudioEngine::loadWav(int index, const char* path, std::string* errorOut) {
    if (index < 0 || index > 1) return false;
    std::lock_guard<std::mutex> lock(mutex_);
    const float rate = sampleRate_ > 0.f ? sampleRate_ : 48000.f;
    if (!wavs_[index].load(path, rate, errorOut)) return false;

    std::snprintf(sources_[index].wavPath, sizeof(sources_[index].wavPath), "%s", path);
    sources_[index].useWav = true;
    processor_.setSource(index, sources_[index]);
    return true;
}

bool AudioEngine::isWavLoaded(int index) const {
    if (index < 0 || index > 1) return false;
    return wavs_[index].isLoaded();
}

StereoGains AudioEngine::getDisplayGains(int sourceIndex) const {
    return processor_.computeGains(sourceIndex);
}

void AudioEngine::dataCallback(ma_device* device, void* output, const void* /*input*/, unsigned int frameCount) {
    static_cast<AudioEngine*>(device->pUserData)->render(static_cast<float*>(output), frameCount);
}

void AudioEngine::render(float* output, unsigned int frameCount) {
    std::lock_guard<std::mutex> lock(mutex_);

    for (unsigned int i = 0; i < frameCount; ++i) {
        float left = 0.f;
        float right = 0.f;

        for (int s = 0; s < 2; ++s) {
            if (!sources_[s].enabled) continue;

            float mono = 0.f;
            if (sources_[s].useWav && wavs_[s].isLoaded()) {
                mono = wavs_[s].render();
            } else {
                mono = synths_[s].render(sources_[s].frequency, sampleRate_);
            }

            float sl = 0.f;
            float sr = 0.f;
            processor_.processSource(s, mono, sampleRate_, &sl, &sr);
            left += sl;
            right += sr;
        }

        masterBus_.process(left, right);

        output[i * 2 + 0] = left;
        output[i * 2 + 1] = right;
    }
}
