#include "wav_source.h"

#include "miniaudio.h"

#include <cstring>

WavSource::WavSource() = default;

WavSource::~WavSource() {
    unload();
}

bool WavSource::load(const char* path, float outputSampleRate, std::string* errorOut) {
    unload();
    if (!path || path[0] == '\0') {
        if (errorOut) *errorOut = "Empty path";
        return false;
    }

    auto* decoder = new ma_decoder;
    std::memset(decoder, 0, sizeof(ma_decoder));

    ma_decoder_config config = ma_decoder_config_init(ma_format_f32, 0, 0);
    if (outputSampleRate > 0.f) {
        config.sampleRate = static_cast<ma_uint32>(outputSampleRate);
    }

    const ma_result result = ma_decoder_init_file(path, &config, decoder);
    if (result != MA_SUCCESS) {
        delete decoder;
        if (errorOut) {
            if (result == MA_DOES_NOT_EXIST) {
                *errorOut = "File not found";
            } else if (result == MA_INVALID_FILE) {
                *errorOut = "Not a supported audio file";
            } else {
                *errorOut = "Could not open audio file";
            }
        }
        return false;
    }

    decoder_ = decoder;
    path_ = path;
    loaded_ = true;
    return true;
}

void WavSource::unload() {
    if (decoder_) {
        ma_decoder_uninit(decoder_);
        delete decoder_;
        decoder_ = nullptr;
    }
    loaded_ = false;
    path_.clear();
}

float WavSource::render() {
    if (!loaded_ || !decoder_) return 0.f;

    float frame[8]{};
    ma_uint64 framesRead = 0;
    if (ma_decoder_read_pcm_frames(decoder_, frame, 1, &framesRead) != MA_SUCCESS || framesRead == 0) {
        if (ma_decoder_seek_to_pcm_frame(decoder_, 0) != MA_SUCCESS) return 0.f;
        framesRead = 0;
        if (ma_decoder_read_pcm_frames(decoder_, frame, 1, &framesRead) != MA_SUCCESS || framesRead == 0) {
            return 0.f;
        }
    }

    const ma_uint32 channels = decoder_->outputChannels;
    float sample = frame[0];
    if (channels > 1) {
        sample = 0.f;
        for (ma_uint32 c = 0; c < channels && c < 8; ++c) {
            sample += frame[c];
        }
        sample /= static_cast<float>(channels);
    }
    return sample;
}
