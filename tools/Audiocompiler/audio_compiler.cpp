// audio_compiler.cpp
// Build: g++ audio_compiler.cpp -o audio_compiler
// Usage: ./audio_compiler input.mp3 output.wav

#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <vector>
#include <cstring>
#include <iostream>

// ====================== MINIMP3 ======================
#define MINIMP3_IMPLEMENTATION
#define MINIMP3_ONLY_MP3
#include "minimp3.h"
// ====================================================


// -------- WAV writer helpers --------
static void WriteWavHeader(
    FILE* f,
    int sampleRate,
    int channels,
    int bitsPerSample,
    int dataSize
)
{
    int byteRate   = sampleRate * channels * bitsPerSample / 8;
    int blockAlign = channels * bitsPerSample / 8;

    fwrite("RIFF", 1, 4, f);
    int chunkSize = 36 + dataSize;
    fwrite(&chunkSize, 4, 1, f);
    fwrite("WAVE", 1, 4, f);

    // fmt chunk
    fwrite("fmt ", 1, 4, f);
    int subchunk1Size = 16;
    fwrite(&subchunk1Size, 4, 1, f);
    short audioFormat = 1; // PCM
    fwrite(&audioFormat, 2, 1, f);
    short ch = channels;
    fwrite(&ch, 2, 1, f);
    fwrite(&sampleRate, 4, 1, f);
    fwrite(&byteRate, 4, 1, f);
    short align = blockAlign;
    fwrite(&align, 2, 1, f);
    short bps = bitsPerSample;
    fwrite(&bps, 2, 1, f);

    // data chunk
    fwrite("data", 1, 4, f);
    fwrite(&dataSize, 4, 1, f);
}


int main(int argc, char** argv)
{
    if (argc < 3)
    {
        printf("Usage: audio_compiler input.mp3 output.wav\n");
        return 1;
    }

    const char* inputMp3  = argv[1];
    const char* outputWav = argv[2];

    // ---- Load MP3 file into memory ----
    FILE* f = fopen(inputMp3, "rb");
    if (!f)
    {
        printf("Failed to open %s\n", inputMp3);
        return 1;
    }

    fseek(f, 0, SEEK_END);
    size_t mp3Size = ftell(f);
    fseek(f, 0, SEEK_SET);

    std::vector<uint8_t> mp3Data(mp3Size);
    fread(mp3Data.data(), 1, mp3Size, f);
    fclose(f);

    // ---- Decode MP3 ----
    mp3dec_t mp3d;
    mp3dec_init(&mp3d);

    std::vector<float> monoSamples;
    int pos = 0;

    while (pos < (int)mp3Size)
    {
        mp3dec_frame_info_t info;
        short pcm[MINIMP3_MAX_SAMPLES_PER_FRAME];

        int samples = mp3dec_decode_frame(
            &mp3d,
            mp3Data.data() + pos,
            mp3Size - pos,
            pcm,
            &info
        );

        if (info.frame_bytes == 0)
            break;

        pos += info.frame_bytes;

        // Convert to MONO float [-1,1]
        for (int i = 0; i < samples; i++)
        {
            if (info.channels == 1)
            {
                monoSamples.push_back(pcm[i] / 32768.0f);
            }
            else
            {
                int l = pcm[i * 2 + 0];
                int r = pcm[i * 2 + 1];
                float mono = (l + r) * 0.5f / 32768.0f;
                monoSamples.push_back(mono);
            }
        }
    }

    if (monoSamples.empty())
    {
        printf("Failed to decode MP3\n");
        return 1;
    }

    printf("Decoded %zu samples\n", monoSamples.size());

    // ---- Convert float → int16 ----
    std::vector<int16_t> pcm16(monoSamples.size());

    for (size_t i = 0; i < monoSamples.size(); i++)
    {
        float s = monoSamples[i];
        if (s > 1.0f) s = 1.0f;
        if (s < -1.0f) s = -1.0f;
        pcm16[i] = (int16_t)(s * 32767);
    }

    // ---- Write WAV ----
    FILE* out = fopen(outputWav, "wb");
    if (!out)
    {
        printf("Failed to write %s\n", outputWav);
        return 1;
    }

    const int SAMPLE_RATE = 44100;
    const int CHANNELS    = 1;
    const int BITS        = 16;

    int dataSize = pcm16.size() * sizeof(int16_t);

    WriteWavHeader(out, SAMPLE_RATE, CHANNELS, BITS, dataSize);
    fwrite(pcm16.data(), sizeof(int16_t), pcm16.size(), out);
    fclose(out);

    printf("Wrote WAV: %s (mono, 16-bit, 44100 Hz)\n", outputWav);

    return 0;
}
