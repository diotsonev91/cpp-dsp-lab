#pragma once
#include <vector>
#include <algorithm>

class DelayLine {
public:
    explicit DelayLine(size_t size)
        : buffer(size, 0.0f), writeIndex(0) {}

    float read(size_t delaySamples) const {
        size_t size = buffer.size();

        size_t readIndex = (writeIndex + size - delaySamples) % size;
        return buffer[readIndex];
    }

    void write(float sample) {
        buffer[writeIndex] = sample;
        writeIndex = (writeIndex + 1) % buffer.size();
    }

    void clear() {
        std::fill(buffer.begin(), buffer.end(), 0.0f);
        writeIndex = 0;
    }

private:
    std::vector<float> buffer;
    size_t writeIndex;
};