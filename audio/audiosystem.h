#ifndef _AUDIOSYSTEMCLASS_H_
#define _AUDIOSYSTEMCLASS_H_

#include <vector>
#include <cstdint>
#include <SDL2/SDL.h>

class AudioSystemClass
{
public:
    AudioSystemClass();
    ~AudioSystemClass();

    bool Initialize(const char* filename);
    void Shutdown();

    // Get next chunk of samples (normalized to [-1, 1])
    void GetSamples(float* outSamples, int count);

private:
    static void AudioCallback(void* userdata, Uint8* stream, int len);

    std::vector<float> m_Samples;
    int m_PlayCursor;
    SDL_AudioDeviceID m_Device = 0;
    uint32_t m_SampleRate=0;
};

#endif
