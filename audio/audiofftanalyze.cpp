#include "audiofftanalyze.h"
#include <cmath>
#include <cstring>

AudioFFTAnalyzer::AudioFFTAnalyzer()
    : m_FftCfg(nullptr), m_WriteCursor(0)
{
    memset(m_InputBuffer, 0, sizeof(m_InputBuffer));
    memset(m_Magnitude, 0, sizeof(m_Magnitude));
    memset(m_Smoothed, 0, sizeof(m_Smoothed));
}

AudioFFTAnalyzer::~AudioFFTAnalyzer()
{
    if (m_FftCfg)
        free(m_FftCfg);
}


bool AudioFFTAnalyzer::Initialize()
{
    m_FftCfg = kiss_fftr_alloc(FFT_SIZE, 0, nullptr, nullptr);
    return m_FftCfg != nullptr;
}



void AudioFFTAnalyzer::ProcessSamples(const float* samples, int count)
{
    for (int i = 0; i < count; i++)
    {
        m_InputBuffer[m_WriteCursor++] = samples[i];

        if (m_WriteCursor >= FFT_SIZE)
            m_WriteCursor = 0;
    }

}


void AudioFFTAnalyzer::ApplyHannWindow(float* buffer)
{
    for (int i = 0; i < FFT_SIZE; i++)
    {
        float w = 0.5f * (1.0f - cosf(2.0f * M_PI * i / (FFT_SIZE - 1)));
        buffer[i] *= w;
    }
}


void AudioFFTAnalyzer::UpdateFFT()
{
    float temp[FFT_SIZE];
    memcpy(temp, m_InputBuffer, sizeof(temp));

    ApplyHannWindow(temp);

    kiss_fftr(m_FftCfg, temp, m_FftOutput);

    // Convert to magnitude
    float maxVal = 0.0001f;

    for (int i = 0; i < FFT_BINS; i++)
    {
        float real = m_FftOutput[i].r;
        float imag = m_FftOutput[i].i;

        float mag = sqrtf(real * real + imag * imag);
        mag = log10f(1.0f + mag); // log scale

        m_Magnitude[i] = mag;
        maxVal = std::max(maxVal, mag);
    }

    // Normalize + smooth
    for (int i = 0; i < FFT_BINS; i++)
    {
        float normalized = m_Magnitude[i] / maxVal;
        m_Smoothed[i] =
            SMOOTHING * m_Smoothed[i] +
            (1.0f - SMOOTHING) * normalized;
    }
}


const float* AudioFFTAnalyzer::GetSpectrum() const
{
    return m_Smoothed;
}


void AudioFFTAnalyzer::GetLogSpectrum(float* outBins, int outCount) const
{
    for (int i = 0; i < outCount; i++)
    {
        float t = (float)i / (float)(outCount - 1);
        float logT = powf(t, 2.5f); // 🔥 tweakable

        int fftIndex = (int)(logT * (FFT_BINS - 1));
        fftIndex = std::min(fftIndex, FFT_BINS - 1);

        outBins[i] = m_Smoothed[fftIndex];
    }
}
