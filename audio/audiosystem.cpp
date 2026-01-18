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
    m_Device = 0;
    m_SampleRate = 0;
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

    // ---- Minimal WAV header parsing (PCM mono 16-bit) ----
    fseek(file, 22, SEEK_SET);

    uint16_t channels;
    fread(&channels, sizeof(uint16_t), 1, file);

    uint32_t sampleRate;
    fread(&sampleRate, sizeof(uint32_t), 1, file);
    m_SampleRate = sampleRate;

    fseek(file, 34, SEEK_SET);
    uint16_t bitsPerSample;
    fread(&bitsPerSample, sizeof(uint16_t), 1, file);

    if (channels != 1 || bitsPerSample != 16)
    {
        std::cout << "Error: WAV must be mono, 16-bit PCM." << std::endl;
        fclose(file);
        return false;
    }

    // ---- Find data chunk ----
    fseek(file, 36, SEEK_SET);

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

    // ---- Read PCM samples ----
    int sampleCount = chunkSize / sizeof(int16_t);
    m_Samples.resize(sampleCount);

    for (int i = 0; i < sampleCount; i++)
    {
        int16_t pcm;
        fread(&pcm, sizeof(int16_t), 1, file);
        m_Samples[i] = pcm / 32768.0f;
    }

    fclose(file);

    std::cout << "Loaded WAV: "
              << sampleCount << " samples @ "
              << m_SampleRate << " Hz" << std::endl;

    // ---- SDL Audio ----
    if (SDL_Init(SDL_INIT_AUDIO) < 0)
    {
        std::cout << "SDL audio init failed\n";
        return false;
    }

    SDL_AudioSpec want{};
    want.freq = m_SampleRate;
    want.format = AUDIO_F32SYS;
    want.channels = 1;
    want.samples = 1024;
    want.callback = AudioCallback;
    want.userdata = this;

    SDL_AudioSpec have{};
    m_Device = SDL_OpenAudioDevice(nullptr, 0, &want, &have, 0);

    if (!m_Device)
    {
        std::cout << "Failed to open audio device\n";
        return false;
    }

    SDL_PauseAudioDevice(m_Device, 0); // ▶ start playback
    std::cout << "Audio playing...\n";

    return true;
}

void AudioSystemClass::Shutdown()
{
    if (m_Device)
    {
        SDL_CloseAudioDevice(m_Device);
        m_Device = 0;
    }

    SDL_QuitSubSystem(SDL_INIT_AUDIO);

    m_Samples.clear();
    m_PlayCursor = 0;
}

//
// 🔴 IMPORTANT:
// This function is READ-ONLY.
// It MUST NOT advance the play cursor.
//
void AudioSystemClass::GetSamples(float* outSamples, int count)
{
    if (m_Samples.empty())
        return;

    int readPos = m_PlayCursor - count;
    if (readPos < 0)
        readPos = 0;

    for (int i = 0; i < count; i++)
    {
        int idx = readPos + i;
        if (idx >= (int)m_Samples.size())
            idx = m_Samples.size() - 1;

        outSamples[i] = m_Samples[idx];
    }
}

//
// ✅ ONLY place where audio advances in real time
//
void AudioSystemClass::AudioCallback(void* userdata, Uint8* stream, int len)
{
    AudioSystemClass* self = (AudioSystemClass*)userdata;
    float* out = (float*)stream;

    int samples = len / sizeof(float);

    for (int i = 0; i < samples; i++)
    {
        if (self->m_PlayCursor >= (int)self->m_Samples.size())
            self->m_PlayCursor = 0; // loop

        out[i] = self->m_Samples[self->m_PlayCursor++];
    }
}
