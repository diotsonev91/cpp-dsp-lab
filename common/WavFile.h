#pragma once

#include <vector>
#include <cstdint>

struct WavInfo {
    uint16_t audioFormat = 0;
    uint16_t numChannels = 0;
    uint32_t sampleRate = 0;
    uint32_t byteRate = 0;
    uint16_t blockAlign = 0;
    uint16_t bitsPerSample = 0;
    uint32_t dataSize = 0;
};

class WavFile {
public:
    static bool read(
        const char* path,
        WavInfo& info,
        std::vector<int16_t>& samples
    );

    static bool write(
        const char* path,
        const WavInfo& info,
        const std::vector<int16_t>& samples
    );
};