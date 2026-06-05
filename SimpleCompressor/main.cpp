#include <iostream>
#include <vector>
#include <cmath>
#include <algorithm>

#include "../common/WavFile.h"

static float dbToLinear(float db) {
    return std::pow(10.0f, db / 20.0f);
}

static float linearToDb(float x) {
    x = std::max(x, 0.000001f);
    return 20.0f * std::log10(x);
}

float calculateRmsDb(const std::vector<int16_t>& samples) {
    if (samples.empty()) {
        return -120.0f;
    }

    double sumSquares = 0.0;

    for (int16_t sample : samples) {
        float x = sample / 32768.0f;
        sumSquares += x * x;
    }

    double meanSquare = sumSquares / samples.size();
    float rms = std::sqrt(meanSquare);

    return linearToDb(rms);
}

void applyGain(std::vector<int16_t>& samples, float gainDb) {
    float gain = dbToLinear(gainDb);

    for (int16_t& sample : samples) {
        float x = sample / 32768.0f;
        float y = x * gain;

        y = std::clamp(y, -1.0f, 1.0f);
        sample = static_cast<int16_t>(y * 32767.0f);
    }
}

void applyCompressor(
    std::vector<int16_t>& samples,
    int numChannels,
    int sampleRate,
    float thresholdDb,
    float ratio,
    float attackMs,
    float releaseMs,
    float makeupGainDb
) {
    float attackCoeff = std::exp(-1.0f / (0.001f * attackMs * sampleRate));
    float releaseCoeff = std::exp(-1.0f / (0.001f * releaseMs * sampleRate));

    float makeupGain = dbToLinear(makeupGainDb);

    float envelope = 0.0f;

    for (size_t i = 0; i + numChannels <= samples.size(); i += numChannels) {
        float maxAbs = 0.0f;

        for (int ch = 0; ch < numChannels; ++ch) {
            float x = samples[i + ch] / 32768.0f;
            maxAbs = std::max(maxAbs, std::fabs(x));
        }
        if (maxAbs > envelope) {
            envelope = attackCoeff * envelope + (1.0f - attackCoeff) * maxAbs;
        } else {
            envelope = releaseCoeff * envelope + (1.0f - releaseCoeff) * maxAbs;
        }

        float inputDb = linearToDb(envelope);
        float gainReductionDb = 0.0f;

        if (inputDb > thresholdDb) {
            float overDb = inputDb - thresholdDb;
            float compressedOverDb = overDb / ratio;
            gainReductionDb = compressedOverDb - overDb;
        }

        float gain = dbToLinear(gainReductionDb) * makeupGain;

        for (int ch = 0; ch < numChannels; ++ch) {
            float x = samples[i + ch] / 32768.0f;
            float y = x * gain;

            y = std::clamp(y, -1.0f, 1.0f);
            samples[i + ch] = static_cast<int16_t>(y * 32767.0f);
        }
    }
}

int main(int argc, char* argv[]) {
    if (argc != 8) {
        std::cout << "./compressor input.wav output.wav thresholdDb ratio attackMs releaseMs makeupGainDb\n";
        std::cout << "Use negative makeupGainDb for auto makeup, e.g. -1\n\n";
        std::cout << "Example:\n";
        std::cout << "./compressor vocal.wav out.wav -18 4 10 120 3\n";
        return 1;
    }

    std::string inputPath = argv[1];
    std::string outputPath = argv[2];

    float thresholdDb = std::stof(argv[3]);
    float ratio = std::stof(argv[4]);
    float attackMs = std::stof(argv[5]);
    float releaseMs = std::stof(argv[6]);
    float makeupGainDb = std::stof(argv[7]);

    if (ratio <= 1.0f) {
    std::cerr << "Ratio must be greater than 1.0\n";
    return 1;
    }

    if (attackMs <= 0.0f || releaseMs <= 0.0f) {
        std::cerr << "Attack and release must be greater than 0.\n";
        return 1;
    }

    WavInfo info;
    std::vector<int16_t> samples;

    if (!WavFile::read(inputPath.c_str(), info, samples)) {
        return 1;
    }

    if (info.numChannels <= 0 || info.sampleRate <= 0) {
        std::cerr << "Invalid WAV info.\n";
        return 1;
    }

    std::cout << "Sample rate: " << info.sampleRate << "\n";
    std::cout << "Channels: " << info.numChannels << "\n";
    std::cout << "Threshold: " << thresholdDb << " dB\n";
    std::cout << "Ratio: " << ratio << ":1\n";
    std::cout << "Attack: " << attackMs << " ms\n";
    std::cout << "Release: " << releaseMs << " ms\n";

    bool useAutoMakeup = (makeupGainDb < 0.0f);

    if(useAutoMakeup){
        std::cout << "Makeup gain: " << " auto"<< " dB\n";

        float rmsBeforeDb = calculateRmsDb(samples);

        applyCompressor(
        samples,
        info.numChannels,
        info.sampleRate,
        thresholdDb,
        ratio,
        attackMs,
        releaseMs,
        0.0f);

        float rmsAfterDb = calculateRmsDb(samples);
        float autoMakeupDb = rmsBeforeDb - rmsAfterDb;

        applyGain(samples, autoMakeupDb);

        std::cout << "RMS before: " << rmsBeforeDb << " dB\n";
        std::cout << "RMS after compression: " << rmsAfterDb << " dB\n";
        std::cout << "Auto makeup gain: " << autoMakeupDb << " dB\n";
    }else{
        std::cout << "Makeup gain: " << makeupGainDb << " dB\n";
         applyCompressor(
        samples,
        info.numChannels,
        info.sampleRate,
        thresholdDb,
        ratio,
        attackMs,
        releaseMs,
        makeupGainDb
    );
    }
    
    if (!WavFile::write(
            outputPath.c_str(),
            info,
            samples))
    {
        std::cerr << "Failed to write WAV file.\n";
        return 1;
    }

    std::cout << "Done. Created " << outputPath << "\n";
    return 0;
}