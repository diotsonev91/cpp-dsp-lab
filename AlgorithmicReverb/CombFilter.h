#pragma once
#include "DelayLine.h"

class CombFilter {
public:
    CombFilter(size_t maxDelaySamples, size_t delaySamples, float feedback)
        : delayLine(maxDelaySamples),
          delaySamples(delaySamples),
          feedback(feedback) {}

    float process(float input) {
        float delayed = delayLine.read(delaySamples);

        float output = delayed;

        delayLine.write(input + delayed * feedback);

        return output;
    }

    void setFeedback(float value) {
        feedback = value;
    }

    void clear() {
        delayLine.clear();
    }

private:
    DelayLine delayLine;
    size_t delaySamples;
    float feedback;
};