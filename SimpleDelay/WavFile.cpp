#include "WavFile.h"

#include <iostream>
#include <fstream>
#include <cstring>

struct ChunkHeader {
    char id[4];
    uint32_t size;
};

static void writeSimpleWavHeader(
    std::ofstream& out,
    const WavInfo& info,
    uint32_t dataSize
) {
    uint32_t chunkSize = 36 + dataSize;
    uint32_t subchunk1Size = 16;
    uint16_t audioFormat = 1;

    uint32_t byteRate =
        info.sampleRate * info.numChannels * info.bitsPerSample / 8;

    uint16_t blockAlign =
        info.numChannels * info.bitsPerSample / 8;

    out.write("RIFF", 4);
    out.write(reinterpret_cast<char*>(&chunkSize), 4);
    out.write("WAVE", 4);

    out.write("fmt ", 4);
    out.write(reinterpret_cast<char*>(&subchunk1Size), 4);
    out.write(reinterpret_cast<char*>(&audioFormat), 2);
    out.write(reinterpret_cast<const char*>(&info.numChannels), 2);
    out.write(reinterpret_cast<const char*>(&info.sampleRate), 4);
    out.write(reinterpret_cast<char*>(&byteRate), 4);
    out.write(reinterpret_cast<char*>(&blockAlign), 2);
    out.write(reinterpret_cast<const char*>(&info.bitsPerSample), 2);

    out.write("data", 4);
    out.write(reinterpret_cast<char*>(&dataSize), 4);
}

bool WavFile::read(
    const char* path,
    WavInfo& info,
    std::vector<int16_t>& samples
) {
    std::ifstream in(path, std::ios::binary);

    if (!in) {
        std::cerr << "Cannot open input file.\n";
        return false;
    }

    char riff[4];
    uint32_t riffSize;
    char wave[4];

    in.read(riff, 4);
    in.read(reinterpret_cast<char*>(&riffSize), 4);
    in.read(wave, 4);

    if (std::strncmp(riff, "RIFF", 4) != 0 ||
        std::strncmp(wave, "WAVE", 4) != 0) {
        std::cerr << "Unsupported WAV format: not RIFF/WAVE.\n";
        return false;
    }

    bool foundFmt = false;
    bool foundData = false;

    while (in) {
        ChunkHeader chunk;
        in.read(reinterpret_cast<char*>(&chunk), sizeof(ChunkHeader));

        if (!in) {
            break;
        }

        if (std::strncmp(chunk.id, "fmt ", 4) == 0) {
            in.read(reinterpret_cast<char*>(&info.audioFormat), 2);
            in.read(reinterpret_cast<char*>(&info.numChannels), 2);
            in.read(reinterpret_cast<char*>(&info.sampleRate), 4);
            in.read(reinterpret_cast<char*>(&info.byteRate), 4);
            in.read(reinterpret_cast<char*>(&info.blockAlign), 2);
            in.read(reinterpret_cast<char*>(&info.bitsPerSample), 2);

            if (chunk.size > 16) {
                in.seekg(chunk.size - 16, std::ios::cur);
            }

            foundFmt = true;
        }
        else if (std::strncmp(chunk.id, "data", 4) == 0) {
            info.dataSize = chunk.size;

            int totalSamples =
                info.dataSize / sizeof(int16_t);

            samples.resize(totalSamples);

            in.read(
                reinterpret_cast<char*>(samples.data()),
                info.dataSize
            );

            foundData = true;
            break;
        }
        else {
            in.seekg(chunk.size, std::ios::cur);
        }

        if (chunk.size % 2 == 1) {
            in.seekg(1, std::ios::cur);
        }
    }

    if (!foundFmt) {
        std::cerr << "Could not find fmt chunk.\n";
        return false;
    }

    if (!foundData) {
        std::cerr << "Could not find data chunk.\n";
        return false;
    }

    if (info.audioFormat != 1 || info.bitsPerSample != 16) {
        std::cerr << "Only 16-bit PCM WAV files are supported.\n";
        return false;
    }

    return true;
}

bool WavFile::write(
    const char* path,
    const WavInfo& info,
    const std::vector<int16_t>& samples
) {
    std::ofstream out(path, std::ios::binary);

    if (!out) {
        std::cerr << "Cannot open output file.\n";
        return false;
    }

    uint32_t dataSize =
        samples.size() * sizeof(int16_t);

    writeSimpleWavHeader(out, info, dataSize);

    out.write(
        reinterpret_cast<const char*>(samples.data()),
        dataSize
    );

    return true;
}