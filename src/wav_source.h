#pragma once

#include <cstddef>
#include <string>

struct ma_decoder;

class WavSource {
public:
    WavSource();
    ~WavSource();

    WavSource(const WavSource&) = delete;
    WavSource& operator=(const WavSource&) = delete;

    bool load(const char* path, float outputSampleRate, std::string* errorOut = nullptr);
    void unload();

    bool isLoaded() const { return loaded_; }
    const char* path() const { return path_.c_str(); }

    float render();

private:
    ma_decoder* decoder_ = nullptr;
    bool loaded_ = false;
    std::string path_;
};
