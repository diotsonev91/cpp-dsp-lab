#include <iostream>
#include <vector>
#include <cstdint>
#include <string>

#include "../common/WavFile.h"
#include "Delay.h"

int main(int argc, char* argv[]) {
    if (argc != 6) {
        std::cerr << "Usage:\n";
        std::cerr << "./delay input.wav output.wav delaySeconds feedback mix\n";
        std::cerr << "Example:\n";
        std::cerr << "./delay clap.wav output.wav 0.35 0.45 0.5\n";
        return 1;
    }

    const char* inputPath = argv[1];
    const char* outputPath = argv[2];

    float delaySeconds = std::stof(argv[3]);
    float feedback = std::stof(argv[4]);
    float mix = std::stof(argv[5]);

    if (delaySeconds <= 0.0f) {
        std::cerr << "Delay seconds must be positive.\n";
        return 1;
    }

    if (feedback < 0.0f || feedback >= 1.0f) {
        std::cerr << "Feedback must be >= 0 and < 1.\n";
        return 1;
    }

    if (mix < 0.0f || mix > 1.0f) {
        std::cerr << "Mix must be between 0 and 1.\n";
        return 1;
    }

    WavInfo info;
    std::vector<int16_t> inputSamples;
    std::vector<int16_t> outputSamples;

    if (!WavFile::read(inputPath, info, inputSamples)) {
        return 1;
    }

    Delay::process(
        inputSamples,
        outputSamples,
        info.sampleRate,
        info.numChannels,
        delaySeconds,
        feedback,
        mix
    );

    if (!WavFile::write(outputPath, info, outputSamples)) {
        return 1;
    }

    std::cout << "Delay seconds : " << delaySeconds << "\n";
    std::cout << "Feedback      : " << feedback << "\n";
    std::cout << "Mix           : " << mix << "\n";
    std::cout << "Sample rate   : " << info.sampleRate << "\n";
    std::cout << "Channels      : " << info.numChannels << "\n";
    std::cout << "Done. Created " << outputPath << "\n";

    return 0;
}
