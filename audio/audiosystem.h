#ifndef _AUDIOSYSTEMCLASS_H_
#define _AUDIOSYSTEMCLASS_H_

#include <vector>
#include <cstdint>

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
    std::vector<float> m_Samples;
    int m_PlayCursor;
};

#endif
