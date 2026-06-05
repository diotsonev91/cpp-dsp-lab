#include <iostream>
#include <vector>
#include <cstdint>
#include <algorithm>
#include <cmath>

#include "../common/WavFile.h"
#include "CombFilter.h"

static float int16ToFloat(int16_t sample) {
    return sample / 32768.0f;
}

static int16_t floatToInt16(float sample) {
    sample = std::clamp(sample, -1.0f, 1.0f);
    return static_cast<int16_t>(sample * 32767.0f);
}

int main(int argc, char* argv[]) {
    if (argc < 3) {
        std::cout << "Usage: ./reverb input.wav output.wav\n";
        return 1;
    }

    const char* inputPath = argv[1];
    const char* outputPath = argv[2];

    WavInfo info;
    std::vector<int16_t> inputSamples;

    if (!WavFile::read(inputPath, info, inputSamples)) {
        std::cerr << "Failed to read WAV file\n";
        return 1;
    }

    if (info.bitsPerSample != 16) {
        std::cerr << "Only 16-bit WAV files are supported\n";
        return 1;
    }

    const uint32_t sampleRate = info.sampleRate;
    const uint16_t channels = info.numChannels;

    std::cout << "Sample rate: " << sampleRate << "\n";
    std::cout << "Channels: " << channels << "\n";

    const float dry = 0.70f;
    const float wet = 0.30f;
    const float feedback = 0.70f;

    const float delaySeconds = 0.045f;
    const size_t delaySamples =
        static_cast<size_t>(delaySeconds * sampleRate);

    std::vector<CombFilter> comb1;
    std::vector<CombFilter> comb2;
    std::vector<CombFilter> comb3;
    std::vector<CombFilter> comb4;

    for (uint16_t ch = 0; ch < channels; ++ch) {
        comb1.emplace_back(sampleRate * 2,
                        static_cast<size_t>(0.0297f * sampleRate),
                        0.805f);

        comb2.emplace_back(sampleRate * 2,
                        static_cast<size_t>(0.0371f * sampleRate),
                        0.827f);

        comb3.emplace_back(sampleRate * 2,
                        static_cast<size_t>(0.0411f * sampleRate),
                        0.783f);

        comb4.emplace_back(sampleRate * 2,
                        static_cast<size_t>(0.0437f * sampleRate),
                        0.764f);
    }

    std::vector<int16_t> outputSamples(inputSamples.size());

    for (size_t i = 0; i < inputSamples.size(); i += channels) {
        for (uint16_t ch = 0; ch < channels; ++ch) {
            size_t index = i + ch;

            float input = int16ToFloat(inputSamples[index]);

            float r1 = comb1[ch].process(input);
            float r2 = comb2[ch].process(input);
            float r3 = comb3[ch].process(input);
            float r4 = comb4[ch].process(input);

            float reverb = (r1 + r2 + r3 + r4) * 0.25f;

            float mixed = dry * input + wet * reverb;

            outputSamples[index] = floatToInt16(mixed);
        }
    }

    if (!WavFile::write(outputPath, info, outputSamples)) {
        std::cerr << "Failed to write WAV file\n";
        return 1;
    }

    std::cout << "Done. Created " << outputPath << "\n";
    return 0;
}