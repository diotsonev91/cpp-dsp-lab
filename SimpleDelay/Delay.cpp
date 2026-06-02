#include "Delay.h"

#include <vector>
#include <algorithm>

static float int16ToFloat(int16_t sample) {
    return sample / 32768.0f;
}

static int16_t floatToInt16(float sample) {
    sample = std::clamp(sample, -1.0f, 1.0f);
    return static_cast<int16_t>(sample * 32767.0f);
}

void Delay::process(
    const std::vector<int16_t>& inputSamples,
    std::vector<int16_t>& outputSamples,
    int sampleRate,
    int channels,
    float delaySeconds,
    float feedback,
    float mix
) {
    int tailSamples =
    static_cast<int>(delaySeconds * sampleRate * 8) * channels;

    outputSamples.resize(inputSamples.size() + tailSamples, 0);

    int delaySamples =
        static_cast<int>(delaySeconds * sampleRate);

    int delayBufferSize =
        delaySamples * channels;

    std::vector<float> delayBuffer(
        delayBufferSize,
        0.0f
    );

    int writeIndex = 0;

    for (size_t i = 0; i < outputSamples.size(); ++i) {
        float x = 0.0f;

        if (i < inputSamples.size()) {
            x = int16ToFloat(inputSamples[i]);
        }

        float delayed = delayBuffer[writeIndex];

        float y = (1.0f - mix) * x + mix * delayed;

        delayBuffer[writeIndex] = x + delayed * feedback;

        outputSamples[i] = floatToInt16(y);

        writeIndex++;

        if (writeIndex >= delayBufferSize) {
            writeIndex = 0;
        }
    }
}