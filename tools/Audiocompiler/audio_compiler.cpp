#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <vector>
#include <iostream>

#define MINIMP3_IMPLEMENTATION
#include "minimp3.h"

// ------------------------------------------------------------
// WAV writer (16-bit PCM, mono)
// ------------------------------------------------------------
void WriteWav(const char* filename, const std::vector<int16_t>& samples, int sampleRate)
{
    FILE* f = fopen(filename, "wb");
    if (!f) {
        std::cerr << "Failed to write " << filename << "\n";
        return;
    }

    uint32_t dataSize = (uint32_t)(samples.size() * sizeof(int16_t));
    uint32_t fileSize = 36 + dataSize;

    fwrite("RIFF", 1, 4, f);
    fwrite(&fileSize, 4, 1, f);
    fwrite("WAVE", 1, 4, f);

    fwrite("fmt ", 1, 4, f);
    uint32_t fmtSize = 16;
    fwrite(&fmtSize, 4, 1, f);

    uint16_t audioFormat = 1;     // PCM
    uint16_t channels = 1;        // Mono
    uint16_t bitsPerSample = 16;
    uint32_t byteRate = sampleRate * channels * bitsPerSample / 8;
    uint16_t blockAlign = channels * bitsPerSample / 8;

    fwrite(&audioFormat, 2, 1, f);
    fwrite(&channels, 2, 1, f);
    fwrite(&sampleRate, 4, 1, f);
    fwrite(&byteRate, 4, 1, f);
    fwrite(&blockAlign, 2, 1, f);
    fwrite(&bitsPerSample, 2, 1, f);

    fwrite("data", 1, 4, f);
    fwrite(&dataSize, 4, 1, f);
    fwrite(samples.data(), sizeof(int16_t), samples.size(), f);

    fclose(f);
}

// ------------------------------------------------------------
// Resampler (Linear Interpolation)
// ------------------------------------------------------------
std::vector<int16_t> ResampleTo44100(const std::vector<int16_t>& input, int inputRate)
{
    if (inputRate == 44100 || input.empty())
        return input;

    double ratio = 44100.0 / (double)inputRate;
    size_t outCount = (size_t)(input.size() * ratio);
    std::vector<int16_t> output;
    output.reserve(outCount);

    for (size_t i = 0; i < outCount; ++i)
    {
        double srcPos = i / ratio;
        size_t idx = (size_t)srcPos;
        double frac = srcPos - (double)idx;

        if (idx + 1 < input.size())
        {
            int16_t s0 = input[idx];
            int16_t s1 = input[idx + 1];
            output.push_back((int16_t)((1.0 - frac) * s0 + frac * s1));
        }
        else
        {
            output.push_back(input[idx]);
        }
    }

    return output;
}

int main(int argc, char** argv)
{
    if (argc != 2) {
        std::cout << "Usage: audio_compiler <input.mp3>\n";
        return 1;
    }

    const char* inputFile = argv[1];
    const char* outputFile = "data/music.wav";

    FILE* f = fopen(inputFile, "rb");
    if (!f) {
        std::cerr << "Failed to open " << inputFile << "\n";
        return 1;
    }

    fseek(f, 0, SEEK_END);
    size_t size = ftell(f);
    fseek(f, 0, SEEK_SET);

    std::vector<uint8_t> mp3Data(size);
    if (fread(mp3Data.data(), 1, size, f) != size) {
        fclose(f);
        return 1;
    }
    fclose(f);

    mp3dec_t mp3d;
    mp3dec_init(&mp3d);

    std::vector<int16_t> pcmOut;
    mp3dec_frame_info_t info{};
    int sampleRate = 0;

    size_t offset = 0;
    while (offset < mp3Data.size())
    {
        int16_t pcm[MINIMP3_MAX_SAMPLES_PER_FRAME];
        // mp3dec_decode_frame returns the number of samples per channel
        int samples_per_channel = mp3dec_decode_frame(
            &mp3d,
            mp3Data.data() + offset,
            (int)(mp3Data.size() - offset),
            pcm,
            &info
        );

        // Move offset even if samples == 0 to skip headers/junk
        offset += info.frame_bytes;

        if (samples_per_channel > 0)
        {
            if (sampleRate == 0) sampleRate = info.hz;

            if (info.channels == 1)
            {
                pcmOut.insert(pcmOut.end(), pcm, pcm + samples_per_channel);
            }
            else if (info.channels == 2)
            {
                for (int i = 0; i < samples_per_channel; i++)
                {
                    // Mix stereo to mono
                    int32_t mixed = (pcm[i * 2] + pcm[i * 2 + 1]) / 2;
                    pcmOut.push_back((int16_t)mixed);
                }
            }
        }

        if (info.frame_bytes == 0) break;
    }

    if (pcmOut.empty()) {
        std::cerr << "MP3 decode failed or file is empty\n";
        return 1;
    }

    // Resample if the source wasn't 44.1kHz
    std::vector<int16_t> finalPcm = ResampleTo44100(pcmOut, sampleRate);

    WriteWav(outputFile, finalPcm, 44100);

    std::cout << "Done!\n";
    std::cout << "  Source Rate: " << sampleRate << " Hz\n";
    std::cout << "  Output Rate: 44100 Hz (Mono)\n";

    return 0;
}