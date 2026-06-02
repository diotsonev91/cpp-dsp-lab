#pragma once

#include <vector>
#include <cstdint>

class Delay {
public:
    static void process(
        const std::vector<int16_t>& inputSamples,
        std::vector<int16_t>& outputSamples,
        int sampleRate,
        int channels,
        float delaySeconds,
        float feedback,
        float mix
    );
};