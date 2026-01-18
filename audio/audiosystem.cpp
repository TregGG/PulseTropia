////////////////////////////////////////////////////////////////////////////////
// Filename: audiosystemclass.cpp
////////////////////////////////////////////////////////////////////////////////
#include "audiosystem.h"
#include <cstdio>
#include <cstring>
#include <iostream>

AudioSystemClass::AudioSystemClass()
{
    m_PlayCursor = 0;
}

AudioSystemClass::~AudioSystemClass()
{
}

bool AudioSystemClass::Initialize(const char* filename)
{
    FILE* file = fopen(filename, "rb");
    if (!file)
    {
        std::cout << "Error: Could not open audio file " << filename << std::endl;
        return false;
    }

    // ---- Read WAV header (minimal PCM parser) ----
    char riff[4];
    fread(riff, 1, 4, file);              // "RIFF"
    fseek(file, 22, SEEK_SET);

    uint16_t channels;
    fread(&channels, sizeof(uint16_t), 1, file);

    uint32_t sampleRate;
    fread(&sampleRate, sizeof(uint32_t), 1, file);

    fseek(file, 34, SEEK_SET);
    uint16_t bitsPerSample;
    fread(&bitsPerSample, sizeof(uint16_t), 1, file);

    if (channels != 1 || bitsPerSample != 16)
    {
        std::cout << "Error: WAV must be mono, 16-bit PCM." << std::endl;
        fclose(file);
        return false;
    }

    // Skip to data chunk
    char chunkId[4];
    uint32_t chunkSize;

    while (true)
    {
        fread(chunkId, 1, 4, file);
        fread(&chunkSize, 4, 1, file);

        if (strncmp(chunkId, "data", 4) == 0)
            break;

        fseek(file, chunkSize, SEEK_CUR);
    }

    // ---- Read PCM data ----
    int sampleCount = chunkSize / sizeof(int16_t);
    m_Samples.resize(sampleCount);

    for (int i = 0; i < sampleCount; i++)
    {
        int16_t pcm;
        fread(&pcm, sizeof(int16_t), 1, file);
        m_Samples[i] = pcm / 32768.0f; // normalize to [-1,1]
    }

    fclose(file);

    std::cout << "Loaded WAV: "
              << sampleCount << " samples @ "
              << sampleRate << " Hz" << std::endl;

    return true;
}

void AudioSystemClass::Shutdown()
{
    m_Samples.clear();
    m_PlayCursor = 0;
}

void AudioSystemClass::GetSamples(float* outSamples, int count)
{
    if (m_Samples.empty())
        return;

    for (int i = 0; i < count; i++)
    {
        outSamples[i] = m_Samples[m_PlayCursor];

        m_PlayCursor++;
        if (m_PlayCursor >= (int)m_Samples.size())
            m_PlayCursor = 0; // loop
    }
}
