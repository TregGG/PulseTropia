#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <vector>
#include <string>
#include <iostream>

#define MINIMP3_IMPLEMENTATION
#include "minimp3.h"

// ------------------------------------------------------------
// WAV writer (16-bit PCM, mono)
// ------------------------------------------------------------
void WriteWav(
    const char* filename,
    const std::vector<int16_t>& samples,
    int sampleRate)
{
    FILE* f = fopen(filename, "wb");
    if (!f)
    {
        std::cerr << "Failed to write " << filename << "\n";
        return;
    }

    uint32_t dataSize = samples.size() * sizeof(int16_t);
    uint32_t fileSize = 36 + dataSize;

    // RIFF header
    fwrite("RIFF", 1, 4, f);
    fwrite(&fileSize, 4, 1, f);
    fwrite("WAVE", 1, 4, f);

    // fmt chunk
    fwrite("fmt ", 1, 4, f);
    uint32_t fmtSize = 16;
    fwrite(&fmtSize, 4, 1, f);

    uint16_t audioFormat = 1;   // PCM
    uint16_t channels = 1;      // mono
    uint32_t byteRate = sampleRate * channels * 2;
    uint16_t blockAlign = channels * 2;
    uint16_t bitsPerSample = 16;

    fwrite(&audioFormat, 2, 1, f);
    fwrite(&channels, 2, 1, f);
    fwrite(&sampleRate, 4, 1, f);
    fwrite(&byteRate, 4, 1, f);
    fwrite(&blockAlign, 2, 1, f);
    fwrite(&bitsPerSample, 2, 1, f);

    // data chunk
    fwrite("data", 1, 4, f);
    fwrite(&dataSize, 4, 1, f);
    fwrite(samples.data(), sizeof(int16_t), samples.size(), f);

    fclose(f);
}

// ------------------------------------------------------------
// Main
// ------------------------------------------------------------
int main(int argc, char** argv)
{
    if (argc != 2)
    {
        std::cout << "Usage: audio_compiler <input.mp3>\n";
        return 1;
    }

    const char* inputFile = argv[1];
    const char* outputFile = "data/music.wav";

    // Load MP3 file
    FILE* f = fopen(inputFile, "rb");
    if (!f)
    {
        std::cerr << "Failed to open " << inputFile << "\n";
        return 1;
    }

    fseek(f, 0, SEEK_END);
    size_t size = ftell(f);
    fseek(f, 0, SEEK_SET);

    std::vector<uint8_t> mp3Data(size);
    fread(mp3Data.data(), 1, size, f);
    fclose(f);

    mp3dec_t mp3d;
    mp3dec_init(&mp3d);

    std::vector<int16_t> pcmOut;
    mp3dec_frame_info_t info;

    size_t offset = 0;
    while (offset < mp3Data.size())
    {
        int16_t pcm[MINIMP3_MAX_SAMPLES_PER_FRAME];
        int samples = mp3dec_decode_frame(
            &mp3d,
            mp3Data.data() + offset,
            mp3Data.size() - offset,
            pcm,
            &info
        );

        if (info.frame_bytes == 0)
            break;

        offset += info.frame_bytes;

        // Convert to mono if needed
        if (samples > 0)
        {
            if (info.channels == 1)
            {
                pcmOut.insert(pcmOut.end(), pcm, pcm + samples);
            }
            else
            {
                // Stereo → Mono (average)
                for (int i = 0; i < samples; i += 2)
                {
                    int v = pcm[i] + pcm[i + 1];
                    pcmOut.push_back((int16_t)(v / 2));
                }
            }
        }
    }

    if (pcmOut.empty())
    {
        std::cerr << "Failed to decode MP3\n";
        return 1;
    }

    WriteWav(outputFile, pcmOut, info.hz);

    std::cout << "Compiled audio:\n";
    std::cout << "  Input : " << inputFile << "\n";
    std::cout << "  Output: " << outputFile << "\n";
    std::cout << "  Samples: " << pcmOut.size() << "\n";
    std::cout << "  Rate   : " << info.hz << " Hz\n";

    return 0;
}
